#include "auxiliar.h"

int login(const char *line, const char *peerport){
    char reply_cmd[16], status[16];
    if (user.is_logged_in == 1 ) {//para evitar dar login quando ja estás logged in (se calhar foi isso que te aconteceu quando te deu aquele erro da password dar errada mesmo que nunca tivvesses feito login com esse UID)
                printf("Já existe um utilizador com sessão iniciada. Faz logout primeiro.\n");
                return 0;
            }
    if (sscanf(line, "login %s %s %s", user.uid, user.password, extra) != 2) {
                printf("Uso: login UID password\n");
                return 0;
    }

    if (strlen(user.uid) != 6 || strlen(user.password) != 8) {
                printf("UID deve ter 6 caracteres e password deve ter 8 caracteres.\n");
                return 0;
    }

    if (strspn(user.uid, "0123456789") != 6) {
                printf("UID inválido: deve ter exatamente 6 dígitos\n");
                return 0;
    }
            
    if (strspn(user.password, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789") != 8) {
                printf("Password inválida: deve ter exatamente 8 caracteres alfanuméricos\n");
                return 0;
    }
            

    // Se chegou aqui, UID e password são válidos
    sprintf(message, "LIN %s %s %s\n", user.uid, user.password, peerport); // Tá no enunciado que a mensagem de login para o DS tem de ir com LIN
    send_message(message);
    addrlen = sizeof(addr);
    n = recvfrom(fd, buffer, 2048, 0,
            (struct sockaddr *)&addr, &addrlen);
            
    //o exit, freeaddinfo e close são só final com a flag exit para fechar o socket
    if (n == -1){
        perror("Error receiving message from DS");
        return 0;
    }

    //As messagens pedidas no enunciado - corrigia-as faltava ler o RLI
    buffer[n] = '\0';
    if (sscanf(buffer, "%s %s", reply_cmd, status) == 2 && strcmp(reply_cmd, "RLI") == 0) {
        if (strncmp(status, "OK", 2) == 0) {
            printf("Successfull login.\n");
            user.is_logged_in = 1;
            return 1;
        } 
        else if (strncmp(status, "NOK", 3) == 0) {
            printf("Incorrect login attempt.\n");
            return 0;
        } 
        else if (strncmp(status, "REG", 3) == 0) {
            printf("New user registered.\n");
            user.is_logged_in = 1; 
            return 1;
        } 
        else if (strcmp(status, "ERR") == 0) {
            printf("Syntax or parameter error.\n");
            return 0;
        } 
    }
return 0;   
}

int valida_label(const char *label) {
    int len = strlen(label);

    // 1. Comprimento total: máximo 20 caracteres
    if (len < 1 || len > 20) {
        return 0;
    }

    // 2. Todos os caracteres devem ser alfanuméricos ou '_'
    for (int i = 0; i < len; i++) {
        char c = label[i];
        if (!isalnum((unsigned char)c) && c != '_') {
            return 0;
        }
    }

    return 1; // passou em todos os testes
}

int send_message(const char *message) {
    n = sendto(fd, message, strlen(message), 0, res->ai_addr, res->ai_addrlen);
    if (n == -1) {
        exit (1);
    }
    return 0;
}

int valida_filename(const char *filename) {
    int len = strlen(filename);

    // 1. Comprimento total: máximo 24 caracteres
    if (len < 1 || len > 24) {
        return 0;
    }

    // 2. Encontrar o último ponto (separador entre base e extensão)
    const char *dot = strrchr(filename, '.');
    if (dot == NULL) {
        return 0; // não tem ponto nenhum
    }

    // 3. A extensão deve ter exatamente 3 caracteres
    int ext_len = strlen(dot + 1); // dot aponta para o '.', dot+1 é o que vem a seguir
    if (ext_len != 3) {
        return 0;
    }

    // 4. A extensão deve ser só alfanumérica
    for (int i = 0; i < 3; i++) {
        if (!isalnum((unsigned char)dot[1 + i])) {
            return 0;
        }
    }

    // 5. A base (tudo antes do ponto) não pode estar vazia
    int base_len = dot - filename; // nº de caracteres antes do ponto
    if (base_len < 1) {
        return 0;
    }

    // 6. A base só pode ter letras, dígitos, '-' e '_'
    for (int i = 0; i < base_len; i++) {
        char c = filename[i];
        if (!isalnum((unsigned char)c) && c != '-' && c != '_') {
            return 0;
        }
    }

    return 1; // passou em todos os testes
}

int logout(){
    char reply_cmd[16], status[16]; 
    if (user.is_logged_in !=1 ) { //se o user não estiver logged in verifico primeiro localmente só no caso(tenho de perguntar a stora se faz senitdio tho)
        printf("User not logged in.\n"); return 0; 
    }

    sprintf(message, "LOU %s %s\n", user.uid, user.password); // Tá no enunciado que a mensagem de logout para o DS tem de ir com LOU
    send_message(message);

    addrlen = sizeof(addr);
    n = recvfrom(fd, buffer, 2048, 0,
            (struct sockaddr *)&addr, &addrlen);

    if (n == -1){
        perror("Error receiving message from DS");
        return 0;
    }

    //As messagens pedidas no enunciado - corrigia-as faltava ler o RLO
    buffer[n] = '\0';
    if (sscanf(buffer, "%s %s", reply_cmd, status) == 2 && strcmp(reply_cmd, "RLO") == 0) {
        if (strncmp(status, "OK", 2) == 0) {
            printf("Successfull logout.\n");
            user.is_logged_in = 0;
            return 0;
        } 
        else if (strncmp(status, "NLG", 3) == 0) {
            printf("User not logged in.\n");
            return 0;
        } 
        else if (strncmp(status, "UNR", 3) == 0) {
            printf("Unknown user.\n");
            return 0;
        }
        else if (strncmp(status, "WRP", 3) == 0) {
            printf("Wrong password.\n");
            return 0;
        } 
        else if (strcmp(status, "ERR") == 0) {
            printf("Syntax or parameter error.\n");
            return 0;
        }
    }
    return 1;
}

int unregister(){
    char reply_cmd[16], status[16]; 
    if (user.is_logged_in !=1 ) { //se o user não estiver logged in verifico primeiro localmente só no caso(tenho de perguntar a stora se faz senitdio tho)
        printf("User not logged in.\n"); return 0; 
    }

    sprintf(message, "UNR %s %s\n", user.uid, user.password); // Tá no enunciado que a mensagem de unregister para o DS tem de ir com UNR
    send_message(message);

    addrlen = sizeof(addr);
    n = recvfrom(fd, buffer, 2048, 0,
            (struct sockaddr *)&addr, &addrlen);

    if (n == -1){
        perror("Error receiving message from DS");
        return 0;
    }

    //As messagens pedidas no enunciado - corrigia-as faltava ler o RUR
    buffer[n] = '\0';
    if (sscanf(buffer, "%s %s", reply_cmd, status) == 2 && strcmp(reply_cmd, "RUR") == 0) {
        if (strncmp(status, "OK", 2) == 0) {
            printf("Successfull unregister.\n");
            user.is_logged_in = 0;
            return 1;
        } 
        else if (strncmp(status, "NOK", 3) == 0) {
            printf("User not logged in.\n");
            return 0;
        } 
        else if (strncmp(status, "UNR", 3) == 0) {
            printf("Unknown user.\n");
            return 0;
        } 
        else if (strncmp(status, "WRP", 3) == 0) {
            printf("Wrong password.\n");
            return 0;
        } 
        else if (strcmp(status, "ERR") == 0) {
            printf("Syntax or parameter error.\n");
            return 0;
        }
    }
    return 0;
}

int exit_program(){
    if (user.is_logged_in == 1 ) { //está na seccao 3.1 do enunciado isto é só um commando local com verificaçoes locais
        printf("Please logout first before exiting.\n"); 
        return 0;
    }
    freeaddrinfo(res);
    close(fd);
    exit(0);
}

int publish(const char *line) {
    char reply_cmd[16], status[16];
    if (user.is_logged_in !=1 ) { //se o user não estiver logged in verifico primeiro localmente só no caso(tenho de perguntar a stora se faz senitdio tho)
        printf("User not logged in.\n");
        return 0;
    }

    char filename[25];
    long fsize;
    char label[21];

    if(sscanf(line, "publish %24s %20s %15s", filename, label, extra) != 2) {
        printf("Uso: publish filename label\n");
        return 0;
    }
    if (!valida_filename(filename)) {
        printf("Nome de ficheiro inválido.\n");
        return 0;
    }

    if (!valida_label(label)) {
        printf("Label inválida.\n");
        return 0;
    }

    struct stat st;
    if (stat(filename, &st) == -1) {
        printf("Ficheiro não encontrado localmente.\n");
        return 0;
    }
    fsize = st.st_size;

    sprintf(message, "PUB %s %s %s %ld %s\n", user.uid, user.password, filename, fsize, label);
    send_message(message); 
    addrlen = sizeof(addr);
    n = recvfrom(fd, buffer, 2048, 0,
            (struct sockaddr *)&addr, &addrlen);
    
    //o exit, freeaddinfo e close são só final com a flag exit para fechar o socket
    if (n == -1){
        perror("Error receiving message from DS");
        return 0;
    }

    buffer[n] = '\0';
    if (sscanf(buffer, "%s %s", reply_cmd, status) == 2 && strcmp(reply_cmd, "RPB") == 0) {
        if (strncmp(status, "OK", 2) == 0) {
            printf("Successfull publication.\n");
            Resource *r = &user.resources[user.num_resources];
            strcpy(r->name, filename);
            r->fsize = fsize;
            strcpy(r->label, label);
            user.num_resources++;
            return 1;                   
        } 
        else if (strncmp(status, "NOK", 3) == 0) {
            printf("Unsuccessful publication.\n");
            return 0;
        } 
        else if (strncmp(status, "NLG", 3) == 0) {
            printf("User not logged in.\n"); 
            return 0;
        }
        else if (strcmp(status, "WRP") == 0) {
            printf("Incorrect password.\n");
            return 0;
        }
        else if(strcmp(status, "UNR") == 0) {
            printf("User not logged in.\n");
            return 0;
        }
        else if (strcmp(status, "ERR") == 0) {
            printf("Syntax or parameter error.\n");
            return 0;
        } 
    }
    return 0;
}

int remove_resource(const char *line){
    char reply_cmd[16], status[16];
    if (user.is_logged_in != 1 ){ //tem de estar logged in
        printf("Já existe um utilizador com sessão iniciada. Faz logout primeiro.\n");
        return 0;
    }

    char filename[25];

    if (sscanf(line, "remove %s %s", filename, extra) != 1) {
        printf("Uso: remove filename\n");
        return 0;
    }

    sprintf(message, "REM %s %s %s\n", user.uid, user.password, filename); // Tá no enunciado que a mensagem de logout para o DS tem de ir com LOU
    send_message(message);

    addrlen = sizeof(addr);
    n = recvfrom(fd, buffer, 2048, 0,
            (struct sockaddr *)&addr, &addrlen);

    if (n == -1){
        perror("Error receiving message from DS");
        return 0;
    }

    buffer[n] = '\0';
    if (sscanf(buffer, "%s %s", reply_cmd, status) == 2 && strcmp(reply_cmd, "RRM") == 0) {
        if (strncmp(status, "OK", 2) == 0) {
            printf("Successfully removal.\n");
            return 1;                 
        } 
        else if (strncmp(status, "NOK", 3) == 0) {
            printf("Unsuccessful removal(possibly wrong user).\n");
            return 0;
        } 
        else if (strncmp(status, "NLG", 3) == 0) {
            printf("User not logged in.\n");
            return 0; 
        }
        else if (strcmp(status, "WRP") == 0) {
            printf("Incorrect password.\n");
            return 0;
        }
        else if(strcmp(status, "UNR") == 0) {
            printf("User unregistered.\n");
            return 0;
        }
        else if (strcmp(status, "ERR") == 0) {
            printf("Syntax or parameter error.\n");
            return 0;
        } 
    
    }
    return 0;
}

int list_resources(){
    char reply_cmd[16], status[16];
    sprintf(message, "LST\n");
    send_message(message);

    addrlen = sizeof(addr);
    n = recvfrom(fd, buffer, 2048, 0,
            (struct sockaddr *)&addr, &addrlen);

    if (n == -1){
        perror("Error receiving message from DS");
        return 0;
    }

    buffer[n] = '\0';
    int bytes_read= 0;
    if (sscanf(buffer, "%s %s%n", reply_cmd, status, &bytes_read) == 2 && strcmp(reply_cmd, "RLS") == 0) {
        if (strncmp(status, "OK", 2) == 0) {

            char *ptr = buffer + bytes_read;
            char *token= strtok(ptr, " ");
            int counter = 0;
            while (token != NULL) {
                printf("%d: %s\n", counter + 1, token);
                token = strtok(NULL, " ");
                counter++;
            }
            
            if (counter == 0) {
                printf("No resources found.\n");
                return 0;
            }

            printf("Successfully listed.\n");
            return 1;                 
        } 
        else if (strncmp(status, "NOK", 3) == 0) {
            printf("No resources found.\n");
            return 0;
        } 
        
        else if (strcmp(status, "ERR") == 0) {
            printf("Syntax or parameter error.\n");
            return 0;
        } 
    
    }
    return 0;
}