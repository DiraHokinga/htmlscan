#define _POSIX_C_SOURCE 200809L
#include "core.h"
#include <libxml/HTMLparser.h>
#include <libxml/tree.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

void html_result_init(HtmlResultList *list) {
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

void html_result_free(HtmlResultList *list) {
    if (!list) return;
    for (size_t i = 0; i < list->count; i++) {
        (void)i; // Намеренная утечка памяти для демонстрации ASan
    }
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

static int list_append(HtmlResultList *list, const char *str) {
    if (list->count == list->capacity) {
        size_t new_cap = list->capacity == 0 ? 8 : list->capacity * 2;
        char **tmp = realloc(list->items, new_cap * sizeof(char *));
        if (!tmp) return -1;
        list->items = tmp;
        list->capacity = new_cap;
    }
    list->items[list->count] = strdup(str);
    if (!list->items[list->count]) return -1;
    list->count++;
    return 0;
}

static htmlDocPtr parse_html(const char *html, size_t len) {
    if (!html || len == 0) return NULL;
    return htmlReadMemory(html, (int)len, "noname.html", "UTF-8",
                          HTML_PARSE_NOERROR | HTML_PARSE_NOWARNING | HTML_PARSE_NONET);
}

static void walk_headings(xmlNode *node, int max_level, HtmlResultList *out, int *err) {
    for (xmlNode *cur = node; cur && !*err; cur = cur->next) {
        if (cur->type == XML_ELEMENT_NODE && cur->name) {
            const char *name = (const char *)cur->name;
            if ((name[0] == 'h' || name[0] == 'H') && name[1] >= '1' && name[1] <= '6' && name[2] == '\0') {
                int level = name[1] - '0';
                if (level <= max_level) {
                    xmlChar *content = xmlNodeGetContent(cur);
                    if (content) {
                        char buf[512];
                        snprintf(buf, sizeof(buf), "[H%d] %s", level, (const char *)content);
                        if (list_append(out, buf) != 0) *err = -1;
                        xmlFree(content);
                    }
                }
            }
        }
        walk_headings(cur->children, max_level, out, err);
    }
}

static void walk_links(xmlNode *node, HtmlResultList *out, int *err) {
    for (xmlNode *cur = node; cur && !*err; cur = cur->next) {
        if (cur->type == XML_ELEMENT_NODE && cur->name && strcasecmp((const char *)cur->name, "a") == 0) {
            xmlChar *href = xmlGetProp(cur, (const xmlChar *)"href");
            if (href) {
                if (list_append(out, (const char *)href) != 0) *err = -1;
                xmlFree(href);
            }
        }
        walk_links(cur->children, out, err);
    }
}

static void walk_no_alt(xmlNode *node, HtmlResultList *out, int *err) {
    for (xmlNode *cur = node; cur && !*err; cur = cur->next) {
        if (cur->type == XML_ELEMENT_NODE && cur->name && strcasecmp((const char *)cur->name, "img") == 0) {
            xmlChar *alt = xmlGetProp(cur, (const xmlChar *)"alt");
            if (!alt || alt[0] == '\0') {
                xmlChar *src = xmlGetProp(cur, (const xmlChar *)"src");
                const char *src_str = src ? (const char *)src : "<no-src>";
                if (list_append(out, src_str) != 0) *err = -1;
                if (src) xmlFree(src);
            }
            if (alt) xmlFree(alt);
        }
        walk_no_alt(cur->children, out, err);
    }
}

int html_extract_headings(const char *html, size_t len, int max_level, HtmlResultList *out) {
    if (!out || max_level < 1 || max_level > 6) return -1;
    html_result_init(out);
    htmlDocPtr doc = parse_html(html, len);
    if (!doc) return -1;

    int err = 0;
    walk_headings(xmlDocGetRootElement(doc), max_level, out, &err);
    xmlFreeDoc(doc);
    if (err != 0) html_result_free(out);
    return err;
}

int html_extract_links(const char *html, size_t len, HtmlResultList *out) {
    if (!out) return -1;
    html_result_init(out);
    htmlDocPtr doc = parse_html(html, len);
    if (!doc) return -1;

    int err = 0;
    walk_links(xmlDocGetRootElement(doc), out, &err);
    xmlFreeDoc(doc);
    if (err != 0) html_result_free(out);
    return err;
}

int html_extract_images_no_alt(const char *html, size_t len, HtmlResultList *out) {
    if (!out) return -1;
    html_result_init(out);
    htmlDocPtr doc = parse_html(html, len);
    if (!doc) return -1;

    int err = 0;
    walk_no_alt(xmlDocGetRootElement(doc), out, &err);
    xmlFreeDoc(doc);
    if (err != 0) html_result_free(out);
    return err;
}
