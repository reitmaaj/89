/* test_buf_lifecycle.c - init, clear, free, and reserve. */

#include "string89.h"
#include "string89_test.h"
#include <stddef.h>

static void test_lifecycle(void)
{
    string89_buf b;
    int r;

    string89_buf_init(&b);
    string89_test_check(b.data == NULL, "buf: init data");
    string89_test_check(b.len == 0, "buf: init len");
    string89_test_check(b.cap == 0, "buf: init cap");

    r = string89_buf_append(&b, NULL, string89_test_cview("abc"));
    string89_test_check_status(r, STRING89_OK, "buf: append");
    string89_test_check(b.len == 3, "buf: len after append");
    string89_test_check(b.cap >= 3, "buf: cap after append");

    string89_buf_clear(&b);
    string89_test_check(b.len == 0, "buf: clear len");
    string89_test_check(b.data != NULL, "buf: clear retains allocation");
    string89_test_check(b.cap >= 3, "buf: clear retains capacity");

    r = string89_buf_append(&b, NULL, string89_test_cview("xy"));
    string89_test_check_status(r, STRING89_OK, "buf: append after clear");
    string89_test_view_is(string89_buf_view(&b), (const unsigned char *)"xy", 2,
                          "buf: content after clear and append");

    string89_buf_free(&b, NULL);
    string89_test_check(b.data == NULL, "buf: free data");
    string89_test_check(b.len == 0, "buf: free len");
    string89_test_check(b.cap == 0, "buf: free cap");

    string89_buf_free(&b, NULL);
    string89_test_check(b.data == NULL, "buf: double free safe");
}

static void test_clear_empty(void)
{
    string89_buf b;

    string89_buf_init(&b);
    string89_buf_clear(&b);
    string89_test_check(b.len == 0, "buf: clear empty");
    string89_test_check(b.data == NULL, "buf: clear empty data");
    string89_buf_free(&b, NULL);
}

static void test_reserve_no_change(void)
{
    string89_buf b;
    size_t cap;
    int r;

    string89_buf_init(&b);
    r = string89_buf_set(&b, NULL, string89_test_cview("hello"));
    string89_test_check_status(r, STRING89_OK, "reserve: setup");
    cap = b.cap;

    r = string89_buf_reserve(&b, NULL, 0);
    string89_test_check_status(r, STRING89_OK, "reserve: 0");
    r = string89_buf_reserve(&b, NULL, 1);
    string89_test_check_status(r, STRING89_OK, "reserve: below len");
    r = string89_buf_reserve(&b, NULL, b.len);
    string89_test_check_status(r, STRING89_OK, "reserve: equal len");
    r = string89_buf_reserve(&b, NULL, cap);
    string89_test_check_status(r, STRING89_OK, "reserve: equal cap");
    r = string89_buf_reserve(&b, NULL, cap - 1);
    string89_test_check_status(r, STRING89_OK, "reserve: below cap");
    string89_test_check(b.cap == cap, "reserve: cap unchanged when sufficient");
    string89_test_view_is(string89_buf_view(&b), (const unsigned char *)"hello",
                          5, "reserve: content unchanged");

    r = string89_buf_reserve(&b, NULL, cap + 64);
    string89_test_check_status(r, STRING89_OK, "reserve: grow");
    string89_test_check(b.cap >= cap + 64, "reserve: cap >= request");
    string89_test_view_is(string89_buf_view(&b), (const unsigned char *)"hello",
                          5, "reserve: content preserved on grow");
    string89_buf_free(&b, NULL);
}

static void test_reserve_overflow(void)
{
    string89_test_fault f;
    string89_buf b;
    size_t cap;
    int r;

    string89_test_fault_init(&f, 0x61UL);
    string89_buf_init(&b);
    r = string89_buf_set(&b, &f.alloc, string89_test_cview("abc"));
    string89_test_check_status(r, STRING89_OK, "reserve: fault setup");
    cap = b.cap;
    f.fail_at = 0;
    r = string89_buf_reserve(&b, &f.alloc, STRING89_NPOS);
    string89_test_check_status(r, STRING89_ERANGE,
                               "reserve: SIZE_MAX rejected");
    string89_test_check(b.cap == cap, "reserve: overflow leaves cap");
    string89_test_check(b.len == 3, "reserve: overflow leaves len");
    string89_test_view_is(string89_buf_view(&b), (const unsigned char *)"abc",
                          3, "reserve: overflow leaves content");
    string89_buf_free(&b, &f.alloc);
    string89_test_check(string89_test_fault_leaked(&f) == 0,
                        "reserve: no leak");
}

static void test_reserve_failure(void)
{
    string89_test_fault f;
    string89_buf b;
    size_t cap;
    size_t len;
    int r;

    string89_test_fault_init(&f, 0x62UL);
    string89_buf_init(&b);
    r = string89_buf_set(&b, &f.alloc, string89_test_cview("abc"));
    string89_test_check_status(r, STRING89_OK, "reserve: failure setup");
    cap = b.cap;
    len = b.len;
    string89_test_fault_fail_next(&f, 1);
    r = string89_buf_reserve(&b, &f.alloc, cap + 1);
    string89_test_check_status(r, STRING89_ENOMEM, "reserve: ENOMEM");
    string89_test_check(b.cap == cap, "reserve: failure leaves cap");
    string89_test_check(b.len == len, "reserve: failure leaves len");
    string89_test_view_is(string89_buf_view(&b), (const unsigned char *)"abc",
                          3, "reserve: failure leaves content");
    string89_buf_free(&b, &f.alloc);
    string89_test_check(string89_test_fault_leaked(&f) == 0,
                        "reserve: failure no leak");
}

int main(void)
{
    test_lifecycle();
    test_clear_empty();
    test_reserve_no_change();
    test_reserve_overflow();
    test_reserve_failure();
    return string89_test_report();
}
