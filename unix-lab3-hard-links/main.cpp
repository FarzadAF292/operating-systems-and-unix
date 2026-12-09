
#include <iostream>
#include <fstream>
#include <filesystem>
#include <vector>
#include <unordered_map>
#include <memory>
#include <algorithm>
#include <stdexcept>
#include <openssl/evp.h>

using namespace std;
namespace fs = filesystem;

// Calculate SHA-256 hash
string calculateHash(const fs::path& file) {
    ifstream input(file, ios::binary);

    if (!input)
        throw runtime_error("Cannot open file");

    unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> ctx(
        EVP_MD_CTX_new(), EVP_MD_CTX_free);

    if (!ctx || EVP_DigestInit_ex(ctx.get(), EVP_sha256(), nullptr) != 1)
        throw runtime_error("Cannot initialize SHA-256");

    char buffer[8192];

    while (input.read(buffer, sizeof(buffer)) || input.gcount() > 0) {
        if (EVP_DigestUpdate(ctx.get(), buffer, input.gcount()) != 1)
            throw runtime_error("Hash update failed");
    }

    if (input.bad() || !input.eof())
        throw runtime_error("Read error");

    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int length = 0;

    if (EVP_DigestFinal_ex(ctx.get(), hash, &length) != 1)
        throw runtime_error("Hash calculation failed");

    return string(reinterpret_cast<char*>(hash), length);
}

// Check that two files have identical contents
bool sameContents(const fs::path& first, const fs::path& second) {
    ifstream a(first, ios::binary);
    ifstream b(second, ios::binary);

    if (!a || !b)
        throw runtime_error("Cannot compare files");

    char x[8192], y[8192];

    while (true) {
        a.read(x, sizeof(x));
        b.read(y, sizeof(y));

        if (a.bad() || b.bad() ||
            (a.fail() && !a.eof()) ||
            (b.fail() && !b.eof()))
            throw runtime_error("Comparison read error");

        if (a.gcount() != b.gcount() ||
            !equal(x, x + a.gcount(), y))
            return false;

        if (a.gcount() == 0)
            return true;
    }
}

// Safely replace a duplicate with a hard link
void replaceWithLink(const fs::path& original,
                     const fs::path& duplicate) {
    fs::path temporary;

    for (size_t i = 0; ; ++i) {
        temporary = duplicate.parent_path() /
                    (".hardlink-temp-" + to_string(i));

        error_code ec;
        fs::create_hard_link(original, temporary, ec);

        if (!ec)
            break;

        if (ec != errc::file_exists)
            throw runtime_error(
                "Cannot create hard link: " + ec.message());
    }

    error_code ec;
    fs::rename(temporary, duplicate, ec);

    if (ec) {
        error_code ignored;
        fs::remove(temporary, ignored);

        throw runtime_error(
            "Cannot replace file: " + ec.message());
    }
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        cerr << "Usage: " << argv[0] << " <directory>\n";
        return 1;
    }

    try {
        vector<fs::path> files;

        // Collect all regular files recursively
        for (const auto& entry :
             fs::recursive_directory_iterator(argv[1])) {

            if (fs::is_regular_file(entry.symlink_status()))
                files.push_back(entry.path());
        }

        sort(files.begin(), files.end());

        unordered_map<string, vector<fs::path>> groups;

        size_t replaced = 0;
        bool failed = false;

        // Calculate hashes and find duplicates
        for (const auto& file : files) {
            try {
                auto& originals = groups[calculateHash(file)];
                bool duplicate = false;

                for (const auto& original : originals) {
                    if (!sameContents(original, file))
                        continue;

                    duplicate = true;

                    if (!fs::equivalent(original, file)) {
                        replaceWithLink(original, file);
                        ++replaced;

                        cout << file << " -> "
                             << original << '\n';
                    }

                    break;
                }

                if (!duplicate)
                    originals.push_back(file);

            } catch (const exception& e) {
                cerr << file << ": " << e.what() << '\n';
                failed = true;
            }
        }

        cout << "Files found: " << files.size() << '\n';
        cout << "Files replaced: " << replaced << '\n';

        return failed ? 1 : 0;

    } catch (const exception& e) {
        cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
