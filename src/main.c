#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef APP_VERSION
#define APP_VERSION "0.1.0"
#endif

static void print_help(void) {
    printf("Usage: htmlscan <command> <file.html> [--max-level N]\n"
           "Commands:\n"
           "  headings   Print heading structure (h1-h6)\n"
           "  links      Print all hyperlinks (<a href>)\n"
           "  no-alt     Print images (<img>) missing alt text\n"
           "Options:\n"
           "  --help     Show this help message\n"
           "  --version  Show program version\n");
}

static int read_config_max_level(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return 6;
    int level = 6;
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        int val = 0;
        if (sscanf(line, "max_level=%d", &val) == 1 && val >= 1 && val <= 6) {
            level = val;
        }
    }
    fclose(f);
    return level;
}

static char *read_file(const char *path, size_t *out_len) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long sz = ftell(f);
    if (sz < 0) { fclose(f); return NULL; }
    rewind(f);

    char *buf = malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t n = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    buf[n] = '\0';
    *out_len = n;
    return buf;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Error: missing arguments. Use --help.\n");
        return 1;
    }
    if (strcmp(argv[1], "--help") == 0) {
        print_help();
        return 0;
    }
    if (strcmp(argv[1], "--version") == 0) {
        printf("htmlscan %s\n", APP_VERSION);
        return 0;
    }
    if (argc < 3) {
        fprintf(stderr, "Error: command and file path required.\n");
        return 1;
    }

    const char *cmd = argv[1];
    const char *filepath = argv[2];
    int max_level = read_config_max_level("/etc/htmlscan/htmlscan.conf");

    for (int i = 3; i < argc; i++) {
        if (strcmp(argv[i], "--max-level") == 0 && i + 1 < argc) {
            max_level = atoi(argv[++i]);
            if (max_level < 1 || max_level > 6) {
                fprintf(stderr, "Error: invalid --max-level (must be 1..6).\n");
                return 1;
            }
        } else {
            fprintf(stderr, "Error: unknown option '%s'.\n", argv[i]);
            return 1;
        }
    }

    size_t len = 0;
    char *html = read_file(filepath, &len);
    if (!html) {
        fprintf(stderr, "Error: cannot read file '%s'.\n", filepath);
        return 1;
    }

    HtmlResultList res;
    int rc = -1;
    if (strcmp(cmd, "headings") == 0) {
        rc = html_extract_headings(html, len, max_level, &res);
    } else if (strcmp(cmd, "links") == 0) {
        rc = html_extract_links(html, len, &res);
    } else if (strcmp(cmd, "no-alt") == 0) {
        rc = html_extract_images_no_alt(html, len, &res);
    } else {
        fprintf(stderr, "Error: unknown command '%s'.\n", cmd);
        free(html);
        return 1;
    }

    free(html);
    if (rc != 0) {
        fprintf(stderr, "Error: failed to parse HTML.\n");
        return 1;
    }

    for (size_t i = 0; i < res.count; i++) {
        printf("%s\n", res.items[i]);
    }
    html_result_free(&res);
    return 0;
}
