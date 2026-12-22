/* test_overflow.c - checked size arithmetic and overflow paths. */

#include "string89.h"
#include "string89_priv.h"
#include "string89_test.h"
#include <stddef.h>

static void test_add(void)
{
    size_t out;
    int r;

    out = 123;
    r = string89_priv_add(0, 0, &out);
    string89_test_check_status(r, STRING89_OK, "add: 0+0");
    string89_test_check(out == 0, "add: 0+0 value");

    r = string89_priv_add(1, 2, &out);
    string89_test_check_status(r, STRING89_OK, "add: small");
    string89_test_check(out == 3, "add: small value");

    r = string89_priv_add(STRING89_NPOS - 1, 1, &out);
    string89_test_check_status(r, STRING89_OK, "add: max-1 + 1");
    string89_test_check(out == STRING89_NPOS, "add: max-1 + 1 value");

    out = 456;
    r = string89_priv_add(STRING89_NPOS, 1, &out);
    string89_test_check_status(r, STRING89_ERANGE, "add: overflow");
    string89_test_check(out == 456, "add: overflow leaves out");

    r = string89_priv_add(1, STRING89_NPOS, &out);
    string89_test_check_status(r, STRING89_ERANGE, "add: overflow reversed");
}

static void test_grow_cap(void)
{
    size_t n;

    n = string89_priv_grow_cap(0, 0);
    string89_test_check(n == 16, "grow: 0 -> 16");
    n = string89_priv_grow_cap(0, 1);
    string89_test_check(n == 16, "grow: 0 -> >= 1");
    n = string89_priv_grow_cap(0, 16);
    string89_test_check(n == 16, "grow: 0 -> 16 exact");
    n = string89_priv_grow_cap(0, 17);
    string89_test_check(n == 32, "grow: 0 -> 32");
    n = string89_priv_grow_cap(16, 17);
    string89_test_check(n == 32, "grow: 16 -> 32");
    n = string89_priv_grow_cap(16, 16);
    string89_test_check(n == 16, "grow: sufficient");
    n = string89_priv_grow_cap(STRING89_NPOS / 2 + 1, STRING89_NPOS);
    string89_test_check(n == 0, "grow: doubling overflow");
    n = string89_priv_grow_cap(STRING89_NPOS, 0);
    string89_test_check(n == STRING89_NPOS, "grow: no growth needed");
}

static void test_append_overflow(void)
{
    string89_test_fault f;
    string89_buf b;
    string89_view huge;
    long calls;
    int r;

    string89_test_fault_init(&f, 0xC1UL);
    string89_buf_init(&b);
    r = string89_buf_set(&b, &f.alloc, string89_test_cview("a"));
    string89_test_check_status(r, STRING89_OK, "overflow append: setup");
    string89_test_check(b.len == 1, "overflow append: nonempty destination");
    if (r != STRING89_OK || b.len != 1)
    {
        string89_buf_free(&b, &f.alloc);
        return;
    }
    /* Deliberately synthetic length: arithmetic must reject before any read.
     * The source does not alias the destination. */
    huge.data = (const unsigned char *)"x";
    huge.len = STRING89_NPOS;
    calls = f.calls;
    r = string89_buf_append(&b, &f.alloc, huge);
    string89_test_check_status(r, STRING89_ERANGE, "overflow append: ERANGE");
    string89_test_check(f.calls == calls, "overflow append: no allocation");
    string89_test_view_is(string89_buf_view(&b), (const unsigned char *)"a", 1,
                          "overflow append: unchanged");
    string89_buf_free(&b, &f.alloc);
}

static void test_erase_overflow(void)
{
    string89_test_fault f;
    string89_buf b;
    long calls;
    int r;

    string89_test_fault_init(&f, 0xC2UL);
    string89_buf_init(&b);
    r = string89_buf_set(&b, &f.alloc, string89_test_cview("abc"));
    string89_test_check_status(r, STRING89_OK, "overflow erase: setup");
    calls = f.calls;
    r = string89_buf_erase(&b, 1, STRING89_NPOS);
    string89_test_check_status(r, STRING89_ERANGE, "overflow erase: ERANGE");
    string89_test_check(f.calls == calls, "overflow erase: no allocation");
    r = string89_buf_erase(&b, STRING89_NPOS, 0);
    string89_test_check_status(r, STRING89_ERANGE,
                               "overflow erase: huge offset");
    string89_test_view_is(string89_buf_view(&b), (const unsigned char *)"abc",
                          3, "overflow erase: unchanged");
    string89_buf_free(&b, &f.alloc);
}

static void test_replace_overflow(void)
{
    string89_test_fault f;
    string89_buf b;
    long calls;
    int r;

    string89_test_fault_init(&f, 0xC3UL);
    string89_buf_init(&b);
    r = string89_buf_set(&b, &f.alloc, string89_test_cview("abc"));
    string89_test_check_status(r, STRING89_OK, "overflow replace: setup");
    calls = f.calls;
    r = string89_buf_replace(&b, &f.alloc, 1, STRING89_NPOS,
                             string89_test_cview("x"));
    string89_test_check_status(r, STRING89_ERANGE, "overflow replace: ERANGE");
    string89_test_check(f.calls == calls, "overflow replace: no allocation");
    string89_test_view_is(string89_buf_view(&b), (const unsigned char *)"abc",
                          3, "overflow replace: unchanged");
    string89_buf_free(&b, &f.alloc);
}

static void test_insert_overflow(void)
{
    string89_test_fault f;
    string89_buf b;
    long calls;
    int r;

    string89_test_fault_init(&f, 0xC4UL);
    string89_buf_init(&b);
    r = string89_buf_set(&b, &f.alloc, string89_test_cview("abc"));
    string89_test_check_status(r, STRING89_OK, "overflow insert: setup");
    calls = f.calls;
    r = string89_buf_insert(&b, &f.alloc, STRING89_NPOS,
                            string89_test_cview("x"));
    string89_test_check_status(r, STRING89_ERANGE, "overflow insert: ERANGE");
    string89_test_check(f.calls == calls, "overflow insert: no allocation");
    string89_test_view_is(string89_buf_view(&b), (const unsigned char *)"abc",
                          3, "overflow insert: unchanged");
    string89_buf_free(&b, &f.alloc);
}

static void test_find_overflow(void)
{
    string89_view v;
    size_t at;
    int r;

    r = string89_view_init(&v, (const unsigned char *)"abc", 3);
    string89_test_check_status(r, STRING89_OK, "overflow find: view");
    r = string89_view_find(v, v, STRING89_NPOS, &at);
    string89_test_check_status(r, STRING89_ERANGE, "overflow find: ERANGE");
}

int main(void)
{
    test_add();
    test_grow_cap();
    test_append_overflow();
    test_erase_overflow();
    test_replace_overflow();
    test_insert_overflow();
    test_find_overflow();
    return string89_test_report();
}
