#ifndef HTMLSCAN_CORE_H
#define HTMLSCAN_CORE_H

#include <stddef.h>

typedef struct {
    char **items;
    size_t count;
    size_t capacity;
} HtmlResultList;

void html_result_init(HtmlResultList *list);
void html_result_free(HtmlResultList *list);

int html_extract_headings(const char *html, size_t len, int max_level, HtmlResultList *out);
int html_extract_links(const char *html, size_t len, HtmlResultList *out);
int html_extract_images_no_alt(const char *html, size_t len, HtmlResultList *out);

#endif
