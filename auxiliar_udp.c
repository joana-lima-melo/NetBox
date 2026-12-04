#include "auxiliar.h"

void setup_udp_socket() {
    struct addrinfo hints;

    fd_udp = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd_udp == -1) {
        perror("Error creating UDP socket");
        exit(1);
    }

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;

    struct timeval timeout;
    timeout.tv_sec = SOCKET_TIMEOUT;
    timeout.tv_usec = 0;

    if (setsockopt(fd_udp, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) == -1) {
        perror("Error setting UDP timeout");
        close(fd_udp);
        exit(1);
    }

    int errcode = getaddrinfo(DSIP, DSport, &hints, &res_udp);
    if (errcode != 0) {
        fprintf(stderr, "Error finding DS: %s\n", gai_strerror(errcode));
        close(fd_udp);
        exit(1);
    }
}

int send_message_udp() {
    ssize_t n = sendto(fd_udp, message, strlen(message), 0, res_udp->ai_addr, res_udp->ai_addrlen);
    if (n == -1) {
        perror("Error sending message to DS");
        return 0;
    }
    return 1;
}

ssize_t receive_message_udp() {
    for (int tries = 1; tries <= MAX_UDP_TRIES; tries++) {
        struct sockaddr_in addr;
        socklen_t addrlen = sizeof(addr);
        ssize_t n = recvfrom(fd_udp, buffer_udp, sizeof(buffer_udp) - 1, 0,
                (struct sockaddr *)&addr, &addrlen);
        if (n != -1) {
            if (n == 0 || buffer_udp[n - 1] != '\n') {
                printf("Invalid reply from DS.\n");
                return -1;
            }
            return n;
        }

        int timed_out = errno == EAGAIN || errno == EWOULDBLOCK;
        if (!timed_out) {
            break;
        }
        if (tries < MAX_UDP_TRIES && !send_message_udp()) {
            return -1;
        }
    }

    perror("Error receiving message from DS");
    return -1;
}

int login(const char *line, const char *peerport){
    char reply_cmd[16], status[16];
    char extra[16];
    if (user.is_logged_in == 1 ) {
        printf("A user is already logged in. Log out first.\n");
        return 0;
    }
    if (sscanf(line, " login %31s %31s %15s", user.uid, user.password, extra) != 2) {
        printf("Usage: login UID password\n");
        return 0;
    }

    if (!valid_uid(user.uid)) {
        printf("Invalid UID: must be exactly 6 digits\n");
        return 0;
    }

    if (!valid_password(user.password)) {
        printf("Invalid password: must be exactly 8 alphanumeric characters\n");
        return 0;
    }

    sprintf(message, "LIN %s %s %s\n", user.uid, user.password, peerport);
    if (!send_message_udp()) {
        return 0;
    }
    ssize_t n = receive_message_udp();
            
    if (n == -1) {
        return 0;
    }

    buffer_udp[n] = '\0';
    if (sscanf(buffer_udp, "%15s %15s %15s", reply_cmd, status, extra) == 2 && strcmp(reply_cmd, "RLI") == 0) {
        if (strcmp(status, "OK") == 0) {
            printf("Successful login.\n");
            user.is_logged_in = 1;
            return 1;
        } 
        else if (strcmp(status, "NOK") == 0) {
            printf("Incorrect login attempt.\n");
            return 0;
        } 
        else if (strcmp(status, "REG") == 0) {
            printf("New user registered.\n");
            user.is_logged_in = 1; 
            return 1;
        } 
        else if (strcmp(status, "ERR") == 0) {
            printf("Syntax or parameter error.\n");
            return 0;
        } 
    }
    printf("Invalid reply from DS.\n");
    return 0;
}

int logout(const char *line){
    char reply_cmd[16], status[16]; 
    if (user.is_logged_in !=1 ) {
        printf("User not logged in.\n"); return 0; 
    }

    char extra[16];
    if (sscanf(line, " logout %15s", extra) == 1) {
        printf("Usage: logout\n");
        return 0;
    }

    sprintf(message, "LOU %s %s\n", user.uid, user.password);
    if (!send_message_udp()) {
        return 0;
    }

    ssize_t n = receive_message_udp();

    if (n == -1) {
        return 0;
    }

    buffer_udp[n] = '\0';
    if (sscanf(buffer_udp, "%15s %15s %15s", reply_cmd, status, extra) == 2 && strcmp(reply_cmd, "RLO") == 0) {
        if (strcmp(status, "OK") == 0) {
            printf("Successful logout.\n");
            user.is_logged_in = 0;
            return 1;
        } 
        else if (strcmp(status, "NLG") == 0) {
            printf("User not logged in.\n");
            user.is_logged_in = 0;
            return 0;
        } 
        else if (strcmp(status, "UNR") == 0) {
            printf("Unknown user.\n");
            user.is_logged_in = 0;
            return 0;
        }
        else if (strcmp(status, "WRP") == 0) {
            printf("Incorrect password.\n");
            return 0;
        } 
        else if (strcmp(status, "ERR") == 0) {
            printf("Syntax or parameter error.\n");
            return 0;
        }
    }
    printf("Invalid reply from DS.\n");
    return 0;
}

int unregister(const char *line){
    char reply_cmd[16], status[16]; 
    if (user.is_logged_in !=1 ) {
        printf("User not logged in.\n"); return 0; 
    }

    char extra[16];
    if (sscanf(line, " unregister %15s", extra) == 1) {
        printf("Usage: unregister\n");
        return 0;
    }

    sprintf(message, "UNR %s %s\n", user.uid, user.password);
    if (!send_message_udp()) {
        return 0;
    }

    ssize_t n = receive_message_udp();

    if (n == -1) {
        return 0;
    }

    buffer_udp[n] = '\0';
    if (sscanf(buffer_udp, "%15s %15s %15s", reply_cmd, status, extra) == 2 && strcmp(reply_cmd, "RUR") == 0) {
        if (strcmp(status, "OK") == 0) {
            printf("Successful unregister.\n");
            user.is_logged_in = 0;
            return 1;
        } 
        else if (strcmp(status, "NOK") == 0) {
            printf("User not logged in.\n");
            user.is_logged_in = 0;
            return 0;
        } 
        else if (strcmp(status, "UNR") == 0) {
            printf("Unknown user.\n");
            user.is_logged_in = 0;
            return 0;
        } 
        else if (strcmp(status, "WRP") == 0) {
            printf("Incorrect password.\n");
            return 0;
        } 
        else if (strcmp(status, "ERR") == 0) {
            printf("Syntax or parameter error.\n");
            return 0;
        }
    }
    printf("Invalid reply from DS.\n");
    return 0;
}

int publish(const char *line) {
    char reply_cmd[16], status[16];
    char extra[16];
    char filename[32];
    long fsize;
    char label[32];


    if (user.is_logged_in !=1 ) {
        printf("User not logged in.\n");
        return 0;
    }


    if(sscanf(line, " publish %31s %31s %15s", filename, label, extra) != 2) {
        printf("Usage: publish filename label\n");
        return 0;
    }
    if (!valid_filename(filename)) {
        printf("Invalid filename.\n");
        return 0;
    }

    if (!valid_label(label)) {
        printf("Invalid label.\n");
        return 0;
    }

    struct stat st;
    if (stat(filename, &st) == -1 || !S_ISREG(st.st_mode)) {
        printf("File not found locally.\n");
        return 0;
    }
    fsize = st.st_size;
    if (fsize > MAX_FSIZE) {
        printf("File too large: the maximum is 10 MB.\n");
        return 0;
    }

    sprintf(message, "PUB %s %s %s %ld %s\n", user.uid, user.password, filename, fsize, label);
    if (!send_message_udp()) {
        return 0;
    }
    ssize_t n = receive_message_udp();
    
    if (n == -1) {
        return 0;
    }

    buffer_udp[n] = '\0';
    if (sscanf(buffer_udp, "%15s %15s %15s", reply_cmd, status, extra) == 2 && strcmp(reply_cmd, "RPB") == 0) {
        if (strcmp(status, "OK") == 0) {
            printf("Successful publication.\n");
            return 1;                   
        } 
        else if (strcmp(status, "NOK") == 0) {
            printf("Unsuccessful publication.\n");
            return 0;
        } 
        else if (strcmp(status, "NLG") == 0) {
            printf("User not logged in.\n"); 
            return 0;
        }
        else if (strcmp(status, "WRP") == 0) {
            printf("Incorrect password.\n");
            return 0;
        }
        else if(strcmp(status, "UNR") == 0) {
            printf("Unknown user.\n");
            return 0;
        }
        else if (strcmp(status, "ERR") == 0) {
            printf("Syntax or parameter error.\n");
            return 0;
        } 
    }
    printf("Invalid reply from DS.\n");
    return 0;
}

int remove_file(const char *line){
    char reply_cmd[16], status[16];
    char extra[16];
    char filename[32];

    if (user.is_logged_in != 1 ){
        printf("User not logged in.\n");
        return 0;
    }

    if (sscanf(line, " remove %31s %15s", filename, extra) != 1) {
        printf("Usage: remove filename\n");
        return 0;
    }

    if (!valid_filename(filename)) {
        printf("Invalid filename.\n");
        return 0;
    }

    sprintf(message, "REM %s %s %s\n", user.uid, user.password, filename);
    if (!send_message_udp()) {
        return 0;
    }

    ssize_t n = receive_message_udp();

    if (n == -1) {
        return 0;
    }

    buffer_udp[n] = '\0';
    if (sscanf(buffer_udp, "%15s %15s %15s", reply_cmd, status, extra) == 2 && strcmp(reply_cmd, "RRM") == 0) {
        if (strcmp(status, "OK") == 0) {
            printf("Successful removal.\n");
            return 1;                 
        } 
        else if (strcmp(status, "NOK") == 0) {
            printf("Resource not found.\n");
            return 0;
        } 
        else if (strcmp(status, "NLG") == 0) {
            printf("User not logged in.\n");
            return 0; 
        }
        else if (strcmp(status, "WRP") == 0) {
            printf("Incorrect password.\n");
            return 0;
        }
        else if(strcmp(status, "UNR") == 0) {
            printf("Unknown user.\n");
            return 0;
        }
        else if (strcmp(status, "ERR") == 0) {
            printf("Syntax or parameter error.\n");
            return 0;
        } 
    
    }
    printf("Invalid reply from DS.\n");
    return 0;
}

int list(const char *line){
    char reply_cmd[16], status[16];
    char extra[16];
    if (sscanf(line, " list %15s", extra) == 1) {
        printf("Usage: list\n");
        return 0;
    }

    sprintf(message, "LST\n");
    if (!send_message_udp()) {
        return 0;
    }

    ssize_t n = receive_message_udp();

    if (n == -1) {
        return 0;
    }

    buffer_udp[n] = '\0';
    int bytes_read= 0;
    if (sscanf(buffer_udp, "%15s %15s%n", reply_cmd, status, &bytes_read) == 2 && strcmp(reply_cmd, "RLS") == 0) {
        if (strcmp(status, "OK") == 0) {

            char *ptr = buffer_udp + bytes_read;
            char *token= strtok(ptr, " \n");
            int counter = 0;
            while (token != NULL) {
                if (!valid_filename(token) || counter == MAX_LIST_FILES) {
                    printf("Invalid reply from DS.\n");
                    return 0;
                }
                printf("%d: %s\n", counter + 1, token);
                token = strtok(NULL, " \n");
                counter++;
            }
            
            if (counter == 0) {
                printf("No resources found.\n");
                return 0;
            }

            printf("Successfully listed.\n");
            return 1;                 
        } 
        else if (strcmp(status, "NOK") == 0 && sscanf(buffer_udp + bytes_read, "%15s", extra) != 1) {
            printf("No resources found.\n");
            return 0;
        } 
        
        else if (strcmp(status, "ERR") == 0 && sscanf(buffer_udp + bytes_read, "%15s", extra) != 1) {
            printf("Syntax or parameter error.\n");
            return 0;
        } 
    
    }
    printf("Invalid reply from DS.\n");
    return 0;
}

int where(const char *line) {
    char reply_cmd[16], status[16];
    char extra[16];
    char filename[32], uid[32];

    if (user.is_logged_in != 1) {
        printf("User not logged in.\n");
        return 0;
    }

    if (sscanf(line, " where %31s %31s %15s", filename, uid, extra) != 2) {
        printf("Usage: where filename uid\n");
        return 0;
    }

    if (!valid_filename(filename)) {
        printf("Invalid filename.\n");
        return 0;
    }

    if (!valid_uid(uid)) {
        printf("Invalid UID: must be exactly 6 digits\n");
        return 0;
    }

    memset(&whereInfo, 0, sizeof(whereInfo)); //reset whereInfo
    sprintf(message, "WHR %s %s\n", filename, uid);
    if (!send_message_udp()) {
        return 0;
    }

    ssize_t n = receive_message_udp();
    if (n == -1) {
        return 0;
    }

    buffer_udp[n] = '\0';
    int bytes_read = 0;
    if (sscanf(buffer_udp, "%15s %15s%n", reply_cmd, status, &bytes_read) == 2 && strcmp(reply_cmd, "RWH") == 0) {
        if (strcmp(status, "OK") == 0) {
            char ip[16], peerport[16];

            if (sscanf(buffer_udp + bytes_read, "%15s %15s %15s", ip, peerport, extra) != 2 || !valid_port(peerport)) {
                printf("Invalid reply from DS.\n");
                return 0;
            }
            strcpy(whereInfo.ip, ip);
            strcpy(whereInfo.port, peerport);

            printf("User %s has %s at %s:%s\n", uid, filename, ip, peerport);
            return 1;
        }
        else if (strcmp(status, "NOK") == 0 && sscanf(buffer_udp + bytes_read, "%15s", extra) != 1) {
            printf("Publication or active session is unavailable.\n");
            return 0;
        }
        else if (strcmp(status, "ERR") == 0 && sscanf(buffer_udp + bytes_read, "%15s", extra) != 1) {
            printf("Syntax or parameter error.\n");
            return 0;
        }
    }

    printf("Invalid reply from DS.\n");
    return 0;
}
