#ifndef PROXY_H
#define PROXY_H

#define LEN_DETECTION_BUFFER 8
#define MAX_CONNS_PER_WORKER 256
#define MAX_LEN_BUFFER_PROXY 65536

typedef struct {
    int         id;
    int         pipe[2]; ///[0] lectura (worker), [1]: escritura (acceptor)
    fd_set      readfds;
    conn_list_t conn_list;
    pthread_t   thread;
} Worker;

void workers_init(Worker[], unsigned char);
void proxy_start (proxy_t*, backend_t);

#endif // PROXY_H
