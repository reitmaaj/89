/* test_fault_alloc.c - fail every allocation through the public allocator.
 *
 * Unlike test_fault.c, this uses dlx89_parse_ex with a caller allocator that
 * fails at a chosen call. Because the library routes every allocation through
 * that allocator, this also exercises the allocation-failure branches in the
 * production objects (used by the coverage gate). */

#include <stdlib.h>
#include <string.h>

#include <dlx89.h>

#include "dlx89_test.h"

struct fault_alloc
{
    unsigned long calls;
    unsigned long fail_at;
    int armed;
};

static void *fa_alloc(void *ud, size_t size)
{
    struct fault_alloc *f;

    f = (struct fault_alloc *)ud;
    f->calls = f->calls + 1;
    if (f->armed != 0)
    {
        if (f->calls == f->fail_at)
        {
            return NULL;
        }
    }
    return malloc(size);
}

static void *fa_realloc(void *ud, void *ptr, size_t size)
{
    struct fault_alloc *f;

    f = (struct fault_alloc *)ud;
    f->calls = f->calls + 1;
    if (f->armed != 0)
    {
        if (f->calls == f->fail_at)
        {
            return NULL;
        }
    }
    return realloc(ptr, size);
}

static void fa_free(void *ud, void *ptr)
{
    (void)ud;
    free(ptr);
}

static void make_options(dlx89_options *options, struct fault_alloc *f,
                         int armed, unsigned long fail_at)
{
    f->calls = 0;
    f->fail_at = fail_at;
    f->armed = armed;
    options->alloc.alloc = fa_alloc;
    options->alloc.realloc = fa_realloc;
    options->alloc.free = fa_free;
    options->alloc.userdata = f;
    options->limits = NULL;
}

static void check_case(const char *src)
{
    struct fault_alloc f;
    dlx89_options options;
    dlx89_program *p;
    dlx89_error e;
    dlx89_status st;
    unsigned long total;
    unsigned long i;

    make_options(&options, &f, 0, 0);
    p = NULL;
    e.status = DLX89_OK;
    st = dlx89_parse_ex(&p, src, strlen(src), &options, &e);
    T_STATUS(st, DLX89_OK);
    if (st == DLX89_OK)
    {
        dlx89_program_destroy(p);
    }
    total = f.calls;
    T_ASSERT(total > 0);

    for (i = 1; i <= total; i = i + 1)
    {
        make_options(&options, &f, 1, i);
        p = NULL;
        e.status = DLX89_OK;
        st = dlx89_parse_ex(&p, src, strlen(src), &options, &e);
        T_STATUS(st, DLX89_ENOMEM);
        T_ASSERT(p == NULL);
    }
}

int main(void)
{
    check_case("ready().");
    check_case("p(x) :- q(x).");
    check_case("n(12345678901234567890).");
    check_case("averylongidentifiername().");
    check_case("s(\"a fairly long string constant\").");
    check_case("s(\"a\\nb\").");
    check_case("s(\"caf\\u{e9}\").");
    check_case("parent(\"alice\", \"bob\").\n"
               "ancestor(x, z) :- parent(x, y), ancestor(y, z).\n");
    check_case("\xE7\xA5\x96\xE5\x85\x88(\xE7\x94\xB2) :- "
               "\xE8\xA6\xAA(\xE7\x94\xB2, \xE4\xB9\x99).");
    return dlx89_test_summary();
}
