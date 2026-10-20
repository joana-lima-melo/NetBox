#ifndef AUXILIAR_H
#define AUXILIAR_H

#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <string.h>
#include <stdio.h>
#include <sys/time.h>
#include <signal.h>
#include <ctype.h>
#define DEFAULT_DSPORT "59000"
#define DEFAULT_DSIP "tejo.tecnico.ulisboa.pt"
#define MAX_RESOURCES 50

typedef struct resource{
    char name[25];
    long fsize;
    char label[21];
} Resource;

typedef struct user {
    char uid[7];
    char password[9];
    int is_logged_in;
    Resource resources[MAX_RESOURCES];
    int num_resources;
} User;

extern int fd, errcode;
extern ssize_t n;
extern socklen_t addrlen;
extern struct addrinfo hints, *res;
extern struct sockaddr_in addr;
extern char line[256];
extern char buffer[2048];
extern char message[256];
extern char extra[16];
extern User user;

int send_message(const char *message);
int login(const char *line, const char *peerport);
int valida_filename(const char *filename);
int valida_label(const char *label);
int logout();
int unregister(); 
int exit_program();
int publish(const char *line);
int remove_resource(const char *line);
int list_resources();

#endif