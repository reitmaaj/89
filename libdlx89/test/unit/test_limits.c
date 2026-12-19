/* test_limits.c - Tier 17: configurable implementation limits. */

#include <string.h>

#include <dlx89.h>

#include "dlx89_test.h"

static dlx89_status run(const dlx89_limits *limits, const char *src,
                        dlx89_program **out)
{
    dlx89_options options;
    dlx89_error e;

    dlx89_options_init(&options);
    options.limits = limits;
    *out = NULL;
    e.status = DLX89_OK;
    return dlx89_parse_ex(out, src, strlen(src), &options, &e);
}

static void expect_ok(const dlx89_limits *limits, const char *src)
{
    dlx89_program *p;
    dlx89_status st;

    p = NULL;
    st = run(limits, src, &p);
    T_STATUS(st, DLX89_OK);
    dlx89_program_destroy(p);
}

static void expect_limit(const dlx89_limits *limits, const char *src)
{
    dlx89_program *p;
    dlx89_status st;

    p = NULL;
    st = run(limits, src, &p);
    T_STATUS(st, DLX89_ELIMIT);
    T_ASSERT(p == NULL);
}

static void test_zero_unlimited(void)
{
    dlx89_limits limits;

    memset(&limits, 0, sizeof(limits));
    expect_ok(&limits, "parent(\"alice\", \"bob\").\n"
                       "ancestor(x, y) :- parent(x, y).\n");
}

static void test_defaults(void)
{
    dlx89_limits limits;
    dlx89_alloc alloc;

    memset(&limits, 0xff, sizeof(limits));
    dlx89_limits_default(&limits);
    T_ASSERT(limits.max_input_bytes > 0);
    T_ASSERT(limits.max_identifier_bytes > 0);
    T_ASSERT(limits.max_string_bytes > 0);
    T_ASSERT(limits.max_integer_digits > 0);
    T_ASSERT(limits.max_arity > 0);
    T_ASSERT(limits.max_clauses > 0);
    T_ASSERT(limits.max_body_atoms > 0);
    T_ASSERT(limits.max_terms > 0);
    expect_ok(&limits, "ready().");

    memset(&alloc, 0, sizeof(alloc));
    dlx89_alloc_init(&alloc);
    T_ASSERT(alloc.alloc != NULL);
}

static void test_input_bytes(void)
{
    dlx89_limits limits;

    memset(&limits, 0, sizeof(limits));
    limits.max_input_bytes = 4;
    expect_ok(&limits, "p().");
    expect_limit(&limits, "ready().");
}

static void test_identifier_bytes(void)
{
    dlx89_limits limits;

    memset(&limits, 0, sizeof(limits));
    limits.max_identifier_bytes = 2;
    expect_ok(&limits, "ab().");
    expect_limit(&limits, "abc().");
}

static void test_string_bytes(void)
{
    dlx89_limits limits;

    memset(&limits, 0, sizeof(limits));
    limits.max_string_bytes = 1;
    expect_ok(&limits, "p(\"a\").");
    expect_ok(&limits, "p(\"\").");
    expect_limit(&limits, "p(\"ab\").");
}

static void test_integer_digits(void)
{
    dlx89_limits limits;

    memset(&limits, 0, sizeof(limits));
    limits.max_integer_digits = 1;
    expect_ok(&limits, "n(4).");
    expect_limit(&limits, "n(42).");
}

static void test_arity(void)
{
    dlx89_limits limits;

    memset(&limits, 0, sizeof(limits));
    limits.max_arity = 1;
    expect_ok(&limits, "p(1).");
    expect_ok(&limits, "p().");
    expect_limit(&limits, "p(1, 2).");
}

static void test_clauses(void)
{
    dlx89_limits limits;

    memset(&limits, 0, sizeof(limits));
    limits.max_clauses = 1;
    expect_ok(&limits, "p().");
    expect_limit(&limits, "p().q().");
}

static void test_body_atoms(void)
{
    dlx89_limits limits;

    memset(&limits, 0, sizeof(limits));
    limits.max_body_atoms = 1;
    expect_ok(&limits, "p(x) :- q(x).");
    expect_limit(&limits, "p(x) :- q(x), r(x).");
}

static void test_terms(void)
{
    dlx89_limits limits;

    memset(&limits, 0, sizeof(limits));
    limits.max_terms = 2;
    expect_ok(&limits, "p(1, 2).");
    expect_limit(&limits, "p(1, 2, 3).");
    expect_ok(&limits, "p(1) :- q(1).");
    expect_limit(&limits, "p(1) :- q(1, 2).");
}

static void test_parse_default(void)
{
    dlx89_program *p;

    p = NULL;
    T_STATUS(dlx89_parse(&p, "ready().", 8, NULL, NULL), DLX89_OK);
    dlx89_program_destroy(p);
}

int main(void)
{
    test_zero_unlimited();
    test_defaults();
    test_input_bytes();
    test_identifier_bytes();
    test_string_bytes();
    test_integer_digits();
    test_arity();
    test_clauses();
    test_body_atoms();
    test_terms();
    test_parse_default();
    return dlx89_test_summary();
}
