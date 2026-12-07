#include "net.h"
#include "proxy.h"
#include "utils.h"

int main(void)
{
    /// Cargar configuracion de los backend.
    conn_list_t conn_list = {0};
    if(load_config("proxy.conf", &conn_list) != 0) { exit(EXIT_FAILURE); }

    /// Iniciar workers. Workers = cores de CPU - 1.
    unsigned char worker_count = sysconf(_SC_NPROCESSORS_ONLN);
    Worker workers[worker_count - 1];
    workers_init(workers, worker_count - 1);

    /// Poner servidor a la escucha.
    TcpListener tcpListener = { PROXY_IP, PROXY_PORT, 0, PTHREAD_MUTEX_INITIALIZER };
    if(listenTcp(&tcpListener)) { exit(EXIT_FAILURE); }

    int next_worker = 0;
    while(1)
    {
        int fd = accept(tcpListener.fd, NULL, NULL);
        if(fd < 0)
        {
            log_message(LOG_ERROR, "accept");
            continue;
        }
        if(write(workers[next_worker].pipe[1], &fd, sizeof(int)) != sizeof(int))
        {
            log_message(LOG_ERROR, "write_pipe");
            close(fd);
        }
        next_worker = (next_worker + 1) % worker_count;
    }
    exit(EXIT_SUCCESS);
}

