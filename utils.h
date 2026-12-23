#ifndef UTILS_H_INCLUDED
#define UTILS_H_INCLUDED

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <pthread.h>
#include "net.h"

#define OK    0
#define ERROR 1

#define LEN_MAX_LOG   512
#define LEN_MAX_LINEA 128

typedef enum {
    LOG_INFO,       /// Nivel   0
    LOG_WARNING,    ///         1
    LOG_ERROR,      ///         2
    LOG_DEBUG       ///         3
} log_t;

void log_message(log_t, const char *);

#endif // UTILS_H
