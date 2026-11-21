
#!/bin/sh
set -eu

DIR="/shared"

# Generate one random ID per container
container_id=$(cat /proc/sys/kernel/random/uuid)
counter=0

# Create the shared directory if necessary
mkdir -p "$DIR"

# Open the common synchronization file
exec 9>>"$DIR/.lock"

while :; do
    # Lock the critical section
    flock -x 9

    # Find the first available filename
    number=1
    while :; do
        filename=$(printf '%03d' "$number")
        file="$DIR/$filename"

        if [ ! -e "$file" ]; then
            break
        fi

        number=$((number + 1))
    done

    # Create the file and write its contents
    counter=$((counter + 1))
    printf '%s %s\n' "$container_id" "$counter" > "$file"

    # Release the lock immediately
    flock -u 9

    printf 'Created %s | ID: %s | Count: %s\n' \
        "$filename" "$container_id" "$counter"

    sleep 1

    # Delete our file safely
    flock -x 9
    rm -f "$file"
    flock -u 9

    printf 'Deleted %s\n' "$filename"

    sleep 1
done
