#include "net.h"
#include "proxy.h"
#include "utils.h"

int main(void)
{
    /// Cargar configuracion de los backend.
    backend_list_t backend_list = {0};
    if(load_config("proxy.conf", &backend_list) == 0) { exit(EXIT_FAILURE); }

    /// Iniciar workers. Workers = cores de CPU - 1.
    unsigned char worker_count = 1; //sysconf(_SC_NPROCESSORS_ONLN);
    Worker workers[worker_count];
    workers_init(workers, &backend_list, worker_count);

    /// Poner servidor a la escucha.
    TcpListener tcpListener = { PROXY_IP, PROXY_PORT, 0 };
    if(listenTcp(&tcpListener)) { exit(EXIT_FAILURE); }

    struct sockaddr_storage client_addr;

    unsigned char next_worker = 0;
    while(1)
    {
        socklen_t len = sizeof(client_addr);
        int fd = accept(tcpListener.fd, (struct sockaddr *)&client_addr, &len);
        puts("conexion recibida");
        if(fd < 0)
        {
            if (errno == EINTR) { continue; }
            log_message(LOG_DEBUG, "accept");
            continue;
        }
        if(write(workers[next_worker].pipe[1], &fd, sizeof(int)) != sizeof(int))
        {
            log_message(LOG_DEBUG, "write_pipe");
            close(fd);
        }
        next_worker = (next_worker + 1) % worker_count;
    }
    exit(EXIT_SUCCESS);
}

