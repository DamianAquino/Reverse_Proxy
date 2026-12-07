#include "net.h"
#include "proxy.h"
#include "utils.h"

void workers_init(Worker workers[], unsigned char cores)
{
    for(int i = 0; i < cores; i ++)
    {
        workers[i].id = i;
        if(pipe(workers[i].pipe) < 0) { exit(EXIT_FAILURE); }
        pthread_create(&workers[i].thread, NULL, worker_loop, &workers[i]);
    }
}

void* worker_loop(void* arg)
{
    Worker  worker      = *(Worker*) arg;
    int     fd_acceptor = worker.pipe[1];
    proxy_t proxy;

    while(1)
    {
        set_fds(&(worker.conn_list), fd_acceptor);
        select (MAX_CONNS_PER_WORKER, &(worker.readfds), NULL, NULL, NULL);

        /// Verifica si se recibio una conexion o un cliente envio datos.
        if(FD_ISSET(fd_acceptor, &worker.readfds))
        {
            read(fd_acceptor, &(proxy.client_fd), sizeof(int));
            set_conn(&(worker.conn_list), &proxy);
        }
        else
            read_stream(&(worker.conn_list));

    }
    return (void*) OK;
}

void read_stream(conn_list_t* conn_list)
{
    bool encontrado = false;
    int  pos        = 0;

    while(!encontrado && pos < conn_list -> session_count)
    {
        proxy_t proxy = conn_list -> list[pos];
        if(proxy.conn.state != STATE_CLOSE)
        {
            if(FD_ISSET(proxy.client_fd, &(conn_list -> readfds)))
            {
                encontrado = true;
                handler(conn_list, &proxy, TARGET_SERVER);
            }
            if(FD_ISSET(proxy.server_fd, &(conn_list -> readfds)))
            {
                encontrado = true;
                handler(conn_list, &proxy, TARGET_CLIENT);
            }
        }
        else { pos ++; }
    }
}

void handler(conn_list_t* conn_list, proxy_t* proxy, Target t)
{
    int target_fd = (t == TARGET_SERVER) ? proxy -> server_fd : proxy -> client_fd;
    int source_fd = (t == TARGET_CLIENT) ? proxy -> server_fd : proxy -> client_fd;
    ssize_t bytes_read;

    if(proxy -> conn.state == STATE_PENDING)
    {
        unsigned char detection_buffer[LEN_DETECTION_BUFFER];
        bytes_read = recv_avaliable(source_fd, detection_buffer, LEN_DETECTION_BUFFER, MSG_PEEK);
        if(bytes_read <= 0)
        {
            close_connection(conn_list, proxy);
            return;
        }
        detection_buffer[bytes_read] = '\0';
        proxy -> conn.protocol       = detect_protocol(detection_buffer, bytes_read);
        proxy -> conn.state          = STATE_DETECTED;
    }
    if(proxy -> conn.state == STATE_DETECTED)
    {
        backend_t backend = get_server(proxy -> conn.protocol, conn_list);
        proxy -> conn.server_id = backend.id;
        proxy_start(proxy, backend);
        proxy -> conn.state = STATE_PROXYING;
    }
    if(proxy -> conn.state == STATE_PROXYING)
    {
        unsigned char buffer[MAX_LEN_BUFFER_PROXY];
        bytes_read = recv_avaliable(source_fd, buffer, MAX_LEN_BUFFER_PROXY, 0);
        send(target_fd, buffer, bytes_read, 0);
    }
}

void proxy_start(proxy_t* proxy, backend_t backend)
{
    proxy -> server_fd = connect_server(&backend);
}


