/* test_external.c - external source/destination separation regression.
 *
 * The mutators must accept source views whose backing storage was allocated
 * independently of the destination buffer, and must never classify them
 * through nonportable pointer ordering. Each mutator is exercised once with
 * spare capacity and once forcing reallocation; the source is verified
 * unchanged and both allocation domains leak-free afterwards.
 */

#include "string89.h"
#include <string.h>

#include "string89_test.h"

static const unsigned char payload[] = {'x', 0x00, 0xC3, 0xA9, 'y'};
static const unsigned char big[] = "0123456789abcdef0123456789abcdef";
static const unsigned char prefix[] = "abc";
static const unsigned char mid[] = "12";
static const unsigned char suffix[] = "def";

static string89_view vbytes(const unsigned char *b, size_t n)
{
    string89_view v;
    int r;

    r = string89_view_init(&v, b, n);
    string89_test_check_status(r, STRING89_OK, "external: view accepted");
    return v;
}

static void make_source(string89_test_fault *b, string89 *src,
                        const unsigned char *bytes, size_t n)
{
    int r;

    r = string89_from_view(src, &b->alloc, vbytes(bytes, n));
    string89_test_check_status(r, STRING89_OK, "external: source setup");
}

static void check_domains(const string89_test_fault *a,
                          const string89_test_fault *b, const char *what)
{
    string89_test_check(a->bad_free == 0, what);
    string89_test_check(b->bad_free == 0, what);
    string89_test_check(string89_test_fault_leaked(a) == 0, what);
    string89_test_check(string89_test_fault_leaked(b) == 0, what);
}

static void fill_to_cap(string89_buf *b, const string89_alloc *alloc)
{
    unsigned char fill[64];
    size_t need;
    size_t i;
    int r;

    need = b->cap - b->len;
    if (need > sizeof(fill))
    {
        need = sizeof(fill);
    }
    for (i = 0; i < need; i += 1)
    {
        fill[i] = (unsigned char)('0' + (i % 10));
    }
    r = string89_buf_append(b, alloc, vbytes(fill, need));
    string89_test_check_status(r, STRING89_OK, "external: fill");
}

static void set_external_case(int force, const char *what)
{
    string89_test_fault a;
    string89_test_fault b;
    string89 src;
    string89_buf dst;
    unsigned char snap[64];
    size_t n;
    int r;

    string89_test_fault_init(&a, 0xE1UL);
    string89_test_fault_init(&b, 0xE2UL);
    string89_init(&src);
    string89_buf_init(&dst);
    if (force != 0)
    {
        make_source(&b, &src, big, sizeof(big) - 1);
    }
    else
    {
        make_source(&b, &src, payload, sizeof(payload));
    }
    n = src.len;
    memcpy(snap, src.data, n);
    r = string89_buf_set(&dst, &a.alloc, vbytes(prefix, sizeof(prefix) - 1));
    string89_test_check_status(r, STRING89_OK, what);
    if (force != 0)
    {
        fill_to_cap(&dst, &a.alloc);
    }
    r = string89_buf_set(&dst, &a.alloc, string89_view_of(&src));
    string89_test_check_status(r, STRING89_OK, what);
    string89_test_valid_buf(&dst, what);
    string89_test_view_is(string89_buf_view(&dst), snap, n, what);
    string89_test_check(src.len == n, what);
    string89_test_check(memcmp(src.data, snap, n) == 0, what);
    string89_buf_free(&dst, &a.alloc);
    string89_free(&src, &b.alloc);
    check_domains(&a, &b, what);
}

static void append_external_case(int force, const char *what)
{
    string89_test_fault a;
    string89_test_fault b;
    string89 src;
    string89_buf dst;
    unsigned char snap[64];
    unsigned char want[128];
    size_t n;
    size_t m;
    int r;

    string89_test_fault_init(&a, 0xE3UL);
    string89_test_fault_init(&b, 0xE4UL);
    string89_init(&src);
    string89_buf_init(&dst);
    make_source(&b, &src, payload, sizeof(payload));
    n = src.len;
    memcpy(snap, src.data, n);
    r = string89_buf_set(&dst, &a.alloc, vbytes(prefix, sizeof(prefix) - 1));
    string89_test_check_status(r, STRING89_OK, what);
    if (force != 0)
    {
        fill_to_cap(&dst, &a.alloc);
    }
    m = dst.len;
    memcpy(want, dst.data, m);
    memcpy(want + m, snap, n);
    r = string89_buf_append(&dst, &a.alloc, string89_view_of(&src));
    string89_test_check_status(r, STRING89_OK, what);
    string89_test_valid_buf(&dst, what);
    string89_test_view_is(string89_buf_view(&dst), want, m + n, what);
    string89_test_check(src.len == n, what);
    string89_test_check(memcmp(src.data, snap, n) == 0, what);
    string89_buf_free(&dst, &a.alloc);
    string89_free(&src, &b.alloc);
    check_domains(&a, &b, what);
}

static void insert_external_case(size_t at, int force, const char *what)
{
    string89_test_fault a;
    string89_test_fault b;
    string89 src;
    string89_buf dst;
    unsigned char snap[128];
    unsigned char want[128];
    size_t n;
    size_t m;
    int r;

    string89_test_fault_init(&a, 0xE5UL);
    string89_test_fault_init(&b, 0xE6UL);
    string89_init(&src);
    string89_buf_init(&dst);
    make_source(&b, &src, payload, sizeof(payload));
    n = src.len;
    memcpy(snap, src.data, n);
    r = string89_buf_set(&dst, &a.alloc, vbytes(prefix, sizeof(prefix) - 1));
    string89_test_check_status(r, STRING89_OK, what);
    r = string89_buf_append(&dst, &a.alloc, vbytes(suffix, sizeof(suffix) - 1));
    string89_test_check_status(r, STRING89_OK, what);
    if (force != 0)
    {
        fill_to_cap(&dst, &a.alloc);
    }
    m = dst.len;
    memcpy(want, dst.data, at);
    memcpy(want + at, snap, n);
    memcpy(want + at + n, dst.data + at, m - at);
    r = string89_buf_insert(&dst, &a.alloc, at, string89_view_of(&src));
    string89_test_check_status(r, STRING89_OK, what);
    string89_test_valid_buf(&dst, what);
    string89_test_view_is(string89_buf_view(&dst), want, m + n, what);
    string89_test_check(src.len == n, what);
    string89_test_check(memcmp(src.data, snap, n) == 0, what);
    string89_buf_free(&dst, &a.alloc);
    string89_free(&src, &b.alloc);
    check_domains(&a, &b, what);
}

static void replace_external_case(size_t off, size_t rmlen, int force,
                                  const char *what)
{
    string89_test_fault a;
    string89_test_fault b;
    string89 src;
    string89_buf dst;
    unsigned char snap[128];
    unsigned char want[128];
    size_t n;
    size_t m;
    int r;

    string89_test_fault_init(&a, 0xE7UL);
    string89_test_fault_init(&b, 0xE8UL);
    string89_init(&src);
    string89_buf_init(&dst);
    make_source(&b, &src, payload, sizeof(payload));
    n = src.len;
    memcpy(snap, src.data, n);
    r = string89_buf_set(&dst, &a.alloc, vbytes(prefix, sizeof(prefix) - 1));
    string89_test_check_status(r, STRING89_OK, what);
    r = string89_buf_append(&dst, &a.alloc, vbytes(mid, sizeof(mid) - 1));
    string89_test_check_status(r, STRING89_OK, what);
    r = string89_buf_append(&dst, &a.alloc, vbytes(suffix, sizeof(suffix) - 1));
    string89_test_check_status(r, STRING89_OK, what);
    if (force != 0)
    {
        fill_to_cap(&dst, &a.alloc);
    }
    m = dst.len;
    memcpy(want, dst.data, off);
    memcpy(want + off, snap, n);
    memcpy(want + off + n, dst.data + off + rmlen, m - off - rmlen);
    r = string89_buf_replace(&dst, &a.alloc, off, rmlen,
                             string89_view_of(&src));
    string89_test_check_status(r, STRING89_OK, what);
    string89_test_valid_buf(&dst, what);
    string89_test_view_is(string89_buf_view(&dst), want, m - rmlen + n, what);
    string89_test_check(src.len == n, what);
    string89_test_check(memcmp(src.data, snap, n) == 0, what);
    string89_buf_free(&dst, &a.alloc);
    string89_free(&src, &b.alloc);
    check_domains(&a, &b, what);
}

int main(void)
{
    set_external_case(0, "external set: spare");
    set_external_case(1, "external set: realloc");
    append_external_case(0, "external append: spare");
    append_external_case(1, "external append: realloc");
    insert_external_case(0, 0, "external insert: at 0 spare");
    insert_external_case(0, 1, "external insert: at 0 realloc");
    insert_external_case(3, 0, "external insert: at 3 spare");
    insert_external_case(3, 1, "external insert: at 3 realloc");
    replace_external_case(3, 2, 0, "external replace: spare");
    replace_external_case(3, 2, 1, "external replace: realloc");
    return string89_test_report();
}
