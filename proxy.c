#include "net.h"
#include "proxy.h"
#include "utils.h"

void init_workers(Worker workers[], unsigned char cores)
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
    Worker worker      = *(Worker*) arg;
    int    fd_acceptor = worker.pipe[1];
    conn_t conn;

    while(1)
    {
        set_fds(fd_acceptor, &(worker.conn_list));
        select (MAX_CONNS_PER_WORKER, &(worker.readfds), NULL, NULL, NULL);

        /// Verifica si se recibio una conexion o un cliente envio datos.
        if(FD_ISSET(fd_acceptor, &worker.readfds))
        {
            read(fd_acceptor, &(conn.fd), sizeof(int));
            set_conn(&conn, &(worker.conn_list));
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
        conn_t conn = conn_list -> list[pos];;
        if(conn.state != STATE_CLOSE)
        {
            if(FD_ISSET(conn.fd, &(conn_list -> readfds)))
            {
                encontrado = true;
                handler(&conn, conn_list);
            }
        }
        else { pos ++; }
    }
}

void handler(conn_t* conn, conn_list_t* conn_list)
{
    if(conn -> state == STATE_PENDING)
    {
        unsigned char detection_buffer[8];
        ssize_t bytes_read = recv(conn -> fd, detection_buffer, 8, MSG_PEEK);
        if(bytes_read <= 0)
        {
            close_connection(&(conn_list -> readfds), conn);
            return;
        }
        detection_buffer[bytes_read] = '\0';
        conn -> protocol = detect_protocol(detection_buffer, bytes_read);
        conn -> state    = STATE_DETECTED;
    }
    if(conn -> state == STATE_DETECTED)
    {
        backend_t backend = get_server(conn, conn_list);
        start_proxy(conn, backend);
        conn -> state = STATE_PROXYING;
    }
    if(conn -> state == STATE_PROXYING)
    {

    }

}

void start_proxy(conn_t* conn, backend_t backend)
{

}


