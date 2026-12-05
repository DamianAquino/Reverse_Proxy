#ifndef NET_H
#define NET_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/select.h>
#include <netinet/in.h>

#define PROXY_IP    "127.0.0.1"
#define PROXY_PORT   8080
#define BACKEND_IP  "127.0.0.1"
#define BACKEND_PORT 8081

#define MAGIC_NUMBER     0x71624345
#define MAX_CLIENTS      4 + 16
#define MAX_SERVERS      10
#define MAX_LISTEN_PORTS 20
#define LEN_BUFFER_PROXY 65536

typedef enum {
    PROTO_UNKNOWN,
    PROTO_HTTP,
    PROTO_TLS,
    PROTO_SSH
} protocol_t;

typedef enum {
    STATE_CLOSE,
    STATE_PENDING,
    STATE_DETECTED,
    STATE_PROXYING
} conn_state_t;

typedef struct {
    unsigned char id;
    protocol_t    protocol;         /// HTTP / TLS / SSH
    int           agent_fd;
    char          backend_ip[40];
    int           backend_port;
    int           agent_port;
} backend_t;

typedef struct {
    int                server_id;
    protocol_t         protocol;
    conn_state_t       state;
    pthread_mutex_t    mutex;
    struct sockaddr_in address;
} conn_t;

typedef struct {
    int client_fd;
    int server_fd;
    conn_t* conn;
} proxy_t;

typedef struct {
    backend_t   servers[MAX_SERVERS];
    conn_t      list[MAX_CLIENTS];
    fd_set      readfds;
    int         session_count;
    int         server_count;
} conn_list_t;

typedef struct {
    bool   is_active;
    double cpu_usage;
    double ram_usage;
} metrics_t;

int   connect_server   (backend_t*);
int   init_network     (conn_t*, const char*, int);
int   set_conn         (conn_t*, conn_list_t*);
void  set_fds          (int, conn_list_t*);
void  init_backend     (int, conn_list_t*);
void  close_connection (fd_set*, conn_t*);
void  read_stream      (conn_list_t*);
void  handler          (conn_t*, conn_list_t*);
void* worker_loop      (void*);

protocol_t detect_protocol(const unsigned char*, ssize_t);

#endif // NET_H
