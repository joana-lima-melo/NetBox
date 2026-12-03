#include "auxiliar.h"

int fd_udp, fd_tcp, fd_server = -1;
struct addrinfo *res_udp;
char *DSIP = DEFAULT_DSIP;
char *DSport = DEFAULT_DSPORT;
char buffer_udp[UDP_BUFFER_SIZE];
char buffer_tcp[65536];
char message[256];
User user = {0};
Version version_list[MAX_VERSIONS];
int version_count = 0;
WhereInfo whereInfo = {0};

char *parse_args(int argc, char *argv[]) {
    char *peerport = NULL;

    int opt;
    while ((opt = getopt(argc, argv, "m:n:p:")) != -1) {
        switch (opt) {
            case 'm':
                peerport = optarg;
                if (!valid_port(peerport)) {
                    fprintf(stderr, "Error: peerport must be a number from 1 to 65535.\n");
                    exit(1);
                }
                break;
            case 'n':
                DSIP = optarg;
                break;
            case 'p':
                DSport = optarg;
                if (!valid_port(DSport)) {
                    fprintf(stderr, "Error: DSport must be a number from 1 to 65535.\n");
                    exit(1);
                }
                break;
            default:
                fprintf(stderr, "Usage: %s -m peerport [-n DSIP] [-p DSport]\n", argv[0]);
                exit(1);
        }
    }
    
    if (peerport == NULL) {
        fprintf(stderr, "Error: -m peerport is mandatory.\n");
        exit(1);
    }

    return peerport;
}

static void handle_user_command(const char *line, const char *peerport) {
    char command[16];

    if (sscanf(line, "%15s", command) != 1) {
        return;
    }

    if (strcmp(command, "login") == 0) {
        login(line, peerport);
    }
    else if (strcmp(command, "logout") == 0) {
        logout(line);
    }
    else if (strcmp(command, "unregister") == 0) {
        unregister(line);
    }
    else if (strcmp(command, "exit") == 0) {
        exit_program();
    }
    else if (strcmp(command, "publish") == 0) {
        publish(line);
    }
    else if (strcmp(command, "remove") == 0) {
        remove_file(line);
    }
    else if (strcmp(command, "list") == 0) {
        list(line);
    }
    else if (strcmp(command, "versions") == 0) {
        versions(line);
    }
    else if (strcmp(command, "where") == 0) {
        where(line);
    }
    else if (strcmp(command, "get") == 0) {
        get(line);
    }
    else {
        printf("Unknown command.\n");
    }
}

int main(int argc, char *argv[]) {
    signal(SIGINT, sigint_handler);
    signal(SIGPIPE, SIG_IGN);

    char *peerport = parse_args(argc, argv);
    setup_udp_socket();
    if (!setup_tcp_socket_server(peerport)) {
        freeaddrinfo(res_udp);
        close(fd_udp);
        exit(1);
    }

    int show_prompt = 1;
    while (1) {
        if (show_prompt) {
            printf("> ");
            fflush(stdout);
            show_prompt = 0;
        }

        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);
        FD_SET(fd_server, &readfds);

        int maxfd = (fd_server > STDIN_FILENO ? fd_server : STDIN_FILENO) + 1;
        int ready = select(maxfd, &readfds, NULL, NULL, NULL);
        if (ready == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("Error in select"); //Para rever
            break;
        }

        if (FD_ISSET(STDIN_FILENO, &readfds)) {
            char line[256];
            show_prompt = 1;
            if(fgets(line, sizeof(line), stdin) == NULL) {
                break;
            }
            line[strcspn(line, "\n")] = '\0';
            handle_user_command(line, peerport);
        }

        if (FD_ISSET(fd_server, &readfds)) {
            struct sockaddr_in addr;
            socklen_t addrlen = sizeof(addr);
            int newfd = accept(fd_server, (struct sockaddr *)&addr, &addrlen);
            if (newfd == -1) {
                perror("Erro ao aceitar conexão TCP do peer");
            } else {
                handle_peer_request(newfd);
                close(newfd);
            }
        }
    }

    if (user.is_logged_in == 1) {
        logout("logout");
        user.is_logged_in = 0;
    }
    exit_program();

    return 0;
}
