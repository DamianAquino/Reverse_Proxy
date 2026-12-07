#ifndef UTILS_H_INCLUDED
#define UTILS_H_INCLUDED

#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include "net.h"

#define OK    0
#define ERROR 1

#define LEN_MAX_LOG          512
#define LEN_MAX_LINEA        128

typedef enum {
    LOG_INFO,       /// Nivel   0
    LOG_WARNING,    ///         1
    LOG_ERROR,      ///         2
    LOG_DEBUG       ///         3
} log_t;

int  load_config       (const char*, conn_list_t*);
void log_message       (log_t, const char *);
void set_protocol      (char*, backend_t*);
void get_remote_address(int fd, struct sockaddr_in* addr);

backend_t get_server(protocol_t, conn_list_t*);

#endif // UTILS_H_INCLUDED
