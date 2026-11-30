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

    memset(version_list, 0, sizeof(version_list)); //reset version_list
    version_count = 0;

    if (!setup_tcp_socket(DSIP, DSport)) {
        return 0;
    }
    
    sprintf(message, "VRS %s\n", filename);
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

            while (sscanf(ptr, "%6s %8s %20s %31s %3s%n", uid, fsize, label, publication_time, availability, &bytes_read) == 5) {
                if (!valid_uid(uid) || !valid_fsize(fsize) || !valid_label(label) || !valid_availability(availability)) {
                    printf("Invalid reply from DS.\n");
                    return 0;
                }
                if (version_count == MAX_VERSIONS) {
                    printf("Invalid reply from DS.\n");
                    return 0;
                }

                printf("%d: User %s , %s bytes , label: %s , published: %s , %s\n", version_count + 1, uid, fsize, label,
                       publication_time, strcmp(availability, "AVL") == 0 ? "available" : "not available");
                strcpy(version_list[version_count].uid, uid);
                strcpy(version_list[version_count].availability, availability);
                version_count++;
                ptr += bytes_read;
            }

            if (sscanf(ptr, "%15s", extra) == 1) {
                printf("Invalid reply from DS.\n");
                return 0;
            }

            if (version_count == 0) {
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

ssize_t receive_get_header_tcp() {
    ssize_t total = 0;
    int spaces = 0;
    while (total < (ssize_t)sizeof(buffer_tcp) - 1) {
        ssize_t n = read(fd_tcp, buffer_tcp + total, 1);
        if (n == -1) {
            perror("Error receiving message from peer");
            return -1;
        }
        if (n == 0) {
            break;
        }
        total += n;
        if (buffer_tcp[total - 1] == '\n') {
            break;
        }
        if (buffer_tcp[total - 1] == ' ') {
            spaces++;
            if (spaces == 3) {
                break;
            }
        }
    }
    buffer_tcp[total] = '\0';
    return total;
}


int receive_file_tcp(const char *filename, long size) {
    FILE *file = fopen(filename, "wb");
    if (file == NULL) {
        perror("Error creating file");
        return 0;
    }

    long total = 0;
    while (total < size) {
        size_t to_read = sizeof(buffer_tcp);
        if (size - total < (long)sizeof(buffer_tcp)) {
            to_read = size - total;
        }
        ssize_t n = read(fd_tcp, buffer_tcp, to_read);
        if (n == -1) {
            perror("Error receiving file from peer");
            break;
        }
        if (n == 0) {
            break;
        }
        if (fwrite(buffer_tcp, 1, n, file) != (size_t)n) {
            perror("Error writing file");
            break;
        }
        total += n;
    }
    fclose(file);

    char end;
    if (total != size || read(fd_tcp, &end, 1) != 1 || end != '\n') {
        printf("Error receiving file from peer.\n");
        remove(filename);
        return 0;
    }
    return 1;
}

int get(const char *line) {
    char extra[16];
    char filename[25];
    char uid[7] = "";
    char command[64];
    char reply_cmd[16], status[16], fsize[16];

    if (sscanf(line, " get %24s %15s", filename, extra) != 1) {
        printf("Usage: get filename\n");
        return 0;
    }

    if (!valid_filename(filename)) {
        printf("Invalid filename.\n");
        return 0;
    }

    sprintf(command, "versions %s", filename);
    if (!versions(command)) {
        return 0;
    }

    for (int i = 0; i < version_count; i++) {
        if (strcmp(version_list[i].availability, "AVL") == 0) {
            strcpy(uid, version_list[i].uid);
            break;
        }
    }

    if (uid[0] == '\0') {
        printf("No available peer has %s.\n", filename);
        return 0;
    }

    sprintf(command, "where %s %s", filename, uid);
    if (!where(command)) {
        return 0;
    }

    if (!setup_tcp_socket(whereInfo.ip, whereInfo.port)) {
        return 0;
    }

    sprintf(message, "GET %s\n", filename);
    if (!send_message_tcp()) {
        close(fd_tcp);
        return 0;
    }

    ssize_t n = receive_get_header_tcp();
    if (n == -1) {
        close(fd_tcp);
        return 0;
    }

    int bytes_read = 0;
    if (n > 0 && sscanf(buffer_tcp, "%15s %15s%n", reply_cmd, status, &bytes_read) == 2 && strcmp(reply_cmd, "RGT") == 0) {
        if (strcmp(status, "OK") == 0) {
            if (buffer_tcp[n - 1] != ' ' || sscanf(buffer_tcp + bytes_read, "%15s %15s", fsize, extra) != 1 ||
                !valid_fsize(fsize)) {
                printf("Invalid reply from peer.\n");
                close(fd_tcp);
                return 0;
            }

            long size = atol(fsize);
            int ok = receive_file_tcp(filename, size);
            close(fd_tcp);
            if (!ok) {
                return 0;
            }
            printf("File %s received successfully (%ld bytes), stored in ./%s\n", filename, size, filename);
            return 1;
        }
        else if (strcmp(status, "NOK") == 0 && buffer_tcp[n - 1] == '\n' && sscanf(buffer_tcp + bytes_read, "%15s", extra) != 1) {
            printf("File %s is not available at peer.\n", filename);
            close(fd_tcp);
            return 0;
        }
        else if (strcmp(status, "ERR") == 0 && buffer_tcp[n - 1] == '\n' && sscanf(buffer_tcp + bytes_read, "%15s", extra) != 1) {
            printf("Syntax or parameter error.\n");
            close(fd_tcp);
            return 0;
        }
    }

    printf("Invalid reply from peer.\n");
    close(fd_tcp);
    return 0;
}
