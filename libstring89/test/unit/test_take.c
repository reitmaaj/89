/* test_take.c - zero-copy ownership transfer. */

#include "string89.h"
#include "string89_test.h"
#include <stddef.h>

static void test_take_empty(void)
{
    string89_test_fault f;
    string89 s;
    string89_buf b;
    int r;

    string89_test_fault_init(&f, 0x71UL);
    string89_init(&s);
    string89_buf_init(&b);
    r = string89_take(&s, &b);
    string89_test_check_status(r, STRING89_OK, "take: empty");
    string89_test_check(s.data == NULL, "take: empty data");
    string89_test_check(s.len == 0, "take: empty len");
    string89_test_check(b.data == NULL, "take: empty source data");
    string89_test_check(b.len == 0, "take: empty source len");
    string89_test_check(b.cap == 0, "take: empty source cap");
    string89_test_check(f.calls == 0, "take: no allocation");
    string89_free(&s, &f.alloc);
}

static void test_take_nonempty(void)
{
    string89_test_fault f;
    string89 s;
    string89_buf b;
    unsigned char *old;
    size_t oldlen;
    long calls;
    int r;

    string89_test_fault_init(&f, 0x72UL);
    string89_init(&s);
    string89_buf_init(&b);
    r = string89_buf_append(&b, &f.alloc, string89_test_cview("hello"));
    string89_test_check_status(r, STRING89_OK, "take: setup");
    old = b.data;
    oldlen = b.len;
    calls = f.calls;
    string89_test_fault_fail_next(&f, 1);
    r = string89_take(&s, &b);
    string89_test_check_status(r, STRING89_OK, "take: transfer");
    string89_test_check(s.data == old, "take: exact pointer transfer");
    string89_test_check(s.len == oldlen, "take: length transfer");
    string89_test_check(b.data == NULL, "take: source data reset");
    string89_test_check(b.len == 0, "take: source len reset");
    string89_test_check(b.cap == 0, "take: source cap reset");
    string89_test_check(f.calls == calls, "take: zero allocation calls");
    string89_test_valid_str(&s, "take: valid");
    string89_free(&s, &f.alloc);
    string89_test_check(string89_test_fault_leaked(&f) == 0, "take: no leak");
}

static void test_take_nul_and_large(void)
{
    static const unsigned char bytes[] = {'a', 0x00, 0xC3, 0xA9, 'z'};
    string89_test_fault f;
    string89 s;
    string89_buf b;
    int r;

    string89_test_fault_init(&f, 0x73UL);
    string89_init(&s);
    string89_buf_init(&b);
    r = string89_buf_set(&b, &f.alloc, string89_test_cview("x"));
    string89_test_check_status(r, STRING89_OK, "take: nul setup");
    r = string89_buf_erase(&b, 0, 1);
    string89_test_check_status(r, STRING89_OK, "take: nul clear");
    r = string89_buf_append(&b, &f.alloc, string89_test_cview(""));
    string89_test_check_status(r, STRING89_OK, "take: nul append");
    {
        string89_view v;
        int vr;

        vr = string89_view_init(&v, bytes, sizeof(bytes));
        string89_test_check_status(vr, STRING89_OK, "take: nul view");
        r = string89_buf_set(&b, &f.alloc, v);
        string89_test_check_status(r, STRING89_OK, "take: nul set");
    }
    r = string89_take(&s, &b);
    string89_test_check_status(r, STRING89_OK, "take: nul take");
    string89_test_view_is(string89_view_of(&s), bytes, sizeof(bytes),
                          "take: nul bytes");
    string89_free(&s, &f.alloc);
    string89_test_check(string89_test_fault_leaked(&f) == 0,
                        "take: nul no leak");
}

static void test_take_nonempty_destination(void)
{
    string89_test_fault f;
    string89 s;
    string89_buf b;
    string89_view v;
    unsigned char *old;
    unsigned char *bold;
    size_t bcap;
    long calls;
    int r;

    string89_test_fault_init(&f, 0x74UL);
    string89_init(&s);
    string89_buf_init(&b);
    r = string89_from_view(&s, &f.alloc, string89_test_cview("dest"));
    string89_test_check_status(r, STRING89_OK, "take: dest setup");
    old = s.data;
    r = string89_buf_append(&b, &f.alloc, string89_test_cview("src"));
    string89_test_check_status(r, STRING89_OK, "take: source setup");
    bold = b.data;
    bcap = b.cap;
    calls = f.calls;
    string89_test_fault_fail_next(&f, 1);
    r = string89_take(&s, &b);
    string89_test_check_status(r, STRING89_EINVAL,
                               "take: non-empty destination");
    string89_test_check(s.data == old, "take: destination unchanged");
    v = string89_view_of(&s);
    string89_test_view_is(v, (const unsigned char *)"dest", 4,
                          "take: destination content");
    string89_test_check(b.data == bold, "take: source data unchanged");
    string89_test_check(b.len == 3, "take: source len unchanged");
    string89_test_check(b.cap == bcap, "take: source cap unchanged");
    string89_test_check(f.calls == calls, "take: zero allocation calls");
    string89_free(&s, &f.alloc);
    string89_buf_free(&b, &f.alloc);
    string89_test_check(string89_test_fault_leaked(&f) == 0, "take: no leak");
}

int main(void)
{
    test_take_empty();
    test_take_nonempty();
    test_take_nul_and_large();
    test_take_nonempty_destination();
    return string89_test_report();
}
