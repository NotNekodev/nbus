#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>
#include <unistd.h>

#include "../include/parse.h"

int main(int argc, char *argv[]) {
    // read the XDG_RUNTIME_DIR so we know where to put the socket
    char *xdg_runtime_dir = getenv("XDG_RUNTIME_DIR");
    if (xdg_runtime_dir == NULL) {
        fprintf(stderr, "XDG_RUNTIME_DIR is not set\n");
        return 1;
    }

    strcat(xdg_runtime_dir, "/nbus.sock");

    int session_uid  = getuid();
    int session_euid = geteuid();

    int sockfd;
    struct sockaddr_un addr;

    sockfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sockfd == -1) {
        perror("socket");
        return 1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, xdg_runtime_dir, sizeof(addr.sun_path) - 1);

    unlink(addr.sun_path);

    if (bind(sockfd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("bind");
        close(sockfd);
        return 1;
    }

    if (listen(sockfd, 5) == -1) {
        perror("listen");
        close(sockfd);
        return 1;
    }

    while (1) {
        int clientfd = accept(sockfd, NULL, NULL);
        if (clientfd == -1) {
            perror("accept");
            continue;
        }

        struct ucred cred;
        socklen_t len = sizeof(cred);
        if (getsockopt(clientfd, SOL_SOCKET, SO_PEERCRED, &cred, &len) == -1) {
            perror("getsockopt");
            close(clientfd);
            continue;
        }

        printf("Accepted connection from UID: %d\n", cred.uid);
        if (cred.uid != session_euid) {
            fprintf(stderr, "Rejected connection from UID: %d\n", cred.uid);
            close(clientfd);
            continue;
        }

        unsigned char buffer[1024];

        read(clientfd, buffer,
             sizeof(buffer)); // Read the length of the request

        struct nbus_request *request =
            nbus_request_parse(buffer, sizeof(buffer));
        if (!request) {
            fprintf(stderr, "Failed to parse request\n");
            close(clientfd);
            continue;
        }

        // Handle client connection
        close(clientfd);
    }

    close(sockfd);
    unlink(addr.sun_path);
    return 0;
}