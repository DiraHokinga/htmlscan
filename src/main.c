#include <stdio.h>

#ifndef APP_VERSION
#define APP_VERSION "0.1.0"
#endif

int main(void) {
    printf("htmlscan %s\n", APP_VERSION);
    return 0;
}
