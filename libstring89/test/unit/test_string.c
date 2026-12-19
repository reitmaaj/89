/* test_string.c - owning string lifecycle, copy, and free. */

#include "string89.h"
#include <string.h>

#include "string89_test.h"

static void test_init(void)
{
    string89 s;

    string89_init(&s);
    string89_test_check(s.data == NULL, "string: init data");
    string89_test_check(s.len == 0, "string: init len");
}

static void test_from_view_basic(void)
{
    static const unsigned char bytes[] = {'a', 0x00, 0xC3, 0xA9, 'z'};
    string89 s;
    string89_view v;
    int r;

    string89_init(&s);
    r = string89_view_init(&v, bytes, sizeof(bytes));
    string89_test_check_status(r, STRING89_OK, "string: view accepted");
    r = string89_from_view(&s, NULL, v);
    string89_test_check_status(r, STRING89_OK, "string: from_view");
    string89_test_valid_str(&s, "string: valid");
    string89_test_check(s.len == sizeof(bytes), "string: length");
    string89_test_check(s.data != bytes, "string: owns distinct storage");
    string89_test_view_is(string89_view_of(&s), bytes, sizeof(bytes),
                          "string: bytes");
    string89_free(&s, NULL);
    string89_test_check(s.data == NULL, "string: free resets data");
    string89_test_check(s.len == 0, "string: free resets len");
}

static void test_from_view_empty(void)
{
    string89_test_fault f;
    string89 s;
    string89_view v;
    int r;

    string89_test_fault_init(&f, 0x52UL);
    string89_init(&s);
    r = string89_view_init(&v, NULL, 0);
    string89_test_check_status(r, STRING89_OK, "string: empty view");
    r = string89_from_view(&s, &f.alloc, v);
    string89_test_check_status(r, STRING89_OK, "string: empty from_view");
    string89_test_check(s.data == NULL, "string: empty data");
    string89_test_check(s.len == 0, "string: empty len");
    string89_test_check(f.calls == 0, "string: empty performs no allocation");
    string89_free(&s, &f.alloc);
}

static void test_from_view_large(void)
{
    unsigned char bytes[4096];
    string89 s;
    string89_view v;
    size_t i;
    int r;

    for (i = 0; i < sizeof(bytes); i += 1)
    {
        bytes[i] = (unsigned char)('a' + (i % 26));
    }
    string89_init(&s);
    r = string89_view_init(&v, bytes, sizeof(bytes));
    string89_test_check_status(r, STRING89_OK, "string: large view");
    r = string89_from_view(&s, NULL, v);
    string89_test_check_status(r, STRING89_OK, "string: large from_view");
    string89_test_valid_str(&s, "string: large valid");
    string89_test_view_is(string89_view_of(&s), bytes, sizeof(bytes),
                          "string: large bytes");
    string89_free(&s, NULL);
}

static void test_from_view_independent(void)
{
    string89 s;
    string89_view v;
    int r;

    string89_init(&s);
    {
        string89_buf b;

        string89_buf_init(&b);
        r = string89_buf_set(&b, NULL, string89_test_cview("abc"));
        string89_test_check_status(r, STRING89_OK, "string: setup buffer");
        v = string89_buf_view(&b);
        r = string89_from_view(&s, NULL, v);
        string89_test_check_status(r, STRING89_OK, "string: copy from buffer");
        r = string89_buf_append(&b, NULL, string89_test_cview("def"));
        string89_test_check_status(r, STRING89_OK, "string: mutate source");
        string89_test_view_is(string89_view_of(&s),
                              (const unsigned char *)"abc", 3,
                              "string: destination unchanged");
        string89_buf_free(&b, NULL);
    }
    string89_free(&s, NULL);
}

static void test_copy(void)
{
    string89 src;
    string89 dst;
    string89_view v;
    int r;

    string89_init(&src);
    string89_init(&dst);
    r = string89_view_init(&v, (const unsigned char *)"copy me", 7);
    string89_test_check_status(r, STRING89_OK, "string: copy view");
    r = string89_from_view(&src, NULL, v);
    string89_test_check_status(r, STRING89_OK, "string: copy source");

    r = string89_copy(&dst, NULL, &src);
    string89_test_check_status(r, STRING89_OK, "string: copy");
    string89_test_check(dst.data != src.data, "string: copy distinct storage");
    string89_test_check(string89_view_equal(string89_view_of(&dst),
                                            string89_view_of(&src)) != 0,
                        "string: copy equal");

    r = string89_copy(&src, NULL, &src);
    string89_test_check_status(r, STRING89_OK, "string: self copy no-op");
    string89_test_check(string89_view_equal(string89_view_of(&src), v) != 0,
                        "string: self copy preserved");

    string89_free(&src, NULL);
    string89_free(&dst, NULL);
}

static void test_copy_empty(void)
{
    string89 src;
    string89 dst;
    int r;

    string89_init(&src);
    string89_init(&dst);
    r = string89_copy(&dst, NULL, &src);
    string89_test_check_status(r, STRING89_OK, "string: copy empty");
    string89_test_check(dst.data == NULL, "string: copy empty data");
    string89_free(&src, NULL);
    string89_free(&dst, NULL);
}

static void test_custom_allocator(void)
{
    string89_test_fault f;
    string89 s;
    string89_view v;
    int r;

    string89_test_fault_init(&f, 0x51UL);
    string89_init(&s);
    r = string89_view_init(&v, (const unsigned char *)"hello", 5);
    string89_test_check_status(r, STRING89_OK, "string: allocator view");
    r = string89_from_view(&s, &f.alloc, v);
    string89_test_check_status(r, STRING89_OK, "string: allocator from_view");
    string89_test_check(f.live == 1, "string: one live block");
    string89_free(&s, &f.alloc);
    string89_test_check(f.live == 0, "string: block freed");
    string89_test_check(string89_test_fault_leaked(&f) == 0, "string: no leak");
}

static void test_free_idempotent(void)
{
    string89 s;
    int r;

    string89_init(&s);
    r = string89_from_view(&s, NULL, string89_test_cview("x"));
    string89_test_check_status(r, STRING89_OK, "string: idempotent setup");
    string89_free(&s, NULL);
    string89_free(&s, NULL);
    string89_test_check(s.data == NULL, "string: double free safe");
    string89_test_check(s.len == 0, "string: double free len");
}

int main(void)
{
    test_init();
    test_from_view_basic();
    test_from_view_empty();
    test_from_view_large();
    test_from_view_independent();
    test_copy();
    test_copy_empty();
    test_custom_allocator();
    test_free_idempotent();
    return string89_test_report();
}
