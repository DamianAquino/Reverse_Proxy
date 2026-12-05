#include "net.h"
#include "utils.h"

protocol_t detect_protocol(const unsigned char *buffer, ssize_t len)
{
    if (len < 3) { return PROTO_UNKNOWN; }

    if (buffer[0] == 0x16 && buffer[1] == 0x03) { return PROTO_TLS; }

    if (len >= 3 && memcmp(buffer, "SSH", 4) == 0) { return PROTO_SSH; }

    if (len >= 4 && (
        memcmp(buffer, "GET ",  4) == 0 ||
        memcmp(buffer, "POST ", 5) == 0 ||
        memcmp(buffer, "HEAD ", 5) == 0 ||
        memcmp(buffer, "PUT ",  4) == 0)) {
        return PROTO_HTTP;
    }
    return PROTO_UNKNOWN;
}

void init_backend(int proxy_fd, conn_list_t* conn_list)
{
    unsigned char server_id = 100;
    int fd;
    for(int i = 0; i < conn_list -> server_count; i ++)
    {
        backend_t* server = &(conn_list -> servers[i]);
        if((fd = connect_server(server)) != ERROR)
        {
            server    -> agent_fd = fd;
            server    -> id = server_id;
            conn_list -> server_count ++;
            server_id ++;
        }
    }
}

int connect_server(backend_t* server)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if(fd < 0) { return ERROR; }

    struct sockaddr_in address = {0};
    address.sin_family         = AF_INET;
    address.sin_port           = htons(server -> backend_port);
    address.sin_addr.s_addr    = inet_addr(server -> backend_ip);

    if(connect(fd, (struct sockaddr *)&address, sizeof(struct sockaddr_in)) < 0)
    {
        char message[LEN_MAX_LOG + 1];
        snprintf   (message, LEN_MAX_LOG, "Err connect internal server %s:%d", server -> backend_ip, server -> backend_port);
        log_message(LOG_WARNING, message);
        close      (fd);
        return ERROR;
    }
    return fd;
}

int init_network(conn_t* server, const char* ip, int port)
{
    int opt = 1;
    server -> fd = socket(AF_INET, SOCK_STREAM, 0);
    server -> address.sin_family      = AF_INET;
    server -> address.sin_addr.s_addr = inet_addr(ip); ///address.sin_addr.s_addr = INADDR_ANY;  // Aceptar conexiones de cualquier Interfaz
    server -> address.sin_port        = htons(port);
    setsockopt(server -> fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    setsockopt(server -> fd, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt));

    bind(server -> fd, (struct sockaddr *)&server -> address, sizeof(server -> address));
    listen(server -> fd, MAX_CLIENTS);

    char message[LEN_MAX_LOG + 1];
    snprintf(message, LEN_MAX_LOG, "Server start port: %d", port);
    log_message(LOG_INFO, message);

    return 0;
}

int set_conn(conn_t* net_session, conn_list_t* conn_list)
{
    if(conn_list -> session_count >= MAX_CLIENTS)
        return 1;

    conn_list -> session_count ++;

    int  it = 0;
    bool seteado = false;

    while(!seteado && it < MAX_CLIENTS)
    {
        if(conn_list -> list[it].fd == STATE_CLOSE)
        {
            conn_list -> list[it] = *net_session;
            conn_list -> list[it].state = STATE_PENDING;
            seteado = true;
        }
        else { it ++; }
    }
    pthread_mutex_init(&(net_session -> mutex), NULL);

    /// log
    char message[LEN_MAX_LOG + 1];
    char ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &(net_session -> address.sin_addr), ip, sizeof(ip));
    snprintf(message, LEN_MAX_LOG, "Connection start: %s : %u", ip, (unsigned int)ntohs(net_session -> address.sin_port));
    log_message(LOG_INFO, message);

    return 0;
}

void set_fds(int fd_acceptor, conn_list_t* conn_list)
{
    FD_ZERO(&(conn_list -> readfds));
    FD_SET(fd_acceptor, &(conn_list -> readfds));
    for(int i = 0; i < conn_list -> session_count; i ++)
        FD_SET(conn_list -> list[i].fd, &(conn_list -> readfds));
}

void close_connection(fd_set* readfds, conn_t* conn)
{
    pthread_mutex_lock(&(conn -> mutex));
    close(conn -> fd);
    FD_CLR(conn -> fd, readfds);
    conn -> state = STATE_CLOSE;
    pthread_mutex_unlock(&(conn -> mutex));
    char message[LEN_MAX_LOG + 1];
    snprintf(message, LEN_MAX_LOG, "client disconnected %s", inet_ntoa(conn -> address.sin_addr));
}


