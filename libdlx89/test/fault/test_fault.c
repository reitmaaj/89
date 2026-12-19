/* test_fault.c - allocation failure at every allocation point.
 *
 * For each program, count the allocations of a successful parse, then fail
 * exactly one allocation at a time and require DLX89_ENOMEM with *out NULL and
 * no leaked partial state. */

#include <string.h>

#include <dlx89.h>

#include "dlx89_fault.h"
#include "dlx89_test.h"

static const char *const cases[] = {
    "ready().", "p(x) :- q(x).",
    "parent(\"alice\", \"bob\").\nancestor(x, y) :- parent(x, y).\n"
    "ancestor(x, z) :- parent(x, y), ancestor(y, z).\n",
    "p(\"a\\nb\", -42) :- q(x), r(\"caf\\u{e9}\").",
    "\xE7\xA5\x96\xE5\x85\x88(\xE7\x94\xB2) :- "
    "\xE8\xA6\xAA(\xE7\x94\xB2, \xE4\xB9\x99)."};

static void check_case(const char *src)
{
    dlx89_program *p;
    dlx89_error e;
    dlx89_status st;
    unsigned long total;
    unsigned long i;

    dlx89_test_alloc_reset();
    p = NULL;
    e.status = DLX89_OK;
    st = dlx89_parse(&p, src, strlen(src), NULL, &e);
    T_STATUS(st, DLX89_OK);
    if (st == DLX89_OK)
    {
        dlx89_program_destroy(p);
    }
    total = dlx89_test_alloc_calls();
    T_ASSERT(total > 0);

    for (i = 1; i <= total; i = i + 1)
    {
        dlx89_test_fail_alloc_at(i);
        p = NULL;
        e.status = DLX89_OK;
        st = dlx89_parse(&p, src, strlen(src), NULL, &e);
        T_STATUS(st, DLX89_ENOMEM);
        T_ASSERT(p == NULL);
    }

    dlx89_test_alloc_reset();
    p = NULL;
    st = dlx89_parse(&p, src, strlen(src), NULL, &e);
    T_STATUS(st, DLX89_OK);
    dlx89_program_destroy(p);
}

/* The explicit-options entry point has the same failure discipline. */
static void check_ex(void)
{
    const char *src;
    dlx89_options options;
    dlx89_program *p;
    dlx89_error e;
    dlx89_status st;
    unsigned long total;
    unsigned long i;

    src = "p(x) :- q(x).";
    dlx89_options_init(&options);

    dlx89_test_alloc_reset();
    p = NULL;
    e.status = DLX89_OK;
    st = dlx89_parse_ex(&p, src, strlen(src), &options, &e);
    T_STATUS(st, DLX89_OK);
    if (st == DLX89_OK)
    {
        dlx89_program_destroy(p);
    }
    total = dlx89_test_alloc_calls();
    T_ASSERT(total > 0);

    for (i = 1; i <= total; i = i + 1)
    {
        dlx89_test_fail_alloc_at(i);
        p = NULL;
        e.status = DLX89_OK;
        st = dlx89_parse_ex(&p, src, strlen(src), &options, &e);
        T_STATUS(st, DLX89_ENOMEM);
        T_ASSERT(p == NULL);
    }
    dlx89_test_alloc_reset();
}

int main(void)
{
    size_t i;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i = i + 1)
    {
        check_case(cases[i]);
    }
    check_ex();
    return dlx89_test_summary();
}
