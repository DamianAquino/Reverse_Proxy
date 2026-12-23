#ifndef PROXY_H
#define PROXY_H

#include "net.h"

#define LEN_DETECTION_BUFFER 8
#define MAX_CONNS_PER_WORKER 256
#define MAX_LEN_BUFFER_PROXY 65536

typedef struct {
    int             id;
    int             pipe[2]; ///[0] lectura (worker), [1]: escritura (acceptor)
    backend_list_t* backend_list;
    pthread_t       thread;
} Worker;

void* worker_loop (void*);
void  workers_init(Worker[], backend_list_t*, unsigned char);
void  proxy_start (proxy_t*, backend_t);
void  handler     (const backend_list_t*, conn_list_t*, proxy_t*, Target);
void  read_stream (const backend_list_t*, conn_list_t*);
void  set_protocol(char*, backend_t*);

#endif // PROXY_H
