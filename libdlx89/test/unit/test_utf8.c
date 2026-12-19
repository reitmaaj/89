/* test_utf8.c - Tier 1: strict UTF-8 validation and scalar-position tracking.
 */

#include "dlx89.h"
#include <string.h>

#include <unicode89.h>

#include "dlx89_priv.h"
#include "dlx89_test.h"

static void expect_scan_ok(const unsigned char *bytes, size_t n)
{
    size_t bad;

    bad = 999;
    T_STATUS(dlx89_priv_utf8_scan(bytes, n, &bad), DLX89_OK);
    T_EQ_SIZE(bad, 999);
}

static void expect_scan_bad(const unsigned char *bytes, size_t n, size_t at)
{
    size_t bad;

    bad = 999;
    T_STATUS(dlx89_priv_utf8_scan(bytes, n, &bad), DLX89_EUTF8);
    T_EQ_SIZE(bad, at);
}

static void test_boundaries(void)
{
    static const unsigned int cps[] = {0x0000, 0x0001,  0x007F,  0x0080,
                                       0x07FF, 0x0800,  0xD7FF,  0xE000,
                                       0xFFFF, 0x10000, 0x10FFFF};
    static const int widths[] = {1, 1, 1, 2, 2, 3, 3, 3, 3, 4, 4};
    unsigned char bytes[64];
    size_t n;
    size_t i;
    dlx89_cursor c;
    int r;
    unsigned int cp;

    n = 0;
    for (i = 0; i < sizeof(cps) / sizeof(cps[0]); i = i + 1)
    {
        r = unicode89_utf8_encode(cps[i], bytes + n);
        T_EQ_SIZE((size_t)r, (size_t)widths[i]);
        n = n + (size_t)r;
    }
    expect_scan_ok(bytes, n);

    dlx89_priv_cursor_init(&c, bytes, n);
    for (i = 0; i < sizeof(cps) / sizeof(cps[0]); i = i + 1)
    {
        cp = 0;
        T_ASSERT(dlx89_priv_cursor_next(&c, &cp) == 1);
        T_ASSERT(cp == cps[i]);
    }
    T_ASSERT(dlx89_priv_cursor_next(&c, &cp) == 0);
}

static void test_columns(void)
{
    unsigned char bytes[16];
    dlx89_cursor c;
    dlx89_pos p;
    unsigned int cp;

    bytes[0] = 0xCF;
    bytes[1] = 0x80; /* U+03C0 */
    bytes[2] = 'A';
    dlx89_priv_cursor_init(&c, bytes, 3);
    p = dlx89_priv_cursor_pos(&c);
    T_EQ_SIZE(p.byte, 0);
    T_EQ_SIZE(p.line, 0);
    T_EQ_SIZE(p.column, 0);

    cp = 0;
    T_ASSERT(dlx89_priv_cursor_next(&c, &cp) == 1);
    p = dlx89_priv_cursor_pos(&c);
    T_EQ_SIZE(p.byte, 2);
    T_EQ_SIZE(p.column, 1);

    T_ASSERT(dlx89_priv_cursor_next(&c, &cp) == 1);
    p = dlx89_priv_cursor_pos(&c);
    T_EQ_SIZE(p.byte, 3);
    T_EQ_SIZE(p.column, 2);
}

static void test_lines(void)
{
    static const unsigned char lf[] = {'a', '\n', 'b'};
    static const unsigned char crlf[] = {'a', '\r', '\n', 'b'};
    static const unsigned char cr[] = {'a', '\r', 'b'};
    dlx89_cursor c;
    dlx89_pos p;
    unsigned int cp;

    dlx89_priv_cursor_init(&c, crlf, sizeof(crlf));
    while (dlx89_priv_cursor_next(&c, &cp) == 1)
    {
        /* advance to end */
    }
    p = dlx89_priv_cursor_pos(&c);
    T_EQ_SIZE(p.line, 1);
    T_EQ_SIZE(p.column, 1);

    dlx89_priv_cursor_init(&c, lf, sizeof(lf));
    while (dlx89_priv_cursor_next(&c, &cp) == 1)
    {
    }
    p = dlx89_priv_cursor_pos(&c);
    T_EQ_SIZE(p.line, 1);
    T_EQ_SIZE(p.column, 1);

    dlx89_priv_cursor_init(&c, cr, sizeof(cr));
    while (dlx89_priv_cursor_next(&c, &cp) == 1)
    {
    }
    p = dlx89_priv_cursor_pos(&c);
    T_EQ_SIZE(p.line, 1);
    T_EQ_SIZE(p.column, 1);
}

static void test_malformed(void)
{
    static const unsigned char isolated[] = {0x80};
    static const unsigned char overlong2[] = {0xC0, 0x80};
    static const unsigned char overlong3[] = {0xE0, 0x80, 0x80};
    static const unsigned char overlong4[] = {0xF0, 0x80, 0x80, 0x80};
    static const unsigned char surrogate[] = {0xED, 0xA0, 0x80};
    static const unsigned char too_big[] = {0xF4, 0x90, 0x80, 0x80};
    static const unsigned char five[] = {0xF8, 0x88, 0x80, 0x80, 0x80};
    static const unsigned char trunc[] = {'a', 0xE2, 0x82};

    expect_scan_bad(isolated, sizeof(isolated), 0);
    expect_scan_bad(overlong2, sizeof(overlong2), 0);
    expect_scan_bad(overlong3, sizeof(overlong3), 0);
    expect_scan_bad(overlong4, sizeof(overlong4), 0);
    expect_scan_bad(surrogate, sizeof(surrogate), 0);
    expect_scan_bad(too_big, sizeof(too_big), 0);
    expect_scan_bad(five, sizeof(five), 0);
    expect_scan_bad(trunc, sizeof(trunc), 1);
}

static void test_scan_contract(void)
{
    size_t bad;

    bad = 7;
    T_STATUS(dlx89_priv_utf8_scan(NULL, 0, &bad), DLX89_OK);
    T_STATUS(dlx89_priv_utf8_scan(NULL, 1, &bad), DLX89_EINVAL);
    bad = 7;
    T_STATUS(dlx89_priv_utf8_scan((const unsigned char *)"ok", 2, &bad),
             DLX89_OK);
    T_EQ_SIZE(bad, 7);
}

static void test_peek(void)
{
    static const unsigned char bytes[] = {'A', 'B'};
    dlx89_cursor c;
    unsigned int cp;

    dlx89_priv_cursor_init(&c, bytes, 2);
    cp = 0;
    T_ASSERT(dlx89_priv_cursor_peek(&c, &cp) == 1);
    T_ASSERT(cp == 'A');
    T_EQ_SIZE(c.byte, 0);
    cp = 0;
    T_ASSERT(dlx89_priv_cursor_next(&c, &cp) == 1);
    T_ASSERT(cp == 'A');
    cp = 0;
    T_ASSERT(dlx89_priv_cursor_peek(&c, &cp) == 1);
    T_ASSERT(cp == 'B');
}

static void test_peek_after(void)
{
    static const unsigned char valid[] = {0xCF, 0x80, 'B'};
    static const unsigned char bad_first[] = {0x80, 'B'};
    static const unsigned char bad_next[] = {'A', 0x80};
    dlx89_cursor c;

    dlx89_priv_cursor_init(&c, valid, sizeof(valid));
    T_ASSERT(dlx89_priv_cursor_peek_after(&c) == 'B');
    T_EQ_SIZE(c.byte, 0);
    T_EQ_SIZE(c.column, 0);
    dlx89_priv_cursor_init(&c, valid, 2);
    T_ASSERT(dlx89_priv_cursor_peek_after(&c) == 0);
    dlx89_priv_cursor_init(&c, valid, 0);
    T_ASSERT(dlx89_priv_cursor_peek_after(&c) == 0);
    dlx89_priv_cursor_init(&c, bad_first, sizeof(bad_first));
    T_ASSERT(dlx89_priv_cursor_peek_after(&c) == 0);
    dlx89_priv_cursor_init(&c, bad_next, sizeof(bad_next));
    T_ASSERT(dlx89_priv_cursor_peek_after(&c) == 0);
    T_EQ_SIZE(c.byte, 0);
}

int main(void)
{
    test_boundaries();
    test_columns();
    test_lines();
    test_malformed();
    test_scan_contract();
    test_peek();
    test_peek_after();
    return dlx89_test_summary();
}
