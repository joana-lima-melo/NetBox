#include "auxiliar.h"


int fd, errcode;
ssize_t n;
socklen_t addrlen;
struct addrinfo hints, *res;
struct sockaddr_in addr;
char line[256];
char buffer[2048];
char message[256];
char extra[16];
User user = {0};


void sigint_handler(int sig) {
    (void)sig; // evita warning de parâmetro não usado

    if (user.is_logged_in == 1) {
        printf("\nJá existe um utilizador com sessão iniciada. Faz logout primeiro.\n");
        fflush(stdout);
        return; // não sai, volta ao que estava a fazer
    }

    freeaddrinfo(res);
    close(fd);
    exit(0);
}


int main(int argc, char *argv[]) {
    signal(SIGINT, sigint_handler); 
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd == -1) /* error */ exit(1);

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;

    struct timeval timeout;
    timeout.tv_sec = 5;   // 5 segundos
    timeout.tv_usec = 0;  // 0 microssegundos (podes combinar os dois, ex: 500000 = meio segundo)

    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) == -1) {
        fprintf(stderr, "setsockopt failed");
        exit(1);
    }

    //OK calma, basicamente o programa é iniciado com ./projeto -m peerport [-n DSIP] [-p DSport],
    //o peerport é obrigatorio e é o PORT do TCP que vakos fazer mais pra frente, o DSIP e o DSport sao opcionais e por isso se nao sao mencinados ficam como os dados pelo prof
    //o getopt le os valores à frente do m, n e p. O opt é a cena da qual esta a ler o valor (om, n ou o p)
    //o optarg é o valor que esta a frente do opt, ou seja, o valor que o user escreveu no terminal
    //ou seja, estou so a dizer por exemplo que o peerport é o valor que o user escreveu a frente do -m.
    //ou seja, se eu escrever no terminal ./projeto -m 58002, o peerport vai ser 58002
    //Espero que tenha explicado bem e sorry se nao expliquei T_T
    char *DSIP = DEFAULT_DSIP;
    char *DSport = DEFAULT_DSPORT;
    char *peerport = NULL;

    int opt;
    while ((opt = getopt(argc, argv, "m:n:p:")) != -1) {
        switch (opt) {
            case 'm':
                peerport = optarg;
                break;
            case 'n':
                DSIP = optarg;
                break;
            case 'p':
                DSport = optarg;
                if (atoi(DSport) > 65535) {
                    fprintf(stderr, "Error: DSport must be less than 65536.\n");
                    exit(1);
                }
                break;
            default:
                fprintf(stderr, "Uso: %s -m peerport [-n DSIP] [-p DSport]\n", argv[0]);
                exit(1);
        }
    }
    
    if (peerport == NULL) { //adicionei isto pq é origatiorio ter peerport (tirei fora do while em cima)
            fprintf(stderr, "Error: -m peerport is mandatory.\n");
            exit(1);
        }

    errcode = getaddrinfo(DSIP, DSport, &hints, &res);
    if (errcode != 0) /* error */ exit(1);

    while(1){
        char command[16]; 
        printf("> ");
        if (fgets(line, sizeof(line), stdin) == NULL) {
            // erro ou EOF (ex: Ctrl+D)
            break;
        }

        line[strcspn(line, "\n")] = '\0';

        // extrai só a primeira palavra para saber que comando é
        if (sscanf(line, "%15s", command) != 1) {
            continue; // linha vazia
        }

        if (strcmp(command, "login") == 0) { // comando login
            login(line, peerport); 
        }

        if (strcmp(command, "logout") == 0) { // comando logout
            logout();
        }

        if (strcmp(command, "unregister") == 0) { // comando unregister
            unregister();
        }

        if (strcmp(command, "exit") == 0) { //comanado de exit
            exit_program();
        }

        if(strcmp(command, "publish") == 0) {
            publish(line);
        }

        if (strcmp(command, "remove") == 0){
            remove_resource(line);
        }

        if (strcmp(command, "list") == 0){
            list_resources();
        }
}
}
