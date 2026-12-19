/* test_cp.c - Unicode scalar insertion. */

#include "string89.h"
#include "unicode89.h"
#include <string.h>

#include "string89_test.h"

static const unicode89_cp valid_cps[] = {0x0000, 0x0001,  0x007F,  0x0080,
                                         0x07FF, 0x0800,  0xD7FF,  0xE000,
                                         0xFFFF, 0x10000, 0x10FFFF};

static void test_append_cp(void)
{
    unsigned char enc[4];
    string89_buf b;
    size_t i;
    int w;
    int r;

    for (i = 0; i < sizeof(valid_cps) / sizeof(valid_cps[0]); i += 1)
    {
        string89_buf_init(&b);
        w = unicode89_utf8_encode(valid_cps[i], enc);
        string89_test_check(w > 0, "cp: encode valid");
        r = string89_buf_append_cp(&b, NULL, valid_cps[i]);
        string89_test_check_status(r, STRING89_OK, "cp: append_cp");
        string89_test_valid_buf(&b, "cp: valid");
        string89_test_view_is(string89_buf_view(&b), enc, (size_t)w,
                              "cp: bytes");
        string89_buf_free(&b, NULL);
    }
}

static void test_insert_cp(void)
{
    unsigned char want[8];
    unsigned char enc[4];
    string89_buf b;
    size_t i;
    int w;
    int r;

    for (i = 0; i < sizeof(valid_cps) / sizeof(valid_cps[0]); i += 1)
    {
        string89_buf_init(&b);
        r = string89_buf_set(&b, NULL, string89_test_cview("AB"));
        string89_test_check_status(r, STRING89_OK, "cp: insert setup");
        w = unicode89_utf8_encode(valid_cps[i], enc);
        want[0] = 'A';
        memcpy(want + 1, enc, (size_t)w);
        want[1 + w] = 'B';
        r = string89_buf_insert_cp(&b, NULL, 1, valid_cps[i]);
        string89_test_check_status(r, STRING89_OK, "cp: insert_cp");
        string89_test_valid_buf(&b, "cp: insert valid");
        string89_test_view_is(string89_buf_view(&b), want, (size_t)w + 2,
                              "cp: insert bytes");
        string89_buf_free(&b, NULL);
    }
}

static void test_reject_cp(void)
{
    static const unicode89_cp bad[] = {0xD800, 0xDFFF, 0x110000, 0xFFFFFFFF};
    string89_buf b;
    size_t i;
    int r;

    for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i += 1)
    {
        string89_buf_init(&b);
        r = string89_buf_set(&b, NULL, string89_test_cview("AB"));
        string89_test_check_status(r, STRING89_OK, "cp: reject setup");
        r = string89_buf_append_cp(&b, NULL, bad[i]);
        string89_test_check_status(r, STRING89_EINVAL, "cp: reject append");
        r = string89_buf_insert_cp(&b, NULL, 1, bad[i]);
        string89_test_check_status(r, STRING89_EINVAL, "cp: reject insert");
        string89_test_view_is(string89_buf_view(&b),
                              (const unsigned char *)"AB", 2,
                              "cp: reject leaves content");
        string89_buf_free(&b, NULL);
    }
}

static void test_insert_cp_bad_offset(void)
{
    string89_buf b;
    int r;

    string89_buf_init(&b);
    r = string89_buf_set(&b, NULL, string89_test_cview("AB"));
    string89_test_check_status(r, STRING89_OK, "cp: offset setup");
    r = string89_buf_insert_cp(&b, NULL, 3, 0x41);
    string89_test_check_status(r, STRING89_ERANGE, "cp: offset past end");
    r = string89_buf_insert_cp(&b, NULL, STRING89_NPOS, 0x41);
    string89_test_check_status(r, STRING89_ERANGE, "cp: SIZE_MAX offset");
    string89_test_view_is(string89_buf_view(&b), (const unsigned char *)"AB", 2,
                          "cp: offset rejection leaves content");
    string89_buf_free(&b, NULL);
}

int main(void)
{
    test_append_cp();
    test_insert_cp();
    test_reject_cp();
    test_insert_cp_bad_offset();
    return string89_test_report();
}
