#include "core.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_headings_basic(void) {
    const char *html = "<html><body><h1>Title</h1><h2>Sub</h2><h3>Deep</h3></body></html>";
    HtmlResultList res;
    assert(html_extract_headings(html, strlen(html), 6, &res) == 0);
    assert(res.count == 3);
    assert(strcmp(res.items[0], "[H1] Title") == 0);
    assert(strcmp(res.items[1], "[H2] Sub") == 0);
    assert(strcmp(res.items[2], "[H3] Deep") == 0);
    html_result_free(&res);
}

static void test_headings_max_level(void) {
    const char *html = "<h1>One</h1><h2>Two</h2><h3>Three</h3>";
    HtmlResultList res;
    assert(html_extract_headings(html, strlen(html), 2, &res) == 0);
    assert(res.count == 2);
    assert(strcmp(res.items[0], "[H1] One") == 0);
    assert(strcmp(res.items[1], "[H2] Two") == 0);
    html_result_free(&res);
}

static void test_headings_invalid_level(void) {
    const char *html = "<h1>One</h1>";
    HtmlResultList res;
    assert(html_extract_headings(html, strlen(html), 0, &res) != 0);
    assert(html_extract_headings(html, strlen(html), 7, &res) != 0);
}

static void test_links_basic(void) {
    const char *html = "<a href=\"https://a.ru\">A</a><a>NoHref</a><a href=\"/local\">B</a>";
    HtmlResultList res;
    assert(html_extract_links(html, strlen(html), &res) == 0);
    assert(res.count == 2);
    assert(strcmp(res.items[0], "https://a.ru") == 0);
    assert(strcmp(res.items[1], "/local") == 0);
    html_result_free(&res);
}

static void test_links_empty_html(void) {
    const char *html = "<div>No links here</div>";
    HtmlResultList res;
    assert(html_extract_links(html, strlen(html), &res) == 0);
    assert(res.count == 0);
    html_result_free(&res);
}

static void test_no_alt_basic(void) {
    const char *html = "<img src=\"ok.png\" alt=\"Desc\"><img src=\"bad1.png\"><img src=\"bad2.png\" alt=\"\">";
    HtmlResultList res;
    assert(html_extract_images_no_alt(html, strlen(html), &res) == 0);
    assert(res.count == 2);
    assert(strcmp(res.items[0], "bad1.png") == 0);
    assert(strcmp(res.items[1], "bad2.png") == 0);
    html_result_free(&res);
}

static void test_no_alt_missing_src(void) {
    const char *html = "<img alt=\"\"><img src=\"good.jpg\" alt=\"ok\">";
    HtmlResultList res;
    assert(html_extract_images_no_alt(html, strlen(html), &res) == 0);
    assert(res.count == 1);
    assert(strcmp(res.items[0], "<no-src>") == 0);
    html_result_free(&res);
}

static void test_null_and_zero_len_input(void) {
    HtmlResultList res;
    assert(html_extract_headings(NULL, 10, 6, &res) != 0);
    assert(html_extract_links("", 0, &res) != 0);
    assert(html_extract_images_no_alt("<img>", 5, NULL) != 0);
}

static void test_nested_and_uppercase_tags(void) {
    const char *html = "<DIV><H2>Upper</H2><A HREF=\"/up\">Link</A><IMG SRC=\"u.png\"></DIV>";
    HtmlResultList h, l, img;
    assert(html_extract_headings(html, strlen(html), 6, &h) == 0);
    assert(h.count == 1 && strcmp(h.items[0], "[H2] Upper") == 0);
    html_result_free(&h);

    assert(html_extract_links(html, strlen(html), &l) == 0);
    assert(l.count == 1 && strcmp(l.items[0], "/up") == 0);
    html_result_free(&l);

    assert(html_extract_images_no_alt(html, strlen(html), &img) == 0);
    assert(img.count == 1 && strcmp(img.items[0], "u.png") == 0);
    html_result_free(&img);
}

static void test_many_items_realloc(void) {
    const char *html = "<h1>1</h1><h1>2</h1><h1>3</h1><h1>4</h1><h1>5</h1>"
                       "<h1>6</h1><h1>7</h1><h1>8</h1><h1>9</h1><h1>10</h1>";
    HtmlResultList res;
    assert(html_extract_headings(html, strlen(html), 6, &res) == 0);
    assert(res.count == 10);
    html_result_free(&res);
}

int main(void) {
    test_headings_basic();
    test_headings_max_level();
    test_headings_invalid_level();
    test_links_basic();
    test_links_empty_html();
    test_no_alt_basic();
    test_no_alt_missing_src();
    test_null_and_zero_len_input();
    test_nested_and_uppercase_tags();
    test_many_items_realloc();
    printf("All 10 core tests passed!\n");
    return 0;
}
