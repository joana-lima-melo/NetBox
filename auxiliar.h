#ifndef AUXILIAR_H
#define AUXILIAR_H

#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <stdio.h>
#include <sys/select.h>
#include <sys/time.h>
#include <signal.h>
#include <ctype.h>
#include <errno.h>
#define DEFAULT_DSPORT "59000"
#define DEFAULT_DSIP "tejo.tecnico.ulisboa.pt"
#define MAX_UDP_TRIES 2
#define MAX_FSIZE 10000000
#define MAX_LIST_FILES 50
#define SOCKET_TIMEOUT 5
#define UDP_BUFFER_SIZE 65536
#define MAX_VERSIONS 50

typedef struct user {
    char uid[32];
    char password[32];
    int is_logged_in;
} User;

typedef struct {
    char uid[7];
    char availability[4];
} Version;

typedef struct{
    char ip[16];
    char port[6];
} WhereInfo;

extern int fd_udp, fd_tcp, fd_server;
extern struct addrinfo *res_udp;
extern char *DSIP, *DSport;
extern char buffer_udp[UDP_BUFFER_SIZE];
extern char buffer_tcp[65536];
extern char message[256];
extern User user;
extern Version version_list[MAX_VERSIONS];
extern int version_count;
extern WhereInfo whereInfo;

void setup_udp_socket();
int send_message_udp();
ssize_t receive_message_udp();
int login(const char *line, const char *peerport);
int logout(const char *line);
int unregister(const char *line);
int publish(const char *line);
int remove_file(const char *line);
int list(const char *line);
int where(const char *line);

int setup_tcp_socket(const char *ip, const char *port);
int setup_tcp_socket_server(const char *peerport);
int send_message_tcp();
ssize_t receive_message_tcp();
int versions(const char *line);
ssize_t receive_get_header_tcp();
int receive_file_tcp(const char *filename, long size);
int get(const char *line);
void handle_peer_request(int newfd);
int valid_uid(const char *uid);
int valid_password(const char *password);
int valid_port(const char *port);
int valid_filename(const char *filename);
int valid_label(const char *label);
int valid_fsize(const char *fsize);
int valid_availability(const char *availability);
int exit_program();
void sigint_handler(int sig);
int write_all(int fd, const void *buf, size_t len);
ssize_t read_peer_request_line(int fd, char *req, size_t size);
#endif