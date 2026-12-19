/* test_fault_alloc.c - exhaustive injected-allocation failure sweeps. */

#include "string89.h"
#include <stdlib.h>
#include <string.h>

#include "string89_test.h"

static string89_view vbytes(const unsigned char *b, size_t n)
{
    string89_view v;
    int r;

    r = string89_view_init(&v, b, n);
    string89_test_check_status(r, STRING89_OK, "fault: view accepted");
    if (r != STRING89_OK)
    {
        abort();
    }
    return v;
}

static void check_buf(const string89_buf *b, const unsigned char *want,
                      size_t wantlen, size_t wantcap, const char *what)
{
    string89_test_check(b->len == wantlen, what);
    string89_test_check(b->cap == wantcap, what);
    string89_test_view_is(string89_buf_view(b), want, wantlen, what);
}

static void test_from_view_failures(void)
{
    string89_test_fault f;
    string89 s;
    string89_view v;
    int r;
    int done;
    long k;

    done = 0;
    for (k = 1; done == 0 && k < 8; k += 1)
    {
        string89_test_fault_init(&f, 0xA1UL);
        string89_init(&s);
        r = string89_view_init(&v, (const unsigned char *)"payload", 7);
        string89_test_check_status(r, STRING89_OK, "fault from_view: view");
        if (r != STRING89_OK)
        {
            return;
        }
        string89_test_fault_fail_next(&f, k);
        r = string89_from_view(&s, &f.alloc, v);
        if (r == STRING89_OK)
        {
            string89_test_check(s.len == 7, "fault from_view: content");
            string89_test_check(f.live == 1, "fault from_view: one block");
            string89_free(&s, &f.alloc);
            done = 1;
        }
        else
        {
            string89_test_check_status(r, STRING89_ENOMEM,
                                       "fault from_view: ENOMEM");
            string89_test_check(s.data == NULL,
                                "fault from_view: data unchanged");
            string89_test_check(s.len == 0, "fault from_view: len unchanged");
        }
        string89_test_check(string89_test_fault_leaked(&f) == 0,
                            "fault from_view: no leak");
    }
    string89_test_check(done != 0, "fault from_view: success reached");
}

static void test_copy_failures(void)
{
    string89_test_fault f;
    string89 src;
    string89 dst;
    int r;
    int done;
    long k;

    done = 0;
    for (k = 1; done == 0 && k < 8; k += 1)
    {
        string89_test_fault_init(&f, 0xA2UL);
        string89_init(&src);
        string89_init(&dst);
        r = string89_from_view(&src, &f.alloc,
                               vbytes((const unsigned char *)"source", 6));
        string89_test_check_status(r, STRING89_OK, "fault copy: setup");
        string89_test_fault_fail_next(&f, k);
        r = string89_copy(&dst, &f.alloc, &src);
        if (r == STRING89_OK)
        {
            string89_test_check(dst.len == 6, "fault copy: content");
            string89_free(&dst, &f.alloc);
            done = 1;
        }
        else
        {
            string89_test_check_status(r, STRING89_ENOMEM,
                                       "fault copy: ENOMEM");
            string89_test_check(dst.data == NULL, "fault copy: data unchanged");
        }
        string89_free(&src, &f.alloc);
        string89_test_check(string89_test_fault_leaked(&f) == 0,
                            "fault copy: no leak");
    }
    string89_test_check(done != 0, "fault copy: success reached");
}

static void test_reserve_failures(void)
{
    string89_test_fault f;
    string89_buf b;
    size_t cap;
    int r;
    int done;
    long k;

    done = 0;
    for (k = 1; done == 0 && k < 8; k += 1)
    {
        string89_test_fault_init(&f, 0xA3UL);
        string89_buf_init(&b);
        r = string89_buf_set(&b, &f.alloc,
                             vbytes((const unsigned char *)"abcdef", 6));
        string89_test_check_status(r, STRING89_OK, "fault reserve: setup");
        cap = b.cap;
        string89_test_fault_fail_next(&f, k);
        r = string89_buf_reserve(&b, &f.alloc, cap + 100);
        if (r == STRING89_OK)
        {
            string89_test_check(b.cap >= cap + 100, "fault reserve: grown");
            done = 1;
        }
        else
        {
            string89_test_check_status(r, STRING89_ENOMEM,
                                       "fault reserve: ENOMEM");
            check_buf(&b, (const unsigned char *)"abcdef", 6, cap,
                      "fault reserve: unchanged");
        }
        string89_buf_free(&b, &f.alloc);
        string89_test_check(string89_test_fault_leaked(&f) == 0,
                            "fault reserve: no leak");
    }
    string89_test_check(done != 0, "fault reserve: success reached");
}

static void test_set_failures(void)
{
    string89_test_fault f;
    string89_buf b;
    size_t cap;
    int r;
    int done;
    long k;

    done = 0;
    for (k = 1; done == 0 && k < 8; k += 1)
    {
        string89_test_fault_init(&f, 0xA4UL);
        string89_buf_init(&b);
        r = string89_buf_set(&b, &f.alloc,
                             vbytes((const unsigned char *)"abcdef", 6));
        string89_test_check_status(r, STRING89_OK, "fault set: setup");
        cap = b.cap;
        string89_test_fault_fail_next(&f, k);
        r = string89_buf_set(
            &b, &f.alloc,
            vbytes((const unsigned char *)"0123456789abcdef", 16));
        if (r == STRING89_OK)
        {
            string89_test_view_is(string89_buf_view(&b),
                                  (const unsigned char *)"0123456789abcdef", 16,
                                  "fault set: content");
            done = 1;
        }
        else
        {
            string89_test_check_status(r, STRING89_ENOMEM, "fault set: ENOMEM");
            check_buf(&b, (const unsigned char *)"abcdef", 6, cap,
                      "fault set: unchanged");
        }
        string89_buf_free(&b, &f.alloc);
        string89_test_check(string89_test_fault_leaked(&f) == 0,
                            "fault set: no leak");
    }
    string89_test_check(done != 0, "fault set: success reached");
}

static void test_append_failures(void)
{
    string89_test_fault f;
    string89_buf b;
    size_t cap;
    int r;
    int done;
    long k;

    done = 0;
    for (k = 1; done == 0 && k < 8; k += 1)
    {
        string89_test_fault_init(&f, 0xA5UL);
        string89_buf_init(&b);
        r = string89_buf_set(&b, &f.alloc,
                             vbytes((const unsigned char *)"abcdef", 6));
        string89_test_check_status(r, STRING89_OK, "fault append: setup");
        cap = b.cap;
        string89_test_fault_fail_next(&f, k);
        r = string89_buf_append(&b, &f.alloc,
                                vbytes((const unsigned char *)"XY", 2));
        if (r == STRING89_OK)
        {
            string89_test_view_is(string89_buf_view(&b),
                                  (const unsigned char *)"abcdefXY", 8,
                                  "fault append: content");
            done = 1;
        }
        else
        {
            string89_test_check_status(r, STRING89_ENOMEM,
                                       "fault append: ENOMEM");
            check_buf(&b, (const unsigned char *)"abcdef", 6, cap,
                      "fault append: unchanged");
        }
        string89_buf_free(&b, &f.alloc);
        string89_test_check(string89_test_fault_leaked(&f) == 0,
                            "fault append: no leak");
    }
    string89_test_check(done != 0, "fault append: success reached");
}

static void fill_to_cap(string89_buf *b)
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
    r = string89_buf_append(b, NULL, vbytes(fill, need));
    string89_test_check_status(r, STRING89_OK, "fault: fill");
}

static void test_insert_failures(void)
{
    static const unsigned char ext[] = "wxyz";
    string89_test_fault f;
    string89_buf b;
    unsigned char snap[256];
    size_t n;
    size_t cap;
    int r;
    int done;
    long k;

    done = 0;
    for (k = 1; done == 0 && k < 8; k += 1)
    {
        string89_test_fault_init(&f, 0xA6UL);
        string89_buf_init(&b);
        r = string89_buf_set(&b, &f.alloc,
                             vbytes((const unsigned char *)"abcdef", 6));
        string89_test_check_status(r, STRING89_OK, "fault insert: setup");
        fill_to_cap(&b);
        n = b.len;
        cap = b.cap;
        memcpy(snap, b.data, n);
        string89_test_fault_fail_next(&f, k);
        r = string89_buf_insert(&b, &f.alloc, 3, vbytes(ext, sizeof(ext) - 1));
        if (r == STRING89_OK)
        {
            string89_test_check(b.len == n + sizeof(ext) - 1,
                                "fault insert: length");
            done = 1;
        }
        else
        {
            string89_test_check_status(r, STRING89_ENOMEM,
                                       "fault insert: ENOMEM");
            check_buf(&b, snap, n, cap, "fault insert: unchanged");
        }
        string89_buf_free(&b, &f.alloc);
        string89_test_check(string89_test_fault_leaked(&f) == 0,
                            "fault insert: no leak");
    }
    string89_test_check(done != 0, "fault insert: success reached");
}

static void test_replace_failures(void)
{
    static const unsigned char ext[] = "wxyz";
    string89_test_fault f;
    string89_buf b;
    unsigned char snap[256];
    size_t n;
    size_t cap;
    int r;
    int done;
    long k;

    done = 0;
    for (k = 1; done == 0 && k < 8; k += 1)
    {
        string89_test_fault_init(&f, 0xA7UL);
        string89_buf_init(&b);
        r = string89_buf_set(&b, &f.alloc,
                             vbytes((const unsigned char *)"abcdef", 6));
        string89_test_check_status(r, STRING89_OK, "fault replace: setup");
        fill_to_cap(&b);
        n = b.len;
        cap = b.cap;
        memcpy(snap, b.data, n);
        string89_test_fault_fail_next(&f, k);
        r = string89_buf_replace(&b, &f.alloc, 1, 1,
                                 vbytes(ext, sizeof(ext) - 1));
        if (r == STRING89_OK)
        {
            string89_test_check(b.len == n - 1 + sizeof(ext) - 1,
                                "fault replace: length");
            done = 1;
        }
        else
        {
            string89_test_check_status(r, STRING89_ENOMEM,
                                       "fault replace: ENOMEM");
            check_buf(&b, snap, n, cap, "fault replace: unchanged");
        }
        string89_buf_free(&b, &f.alloc);
        string89_test_check(string89_test_fault_leaked(&f) == 0,
                            "fault replace: no leak");
    }
    string89_test_check(done != 0, "fault replace: success reached");
}

static void test_cp_failures(void)
{
    string89_test_fault f;
    string89_buf b;
    size_t cap;
    int r;
    int done;
    long k;

    done = 0;
    for (k = 1; done == 0 && k < 8; k += 1)
    {
        string89_test_fault_init(&f, 0xA8UL);
        string89_buf_init(&b);
        r = string89_buf_set(&b, &f.alloc,
                             vbytes((const unsigned char *)"abcdef", 6));
        string89_test_check_status(r, STRING89_OK, "fault cp: setup");
        cap = b.cap;
        string89_test_fault_fail_next(&f, k);
        r = string89_buf_append_cp(&b, &f.alloc, 0x20AC);
        if (r == STRING89_OK)
        {
            string89_test_check(b.len == 9, "fault cp: length");
            done = 1;
        }
        else
        {
            string89_test_check_status(r, STRING89_ENOMEM, "fault cp: ENOMEM");
            check_buf(&b, (const unsigned char *)"abcdef", 6, cap,
                      "fault cp: unchanged");
        }
        string89_buf_free(&b, &f.alloc);
        string89_test_check(string89_test_fault_leaked(&f) == 0,
                            "fault cp: no leak");
    }
    string89_test_check(done != 0, "fault cp: success reached");
}

static void test_cross_allocator(void)
{
    string89_test_fault a;
    string89_test_fault b;
    string89 s;
    int r;

    string89_test_fault_init(&a, 0xB1UL);
    string89_test_fault_init(&b, 0xB2UL);
    string89_init(&s);
    r = string89_from_view(&s, &a.alloc,
                           vbytes((const unsigned char *)"owned", 5));
    string89_test_check_status(r, STRING89_OK, "cross: allocated by A");
    string89_free(&s, &a.alloc);
    string89_test_check(a.bad_free == 0, "cross: A free clean");
    string89_test_check(b.bad_free == 0, "cross: B untouched");
    string89_test_check(string89_test_fault_leaked(&a) == 0,
                        "cross: A no leak");
}

static void test_domain_lifecycle(void)
{
    string89_test_fault a;
    string89_test_fault b;
    string89 s;
    string89_buf buf;
    unsigned char *old;
    size_t oldlen;
    int r;

    string89_test_fault_init(&a, 0xB3UL);
    string89_test_fault_init(&b, 0xB4UL);
    string89_init(&s);
    string89_buf_init(&buf);
    r = string89_buf_append(&buf, &a.alloc,
                            vbytes((const unsigned char *)"grow", 4));
    string89_test_check_status(r, STRING89_OK, "domain: allocate via A");
    r = string89_buf_append(&buf, &a.alloc,
                            vbytes((const unsigned char *)"-ing", 4));
    string89_test_check_status(r, STRING89_OK, "domain: mutate via A");
    old = buf.data;
    oldlen = buf.len;
    r = string89_take(&s, &buf);
    string89_test_check_status(r, STRING89_OK, "domain: take");
    string89_test_check(s.data == old, "domain: pointer preserved");
    string89_test_check(s.len == oldlen, "domain: length preserved");
    string89_free(&s, &a.alloc);
    string89_test_check(a.bad_free == 0, "domain: A free clean");
    string89_test_check(b.bad_free == 0, "domain: B untouched");
    string89_test_check(string89_test_fault_leaked(&a) == 0,
                        "domain: A no leak");
}

static void test_realloc_registry(void)
{
    string89_test_fault a;
    string89_test_fault b;
    void *p;
    void *q;

    string89_test_fault_init(&a, 0xB5UL);
    string89_test_fault_init(&b, 0xB6UL);
    p = a.alloc.malloc_fn(a.alloc.ctx, 8);
    string89_test_check(p != NULL, "registry: allocated");
    if (p == NULL)
    {
        return;
    }
    string89_test_fault_fail_next(&a, 1);
    q = a.alloc.realloc_fn(a.alloc.ctx, p, 16);
    string89_test_check(q == NULL, "registry: injected failure");
    if (q != NULL)
    {
        a.alloc.free_fn(a.alloc.ctx, q);
        return;
    }
    string89_test_check(a.slots[0].p == p && a.slots[0].size == 8,
                        "registry: unchanged after failure");
    q = b.alloc.realloc_fn(b.alloc.ctx, p, 16);
    string89_test_check(q == NULL && b.bad_free != 0,
                        "registry: rejects foreign pointer");
    string89_test_fault_fail_next(&a, 0);
    q = a.alloc.realloc_fn(a.alloc.ctx, p, 16);
    string89_test_check(q != NULL, "registry: realloc succeeds");
    if (q == NULL)
    {
        a.alloc.free_fn(a.alloc.ctx, p);
        return;
    }
    string89_test_check(a.slots[0].p == q && a.slots[0].size == 16,
                        "registry: updated slot");
    string89_test_check(a.live == 1, "registry: one live block");
    a.alloc.free_fn(a.alloc.ctx, q);
    string89_test_check(string89_test_fault_leaked(&a) == 0,
                        "registry: no leak");
}

int main(void)
{
    test_from_view_failures();
    test_copy_failures();
    test_reserve_failures();
    test_set_failures();
    test_append_failures();
    test_insert_failures();
    test_replace_failures();
    test_cp_failures();
    test_cross_allocator();
    test_domain_lifecycle();
    test_realloc_registry();
    return string89_test_report();
}
