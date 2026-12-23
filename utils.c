#include "net.h"
#include "utils.h"

static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;

void set_protocol(char* token, backend_t* backend)
{
    if(!strcmp(token, "http"))
        backend -> protocol = PROTO_HTTP;
    if(!strcmp(token, "tls"))
        backend -> protocol = PROTO_TLS;
    if(!strcmp(token, "ssh"))
        backend -> protocol = PROTO_SSH;
}

int load_config(const char* filename, backend_list_t* backend_list)
{
    FILE* file = fopen(filename, "r");
    if(!file)
    {
        log_message(LOG_ERROR, "Err config file.");
        return -1;
    }

    memset(backend_list, 0, sizeof(backend_list_t));
    int   server_count = 0;
    char  regla[LEN_MAX_LINEA];
    char* token;

    while(server_count < MAX_SERVERS && fgets(regla, LEN_MAX_LINEA, file))
    {
        backend_t server = {0};
        /// Cargar protocol
        token = strtok(regla, " \t\r\n");
        if(token == NULL || token[0] == '#') continue;
        set_protocol(token, &server);
        /// Cargar backend_ip
        token = strtok(NULL, " \t\r\n");
        if(token == NULL) continue;
        strcpy(server.backend_ip, token);
        /// Cargar backend_port
        token = strtok(NULL, " \t\r\n");
        if(token == NULL) continue;
        server.backend_port = atoi(token);

        backend_list -> servers[server_count] = server;
        server_count ++;
    }
    fclose(file);
    backend_list -> server_count = server_count;
    return server_count;
}

void log_message(log_t level, const char *mensaje)
{
    const char *niveles[] = { "LOG_NFO", "LOG_WARNING", "LOG_ERROR", "LOG_DEBUG" };

    if (level < LOG_INFO || level > LOG_DEBUG || mensaje == NULL) { return; }

    pthread_mutex_lock(&log_mutex);

    FILE *log_file = fopen("../server.log", "a");

    if (log_file == NULL)
    {
        perror("Error al abrir server.log");
        pthread_mutex_unlock(&log_mutex);
        return;
    }

    time_t ahora = time(NULL);
    struct tm tiempo;
    localtime_r(&ahora, &tiempo);

    char fecha[20];
    strftime(fecha, sizeof(fecha), "%Y-%m-%d %H:%M:%S", &tiempo);
    fprintf(log_file, "[%s] [%s] %s\n", fecha, niveles[level], mensaje);

    fclose(log_file);
    pthread_mutex_unlock(&log_mutex);
}

void get_remote_address(int fd, struct sockaddr_in* addr)
{
    socklen_t addr_len = sizeof(*addr);

    if (getpeername(fd, (struct sockaddr *)addr, &addr_len) == -1)
    {
        perror("getpeername");
        return;
    }
    char ip[INET_ADDRSTRLEN];

    if (inet_ntop(AF_INET, &addr->sin_addr, ip, sizeof(ip)) == NULL)
    {
        perror("inet_ntop");
        return;
    }
}

const backend_t* get_server(const backend_list_t* backend_list, protocol_t protocol)
{
    if (backend_list == NULL) { return NULL; }

    for(int i = 0; i < backend_list -> server_count; i++)
        if(backend_list -> servers[i].protocol == protocol)
            return &(backend_list -> servers[i]);
    return NULL;
}


