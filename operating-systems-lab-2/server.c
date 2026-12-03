#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <signal.h>
#include <errno.h>

#define PORT 8080
#define BUFFER_SIZE 1024

static volatile sig_atomic_t was_sighup = 0;
static volatile sig_atomic_t stop = 0;

static void signal_handler(int sig)
{
    if (sig == SIGHUP)
        was_sighup = 1;
    else if (sig == SIGINT)
        stop = 1;
}

int main(void)
{
    int client_fd = -1;
    int opt = 1;
    int status = EXIT_FAILURE;
    char buffer[BUFFER_SIZE];

    sigset_t blocked_mask, original_mask, wait_mask;

    sigemptyset(&blocked_mask);
    sigaddset(&blocked_mask, SIGHUP);
    sigaddset(&blocked_mask, SIGINT);

    if (sigprocmask(SIG_BLOCK, &blocked_mask,
                    &original_mask) == -1) {
        perror("sigprocmask");
        return EXIT_FAILURE;
    }

    struct sigaction action = {0};

    action.sa_handler = signal_handler;
    sigemptyset(&action.sa_mask);

    if (sigaction(SIGHUP, &action, NULL) == -1 ||
        sigaction(SIGINT, &action, NULL) == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    wait_mask = original_mask;
    sigdelset(&wait_mask, SIGHUP);
    sigdelset(&wait_mask, SIGINT);

    int server_fd = socket(AF_INET,
                          SOCK_STREAM | SOCK_NONBLOCK, 0);

    if (server_fd == -1) {
        perror("socket");
        return EXIT_FAILURE;
    }

    if (server_fd >= FD_SETSIZE) {
        fprintf(stderr, "Descriptor is too large\n");
        goto cleanup;
    }

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
                   &opt, sizeof(opt)) == -1) {
        perror("setsockopt");
        goto cleanup;
    }

    struct sockaddr_in address = {0};

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address,
             sizeof(address)) == -1) {
        perror("bind");
        goto cleanup;
    }

    if (listen(server_fd, 16) == -1) {
        perror("listen");
        goto cleanup;
    }

    printf("Server started on port %d\n", PORT);
    printf("Server PID: %ld\n", (long)getpid());

    while (!stop) {
        fd_set read_fds;

        FD_ZERO(&read_fds);
        FD_SET(server_fd, &read_fds);

        int max_fd = server_fd;

        if (client_fd != -1) {
            FD_SET(client_fd, &read_fds);

            if (client_fd > max_fd)
                max_fd = client_fd;
        }

        int ready = pselect(max_fd + 1, &read_fds,
                            NULL, NULL, NULL, &wait_mask);

        int saved_errno = errno;

        if (was_sighup) {
            printf("SIGHUP received\n");
            was_sighup = 0;
        }

        if (stop)
            break;

        if (ready == -1) {
            if (saved_errno == EINTR)
                continue;

            errno = saved_errno;
            perror("pselect");
            goto cleanup;
        }

        if (FD_ISSET(server_fd, &read_fds)) {
            int new_fd = accept4(server_fd, NULL, NULL,
                                 SOCK_NONBLOCK);

            if (new_fd == -1) {
                if (errno != EAGAIN &&
                    errno != EWOULDBLOCK &&
                    errno != EINTR) {
                    perror("accept");
                    goto cleanup;
                }
            } else {
                printf("New client connected\n");

                if (client_fd != -1 ||
                    new_fd >= FD_SETSIZE) {
                    close(new_fd);
                    printf("Connection rejected\n");
                } else {
                    client_fd = new_fd;
                    printf("Client accepted\n");
                }
            }
        }

        if (client_fd != -1 &&
            FD_ISSET(client_fd, &read_fds)) {

            ssize_t received = recv(client_fd, buffer,
                                    sizeof(buffer), 0);

            if (received > 0) {
                printf("Received %zd bytes\n", received);
            } else if (received == 0) {
                printf("Client disconnected\n");

                close(client_fd);
                client_fd = -1;
            } else if (errno != EAGAIN &&
                       errno != EWOULDBLOCK &&
                       errno != EINTR) {
                perror("recv");

                close(client_fd);
                client_fd = -1;
            }
        }
    }

    status = EXIT_SUCCESS;

cleanup:
    if (client_fd != -1)
        close(client_fd);

    close(server_fd);

    sigprocmask(SIG_SETMASK, &original_mask, NULL);

    printf("Server stopped\n");

    return status;
}