#include "net.h"
#include "utils.h"

/*
void init_backend(conn_list_t* conn_list, int proxy_fd)
{
    unsigned char server_id = 100;
    int fd;
    for(int i = 0; i < conn_list -> server_count; i ++)
    {
        backend_t* server = &(conn_list -> servers[i]);
        if((fd = connect_server(server)) != ERROR)
        {
            server    -> id = server_id;
            conn_list -> server_count ++;
            server_id ++;
        }
    }
}
*/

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

int listenTcp(TcpListener* tcpListener)
{
    int opt = 1;
    struct sockaddr_in address = {0};
    tcpListener -> fd = socket(AF_INET, SOCK_STREAM, 0);
    if(tcpListener -> fd < 0) { exit(EXIT_FAILURE); }
    address.sin_family      = AF_INET;
    if (inet_pton(AF_INET, tcpListener->ip, &address.sin_addr) != 1)
        exit(EXIT_FAILURE); ///address.sin_addr.s_addr = INADDR_ANY;  // Aceptar conexiones de cualquier Interfaz
    address.sin_port        = htons(tcpListener -> port);
    setsockopt(tcpListener -> fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if(bind(tcpListener -> fd, (struct sockaddr *)&address, sizeof(address)) < 0) { exit(EXIT_FAILURE); }
    if(listen(tcpListener -> fd, MAX_CLIENTS)) { exit(EXIT_FAILURE); }

    char message[LEN_MAX_LOG + 1];
    snprintf(message, LEN_MAX_LOG, "Server start port: %d", tcpListener -> port);
    log_message(LOG_INFO, message);

    return 0;
}

int set_conn(conn_list_t* conn_list, proxy_t* net_session)
{
    if(conn_list -> session_count >= MAX_CLIENTS)
        return 1;

    int  it      = 0;
    bool seteado = false;

    while(!seteado && it < MAX_CLIENTS)
    {
        if(conn_list -> list[it].conn.state == STATE_CLOSE)
        {
            conn_list -> list[it] = *net_session;
            conn_list -> list[it].conn.state = STATE_PENDING;
            seteado = true;
        }
        else { it ++; }
    }
    conn_list -> session_count ++;

    char message[LEN_MAX_LOG + 1];
    struct sockaddr_in address;
    /// Get ip
    char ip[INET_ADDRSTRLEN];
    get_remote_address(net_session -> client_fd, &address);
    inet_ntop(AF_INET, &address.sin_addr, ip, sizeof(ip));
    /// Log
    snprintf(message, LEN_MAX_LOG, "Connection start: %s : %u", ip, (unsigned int)ntohs(address.sin_port));
    log_message(LOG_INFO, message);

    return 0;
}

void set_fds(conn_list_t* conn_list, int fd_acceptor)
{
    FD_ZERO(&(conn_list -> readfds));
    FD_SET(fd_acceptor, &(conn_list -> readfds));
    for(int i = 0; i < conn_list -> session_count; i ++)
    {
        proxy_t proxy = conn_list -> list[i];
        FD_SET(proxy.client_fd, &(conn_list -> readfds));
        if(proxy.conn.state == STATE_PROXYING)
            FD_SET(proxy.server_fd, &(conn_list -> readfds));
    }
}

void close_connection(conn_list_t* conn_list, proxy_t* proxy)
{
    close (proxy -> client_fd);
    close (proxy -> server_fd);
    FD_CLR(proxy -> client_fd, &(conn_list -> readfds));
    FD_CLR(proxy -> server_fd, &(conn_list -> readfds));
    proxy -> conn.state = STATE_CLOSE;
    conn_list -> session_count --;

    struct sockaddr_in address;
    /// Get ip's
    char server_ip[INET_ADDRSTRLEN];
    char client_ip[INET_ADDRSTRLEN];
    get_remote_address(proxy -> client_fd, &address);
    inet_ntop(AF_INET, &address.sin_addr, client_ip, sizeof(client_ip));
    get_remote_address(proxy -> server_fd, &address);
    inet_ntop(AF_INET, &address.sin_addr, server_ip, sizeof(server_ip));
    /// Log
    char message[LEN_MAX_LOG + 1];
    snprintf(message, LEN_MAX_LOG, "closed connection %s -> %s", client_ip, server_ip);
    log_message(LOG_INFO, message);
}

ssize_t recv_avaliable(int fd, unsigned char* buffer, size_t size, uint16_t flag)
{
    size_t total_bytes = 0;

    while(total_bytes < size)
    {
        ssize_t bytes_read = recv(fd, buffer + total_bytes, size - total_bytes, flag);

        /// Conexion cerrada
        if(bytes_read == 0) { return (ssize_t)bytes_read; }
        if(bytes_read < 0)
        {
            /// Interrupcion del sistema operativo
            if(errno == EINTR) { continue; }
            /// Sin mas datos que leer
            if(errno == EAGAIN || errno == EWOULDBLOCK) { return (ssize_t)total_bytes; }
            /// Error desconocido
            return -1;
        }
        total_bytes += (size_t)bytes_read;
    }
    return (ssize_t)total_bytes;
}

protocol_t detect_protocol(const unsigned char *buffer, ssize_t len)
{
    if (len < 3) { return PROTO_UNKNOWN; }

    if (buffer[0] == 0x16 && buffer[1] == 0x03) { return PROTO_TLS; }

    if (len >= 3 && memcmp(buffer, "SSH-", 4) == 0) { return PROTO_SSH; }

    if (len >= 4 && (
        memcmp(buffer, "GET ",  4) == 0 ||
        memcmp(buffer, "POST ", 5) == 0 ||
        memcmp(buffer, "HEAD ", 5) == 0 ||
        memcmp(buffer, "PUT ",  4) == 0)) { return PROTO_HTTP; }

    return PROTO_UNKNOWN;
}


