#include "auxiliar.h"

int valid_uid(const char *uid) {
    return strlen(uid) == 6 && strspn(uid, "0123456789") == 6;
}

int valid_password(const char *password) {
    return strlen(password) == 8 &&
           strspn(password, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789") == 8;
}

int valid_port(const char *port) {
    size_t len = strlen(port);
    return len >= 1 && len <= 5 && strspn(port, "0123456789") == len &&
           atoi(port) >= 1 && atoi(port) <= 65535;
}

int valid_fsize(const char *fsize) {
    size_t len = strlen(fsize);
    return len >= 1 && len <= 8 && strspn(fsize, "0123456789") == len && atol(fsize) <= MAX_FSIZE;
}

int valid_availability(const char *availability) {
    return strcmp(availability, "AVL") == 0 || strcmp(availability, "NAV") == 0;
}

int valid_label(const char *label) {
    int len = strlen(label);

    if (len < 1 || len > 20) {
        return 0;
    }

    for (int i = 0; i < len; i++) {
        char c = label[i];
        if (!isalnum((unsigned char)c) && c != '-' && c != '_') {
            return 0;
        }
    }

    return 1;
}

int valid_filename(const char *filename) {
    int len = strlen(filename);

    if (len < 1 || len > 24) {
        return 0;
    }

    const char *dot = strrchr(filename, '.');
    if (dot == NULL) {
        return 0;
    }

    int ext_len = strlen(dot + 1);
    if (ext_len != 3) {
        return 0;
    }

    for (int i = 0; i < 3; i++) {
        if (!isalnum((unsigned char)dot[1 + i])) {
            return 0;
        }
    }

    int base_len = dot - filename;
    if (base_len < 1) {
        return 0;
    }

    for (int i = 0; i < base_len; i++) {
        char c = filename[i];
        if (!isalnum((unsigned char)c) && c != '-' && c != '_') {
            return 0;
        }
    }

    return 1;
}

int exit_program(){
    if (user.is_logged_in == 1 ) {
        printf("Please logout first before exiting.\n"); 
        return 0;
    }
    freeaddrinfo(res_udp);
    close(fd_udp);
    if (fd_server != -1) {
        close(fd_server);
    }
    exit(0);
}

void sigint_handler(int sig) {
    (void)sig;
    exit_program();
}
