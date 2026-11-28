#ifndef HTMLSCAN_HTTP_H
#define HTMLSCAN_HTTP_H

#include <stdint.h>

/* Запускает HTTP-сервер на 0.0.0.0:port и блокирует поток до SIGINT/SIGTERM */
int html_http_serve(uint16_t port, int default_max_level);

#endif
