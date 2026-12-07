#ifndef NET_H
#define NET_H

#include <errno.h>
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

typedef struct {
    char            ip[INET_ADDRSTRLEN];
    int             port;
    int             fd;
    pthread_mutex_t mutex;
} TcpListener;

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

typedef enum {
    TARGET_CLIENT,
    TARGET_SERVER
} Target;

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
} conn_t;

typedef struct {
    conn_t conn;
    int    client_fd;
    int    server_fd;
} proxy_t;

typedef struct {
    backend_t servers[MAX_SERVERS];
    proxy_t   list[MAX_CLIENTS];
    fd_set    readfds;
    int       session_count;
    int       server_count;
} conn_list_t;

typedef struct {
    bool   is_active;
    double cpu_usage;
    double ram_usage;
} metrics_t;

int   listenTcp       (TcpListener*);
int   connect_server  (backend_t*);
int   set_conn        (conn_list_t*, proxy_t*);
void  set_fds         (conn_list_t*, int);
void  init_backend    (conn_list_t*, int);
void  close_connection(conn_list_t*, proxy_t*);
void  read_stream     (conn_list_t*);
void  handler         (conn_list_t*, proxy_t*, Target);
void* worker_loop     (void*);

ssize_t    recv_avaliable (int, unsigned char*, size_t, uint16_t);
protocol_t detect_protocol(const unsigned char*, ssize_t);

#endif // NET_H
