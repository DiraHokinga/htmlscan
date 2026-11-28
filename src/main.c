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

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Error: missing arguments. Use --help.\n");
        return 1;
    }
    if (strcmp(argv, "--help") == 0) {
        print_help();
        return 0;
    }
    if (strcmp(argv, "--version") == 0) {
        printf("htmlscan %s\n", APP_VERSION);
        return 0;
    }
    fprintf(stderr, "Error: commands not connected yet.\n");
    return 1;
}
