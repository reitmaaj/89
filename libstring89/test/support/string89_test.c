/* string89_test.c - shared test harness for libstring89. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "string89_test.h"
#include "unicode89.h"

#define FAULT_MAGIC 0x5789ABCDUL

int string89_test_failures = 0;
int string89_test_checks = 0;

void string89_test_check(int cond, const char *what)
{
    string89_test_checks += 1;
    if (cond == 0)
    {
        string89_test_failures += 1;
        fprintf(stderr, "FAIL: %s\n", what);
    }
}

int string89_test_report(void)
{
    if (string89_test_failures != 0)
    {
        fprintf(stderr, "%d/%d checks FAILED\n", string89_test_failures,
                string89_test_checks);
        return 1;
    }
    printf("all %d checks passed\n", string89_test_checks);
    return 0;
}

void string89_test_check_status(int got, int want, const char *what)
{
    string89_test_checks += 1;
    if (got != want)
    {
        string89_test_failures += 1;
        fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
        exit(EXIT_FAILURE);
    }
}

string89_view string89_test_cview(const char *s)
{
    string89_view v;

    v.data = (const unsigned char *)s;
    v.len = strlen(s);
    return v;
}

size_t string89_test_put_cp(unsigned char *buf, size_t at, unicode89_cp cp)
{
    int w;

    w = unicode89_utf8_encode(cp, buf + at);
    return at + (size_t)w;
}

void string89_test_valid_view(string89_view v, const char *what)
{
    int ok;

    if (v.len != 0)
    {
        string89_test_check(v.data != NULL, what);
        if (v.data == NULL)
        {
            return;
        }
    }
    ok = unicode89_utf8_valid(v.data, v.len);
    string89_test_check(ok != 0, what);
}

void string89_test_valid_str(const string89 *s, const char *what)
{
    string89_view v;

    v = string89_view_of(s);
    string89_test_valid_view(v, what);
}

void string89_test_valid_buf(const string89_buf *s, const char *what)
{
    string89_view v;

    string89_test_check(s->len <= s->cap, what);
    if (s->cap != 0)
    {
        string89_test_check(s->data != NULL, what);
    }
    if (s->data == NULL)
    {
        string89_test_check(s->cap == 0, what);
    }
    v = string89_buf_view(s);
    string89_test_valid_view(v, what);
}

void string89_test_view_is(string89_view v, const unsigned char *bytes,
                           size_t len, const char *what)
{
    int eq;

    string89_test_check(v.len == len, what);
    if (v.len != len)
    {
        return;
    }
    if (len == 0)
    {
        return;
    }
    eq = memcmp(v.data, bytes, len);
    string89_test_check(eq == 0, what);
}

/* ---- Fault allocator ------------------------------------------------------
 */

struct string89_test_hdr
{
    unsigned long magic;
    size_t size;
    string89_test_fault *owner;
};

static struct string89_test_hdr *fault_hdr(void *p)
{
    unsigned char *base;
    struct string89_test_hdr *h;

    base = (unsigned char *)p;
    h = (struct string89_test_hdr *)(base - sizeof(struct string89_test_hdr));
    return h;
}

static void fault_register(string89_test_fault *f, void *p, size_t size)
{
    int i;

    for (i = 0; i < STRING89_TEST_SLOTS; i += 1)
    {
        if (f->slots[i].used == 0)
        {
            f->slots[i].used = 1;
            f->slots[i].p = p;
            f->slots[i].size = size;
            return;
        }
    }
    f->bad_free = 1;
}

static string89_test_slot *fault_find(string89_test_fault *f, void *p)
{
    int i;

    for (i = 0; i < STRING89_TEST_SLOTS; i += 1)
    {
        if (f->slots[i].used != 0 && f->slots[i].p == p)
        {
            return &f->slots[i];
        }
    }
    f->bad_free = 1;
    return NULL;
}

static void *fault_malloc(void *ctx, size_t size)
{
    string89_test_fault *f;
    struct string89_test_hdr *h;
    unsigned char *base;
    void *user;

    f = (string89_test_fault *)ctx;
    f->calls += 1;
    if (f->fail_at != 0)
    {
        if (f->calls == f->fail_at)
        {
            return NULL;
        }
    }
    if (size > STRING89_NPOS - sizeof(struct string89_test_hdr))
    {
        return NULL;
    }
    base = (unsigned char *)malloc(sizeof(struct string89_test_hdr) + size);
    if (base == NULL)
    {
        return NULL;
    }
    h = (struct string89_test_hdr *)base;
    h->magic = f->tag ^ FAULT_MAGIC;
    h->size = size;
    h->owner = f;
    user = base + sizeof(struct string89_test_hdr);
    fault_register(f, user, size);
    f->live += 1;
    return user;
}

static void *fault_realloc(void *ctx, void *ptr, size_t size)
{
    string89_test_fault *f;
    struct string89_test_hdr *h;
    struct string89_test_hdr *nh;
    string89_test_slot *slot;
    unsigned char *base;
    void *user;

    f = (string89_test_fault *)ctx;
    if (ptr == NULL)
    {
        return fault_malloc(ctx, size);
    }
    f->calls += 1;
    if (f->fail_at != 0)
    {
        if (f->calls == f->fail_at)
        {
            return NULL;
        }
    }
    slot = fault_find(f, ptr);
    if (slot == NULL)
    {
        return NULL;
    }
    h = fault_hdr(ptr);
    if (h->magic != (f->tag ^ FAULT_MAGIC) || h->owner != f)
    {
        f->bad_free = 1;
        return NULL;
    }
    if (size > STRING89_NPOS - sizeof(struct string89_test_hdr))
    {
        return NULL;
    }
    base = (unsigned char *)realloc(h, sizeof(struct string89_test_hdr) + size);
    if (base == NULL)
    {
        return NULL;
    }
    nh = (struct string89_test_hdr *)base;
    nh->size = size;
    user = base + sizeof(struct string89_test_hdr);
    slot->p = user;
    slot->size = size;
    return user;
}

static void fault_free(void *ctx, void *ptr)
{
    string89_test_fault *f;
    struct string89_test_hdr *h;
    string89_test_slot *slot;

    f = (string89_test_fault *)ctx;
    if (ptr == NULL)
    {
        return;
    }
    f->frees += 1;
    slot = fault_find(f, ptr);
    if (slot == NULL)
    {
        return;
    }
    h = fault_hdr(ptr);
    if (h->magic != (f->tag ^ FAULT_MAGIC))
    {
        f->bad_free = 1;
        return;
    }
    if (h->owner != f)
    {
        f->bad_free = 1;
        return;
    }
    h->magic = 0;
    slot->used = 0;
    slot->p = NULL;
    slot->size = 0;
    f->live -= 1;
    free(h);
}

void string89_test_fault_init(string89_test_fault *f, unsigned long tag)
{
    int i;

    f->alloc.ctx = f;
    f->alloc.malloc_fn = fault_malloc;
    f->alloc.realloc_fn = fault_realloc;
    f->alloc.free_fn = fault_free;
    f->fail_at = 0;
    f->calls = 0;
    f->frees = 0;
    f->live = 0;
    f->bad_free = 0;
    f->tag = tag;
    for (i = 0; i < STRING89_TEST_SLOTS; i += 1)
    {
        f->slots[i].used = 0;
        f->slots[i].p = NULL;
        f->slots[i].size = 0;
    }
}

void string89_test_fault_fail_next(string89_test_fault *f, long n)
{
    if (n == 0)
    {
        f->fail_at = 0;
        return;
    }
    f->fail_at = f->calls + n;
}

int string89_test_fault_leaked(const string89_test_fault *f)
{
    if (f->live != 0)
    {
        return 1;
    }
    if (f->bad_free != 0)
    {
        return 1;
    }
    return 0;
}

/* ---- PRNG -----------------------------------------------------------------
 */

unsigned long string89_test_rand(unsigned long *state)
{
    unsigned long x;

    x = *state;
    x = x ^ (x << 13);
    x = x ^ (x >> 7);
    x = x ^ (x << 17);
    *state = x;
    return x;
}
