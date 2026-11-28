#define _POSIX_C_SOURCE 200809L
#include "http.h"
#include "core.h"
#include <microhttpd.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static volatile sig_atomic_t g_running = 1;
static int g_default_max_level = 6;

static void handle_signal(int sig) {
    (void)sig;
    g_running = 0;
}

struct PostBuffer {
    char *data;
    size_t size;
    size_t cap;
};

static const char *INDEX_HTML =
    "<!DOCTYPE html><html lang=\"ru\"><head><meta charset=\"utf-8\">"
    "<title>htmlscan HTTP API</title></head><body>"
    "<h2>htmlscan — Анализ HTML-страницы (Вариант 16)</h2>"
    "<p>Режим: <select id=\"cmd\">"
    "<option value=\"headings\">headings (Заголовки)</option>"
    "<option value=\"links\">links (Ссылки)</option>"
    "<option value=\"no-alt\">no-alt (Картинки без alt)</option>"
    "</select></p>"
    "<textarea id=\"html\" rows=\"8\" cols=\"60\">"
    "<h1>Заголовок</h1><a href=\"https://example.com\">Ссылка</a><img src=\"pic.png\">"
    "</textarea><br><br>"
    "<button onclick=\"runScan()\">Анализировать (POST /run)</button>"
    "<pre id=\"out\"></pre>"
    "<script>"
    "async function runScan(){"
    "  const cmd = document.getElementById('cmd').value;"
    "  const body = document.getElementById('html').value;"
    "  const res = await fetch('/run?cmd=' + cmd, {method:'POST', body});"
    "  document.getElementById('out').textContent = await res.text();"
    "}"
    "</script></body></html>";

static void json_escape_append(char **buf, size_t *len, size_t *cap, const char *s) {
    for (const char *p = s; *p; p++) {
        char esc[8];
        const char *rep = NULL;
        if (*p == '"') rep = "\\\"";
        else if (*p == '\\') rep = "\\\\";
        else if (*p == '\n') rep = "\\n";
        else if (*p == '\r') rep = "\\r";
        else if (*p == '\t') rep = "\\t";
        else {
            esc[0] = *p;
            esc[1] = '\0';
            rep = esc;
        }
        size_t rlen = strlen(rep);
        while (*len + rlen + 16 > *cap) {
            *cap *= 2;
            char *tmp = realloc(*buf, *cap);
            if (!tmp) return;
            *buf = tmp;
        }
        memcpy(*buf + *len, rep, rlen);
        *len += rlen;
    }
}

static char *build_json_response(const char *cmd, const HtmlResultList *list) {
    size_t cap = 256;
    size_t len = 0;
    char *buf = malloc(cap);
    if (!buf) return NULL;
    len += (size_t)snprintf(buf, cap, "{\"command\":\"%s\",\"count\":%zu,\"items\":[", cmd, list->count);
    for (size_t i = 0; i < list->count; i++) {
        if (i > 0) buf[len++] = ',';
        buf[len++] = '"';
        json_escape_append(&buf, &len, &cap, list->items[i]);
        buf[len++] = '"';
    }
    memcpy(buf + len, "]}\n", 4);
    return buf;
}

static enum MHD_Result send_text(struct MHD_Connection *conn, unsigned int status,
                                 const char *ctype, const char *body, int copy) {
    struct MHD_Response *resp = MHD_create_response_from_buffer(
        strlen(body), (void *)body, copy ? MHD_RESPMEM_MUST_COPY : MHD_RESPMEM_PERSISTENT);
    if (!resp) return MHD_NO;
    MHD_add_response_header(resp, "Content-Type", ctype);
    enum MHD_Result ret = MHD_queue_response(conn, status, resp);
    MHD_destroy_response(resp);
    return ret;
}

static enum MHD_Result request_handler(void *cls, struct MHD_Connection *conn,
                                       const char *url, const char *method,
                                       const char *version, const char *upload_data,
                                       size_t *upload_data_size, void **con_cls) {
    (void)cls; (void)version;

    if (*con_cls == NULL) {
        struct PostBuffer *pb = calloc(1, sizeof(struct PostBuffer));
        if (!pb) return MHD_NO;
        *con_cls = pb;
        return MHD_YES;
    }

    struct PostBuffer *pb = (struct PostBuffer *)*con_cls;

    if (strcmp(method, "POST") == 0 && *upload_data_size != 0) {
        size_t needed = pb->size + *upload_data_size + 1;
        if (needed > 1024 * 1024) return MHD_NO; /* Лимит 1 МБ */
        if (needed > pb->cap) {
            size_t new_cap = pb->cap == 0 ? 4096 : pb->cap * 2;
            while (new_cap < needed) new_cap *= 2;
            char *tmp = realloc(pb->data, new_cap);
            if (!tmp) return MHD_NO;
            pb->data = tmp;
            pb->cap = new_cap;
        }
        memcpy(pb->data + pb->size, upload_data, *upload_data_size);
        pb->size += *upload_data_size;
        pb->data[pb->size] = '\0';
        *upload_data_size = 0;
        return MHD_YES;
    }

    if (strcmp(method, "GET") == 0 && strcmp(url, "/health") == 0) {
        return send_text(conn, MHD_HTTP_OK, "application/json", "{\"status\":\"ok\"}\n", 0);
    }

    if (strcmp(method, "GET") == 0 && strcmp(url, "/") == 0) {
        return send_text(conn, MHD_HTTP_OK, "text/html; charset=utf-8", INDEX_HTML, 0);
    }

    if (strcmp(method, "POST") == 0 && strcmp(url, "/run") == 0) {
        if (!pb->data || pb->size == 0) {
            return send_text(conn, MHD_HTTP_BAD_REQUEST, "application/json",
                             "{\"error\":\"empty HTML body\"}\n", 0);
        }
        const char *cmd = MHD_lookup_connection_value(conn, MHD_GET_ARGUMENT_KIND, "cmd");
        if (!cmd || cmd[0] == '\0') cmd = "headings";

        int max_level = g_default_max_level;
        const char *lvl_str = MHD_lookup_connection_value(conn, MHD_GET_ARGUMENT_KIND, "max_level");
        if (lvl_str) {
            int v = atoi(lvl_str);
            if (v >= 1 && v <= 6) max_level = v;
        }

        HtmlResultList res;
        int rc = -1;
        if (strcmp(cmd, "headings") == 0) {
            rc = html_extract_headings(pb->data, pb->size, max_level, &res);
        } else if (strcmp(cmd, "links") == 0) {
            rc = html_extract_links(pb->data, pb->size, &res);
        } else if (strcmp(cmd, "no-alt") == 0) {
            rc = html_extract_images_no_alt(pb->data, pb->size, &res);
        } else {
            return send_text(conn, MHD_HTTP_BAD_REQUEST, "application/json",
                             "{\"error\":\"unknown cmd (use headings, links, no-alt)\"}\n", 0);
        }

        if (rc != 0) {
            return send_text(conn, MHD_HTTP_BAD_REQUEST, "application/json",
                             "{\"error\":\"failed to parse HTML\"}\n", 0);
        }

        char *json = build_json_response(cmd, &res);
        html_result_free(&res);
        if (!json) {
            return send_text(conn, MHD_HTTP_INTERNAL_SERVER_ERROR, "application/json",
                             "{\"error\":\"out of memory\"}\n", 0);
        }
        enum MHD_Result ret = send_text(conn, MHD_HTTP_OK, "application/json; charset=utf-8", json, 1);
        free(json);
        return ret;
    }

    return send_text(conn, MHD_HTTP_NOT_FOUND, "application/json",
                     "{\"error\":\"not found\"}\n", 0);
}

static void request_completed(void *cls, struct MHD_Connection *conn,
                              void **con_cls, enum MHD_RequestTerminationCode toe) {
    (void)cls; (void)conn; (void)toe;
    if (con_cls && *con_cls) {
        struct PostBuffer *pb = (struct PostBuffer *)*con_cls;
        free(pb->data);
        free(pb);
        *con_cls = NULL;
    }
}

int html_http_serve(uint16_t port, int default_max_level) {
    g_default_max_level = default_max_level;
    g_running = 1;

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_signal;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    struct MHD_Daemon *daemon = MHD_start_daemon(
        MHD_USE_INTERNAL_POLLING_THREAD, port, NULL, NULL,
        &request_handler, NULL,
        MHD_OPTION_NOTIFY_COMPLETED, &request_completed, NULL,
        MHD_OPTION_END);

    if (!daemon) {
        fprintf(stderr, "Error: failed to start HTTP server on port %u\n", port);
        return 1;
    }

    printf("htmlscan HTTP server listening on 0.0.0.0:%u\n", port);
    fflush(stdout);

    while (g_running) {
        sleep(1);
    }

    printf("Shutting down HTTP server...\n");
    MHD_stop_daemon(daemon);
    return 0;
}
