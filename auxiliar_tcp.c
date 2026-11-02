#include "auxiliar.h"

int setup_tcp_socket(const char *ip, const char *port) {
    struct addrinfo hints, *res_tcp;

    fd_tcp = socket(AF_INET, SOCK_STREAM, 0);
    if (fd_tcp == -1) {
        perror("Error creating TCP socket");
        return 0;
    }

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    struct timeval timeout;
    timeout.tv_sec = SOCKET_TIMEOUT;
    timeout.tv_usec = 0;

    if (setsockopt(fd_tcp, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) == -1 ||
        setsockopt(fd_tcp, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) == -1) {
        perror("Error setting TCP timeout");
        close(fd_tcp);
        return 0;
    }

    int errcode = getaddrinfo(ip, port, &hints, &res_tcp);
    if (errcode != 0) {
        fprintf(stderr, "Error finding server: %s\n", gai_strerror(errcode));
        close(fd_tcp);
        return 0;
    }

    if (connect(fd_tcp, res_tcp->ai_addr, res_tcp->ai_addrlen) == -1) {
        perror("Error connecting to server");
        freeaddrinfo(res_tcp);
        close(fd_tcp);
        return 0;
    }

    freeaddrinfo(res_tcp);
    return 1;
}

int send_message_tcp() {
    size_t len = strlen(message);
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = write(fd_tcp, message + sent, len - sent);
        if (n == -1) {
            perror("Error sending message to server");
            return 0;
        }
        sent += n;
    }

    return 1;
}

ssize_t receive_message_tcp() {
    ssize_t total = 0;
    while (total < (ssize_t)sizeof(buffer_tcp) - 1) {
        ssize_t n = read(fd_tcp, buffer_tcp + total, sizeof(buffer_tcp) - 1 - total);
        if (n == -1) {
            perror("Error receiving message from DS");
            return -1;
        }
        if (n == 0) {
            break;
        }
        total += n;
        if (buffer_tcp[total - 1] == '\n') {
            break;
        }
    }
    return total;
}

int versions(const char *line) {
    char reply_cmd[16], status[16];
    char extra[16];
    char filename[25];

    if (sscanf(line, " versions %24s %15s", filename, extra) != 1) {
        printf("Usage: versions filename\n");
        return 0;
    }

    if (!valid_filename(filename)) {
        printf("Invalid filename.\n");
        return 0;
    }

    sprintf(message, "VRS %s\n", filename);
    if (!setup_tcp_socket(DSIP, DSport)) {
        return 0;
    }

    if (!send_message_tcp()) {
        close(fd_tcp);
        return 0;
    }

    ssize_t n = receive_message_tcp();
    close(fd_tcp);
    if (n == -1) {
        return 0;
    }

    buffer_tcp[n] = '\0';
    int bytes_read = 0;
    if (n > 0 && buffer_tcp[n - 1] == '\n' &&
        sscanf(buffer_tcp, "%15s %15s%n", reply_cmd, status, &bytes_read) == 2 && strcmp(reply_cmd, "RVR") == 0) {
        if (strcmp(status, "OK") == 0) {
            char uid[7], fsize[9], label[21], publication_time[32], availability[4];
            char *ptr = buffer_tcp + bytes_read;
            int counter = 0;

            while (sscanf(ptr, "%6s %8s %20s %31s %3s%n", uid, fsize, label, publication_time, availability, &bytes_read) == 5) {
                if (!valid_uid(uid) || !valid_fsize(fsize) || !valid_label(label) || !valid_availability(availability)) {
                    printf("Invalid reply from DS.\n");
                    return 0;
                }
                printf("%d: User %s | %s bytes | label: %s | published: %s | %s\n", counter + 1, uid, fsize, label,
                       publication_time, strcmp(availability, "AVL") == 0 ? "available" : "not available");
                ptr += bytes_read;
                counter++;
            }

            if (sscanf(ptr, "%15s", extra) == 1) {
                printf("Invalid reply from DS.\n");
                return 0;
            }

            if (counter == 0) {
                printf("No peers available.\n");
                return 0;
            }

            printf("Successfully listed.\n");
            return 1;
        }
        else if (strcmp(status, "NOK") == 0 && sscanf(buffer_tcp + bytes_read, "%15s", extra) != 1) {
            printf("No peers available.\n");
            return 0;
        }
        else if (strcmp(status, "ERR") == 0 && sscanf(buffer_tcp + bytes_read, "%15s", extra) != 1) {
            printf("Syntax or parameter error.\n");
            return 0;
        }
    }

    printf("Invalid reply from DS.\n");
    return 0;
}
