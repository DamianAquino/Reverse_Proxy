#ifndef PROXY_H
#define PROXY_H

#define MAX_CONNS_PER_WORKER 256

typedef struct {
    int            id;
    int            pipe[2]; ///[0] lectura (worker), [1]: escritura (acceptor)
    fd_set         readfds;
    conn_list_t    conn_list;
    pthread_t      thread;
} Worker;

void init_workers(Worker[], unsigned char);
void start_proxy (conn_t*, backend_t);

#endif // PROXY_H
