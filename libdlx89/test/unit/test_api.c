/* test_api.c - Tier 24: public API boundary contract. */

#include <string.h>

#include <dlx89.h>

#include "dlx89_test.h"

static void test_parse_arguments(void)
{
    dlx89_program *p;
    dlx89_error e;
    dlx89_options options;

    e.status = DLX89_OK;
    T_STATUS(dlx89_parse(NULL, "p().", 4, NULL, &e), DLX89_EINVAL);

    p = NULL;
    T_STATUS(dlx89_parse(&p, NULL, 1, NULL, &e), DLX89_EINVAL);
    T_ASSERT(p == NULL);

    dlx89_options_init(&options);
    T_STATUS(dlx89_parse_ex(NULL, "p().", 4, &options, &e), DLX89_EINVAL);

    p = NULL;
    T_STATUS(dlx89_parse_ex(&p, NULL, 1, NULL, &e), DLX89_EINVAL);
    T_ASSERT(p == NULL);
}

static void test_empty_input(void)
{
    dlx89_program *p;
    dlx89_error e;
    dlx89_status st;

    p = NULL;
    e.status = DLX89_OK;
    st = dlx89_parse(&p, "", 0, NULL, &e);
    T_STATUS(st, DLX89_OK);
    T_ASSERT(p != NULL);
    if (p != NULL)
    {
        T_EQ_SIZE(dlx89_program_clause_count(p), 0);
        T_ASSERT(dlx89_program_clause_at(p, 0) == NULL);
        dlx89_program_destroy(p);
    }
}

static void test_null_views(void)
{
    T_EQ_SIZE(dlx89_program_clause_count(NULL), 0);
    T_ASSERT(dlx89_program_clause_at(NULL, 0) == NULL);
    dlx89_program_destroy(NULL);
}

static void test_status_totality(void)
{
    static const dlx89_status all[] = {
        DLX89_OK,       DLX89_EUTF8,    DLX89_ETOKEN, DLX89_ESTRING,
        DLX89_EINTEGER, DLX89_ESYNTAX,  DLX89_ENFC,   DLX89_EFACT,
        DLX89_EUNSAFE,  DLX89_ELIMIT,   DLX89_ENOMEM, DLX89_EINVAL,
        DLX89_EIO,      DLX89_EINTERNAL};
    size_t i;

    for (i = 0; i < sizeof(all) / sizeof(all[0]); i = i + 1)
    {
        T_ASSERT(dlx89_status_name(all[i]) != NULL);
        T_ASSERT(dlx89_status_message(all[i]) != NULL);
    }
    T_ASSERT(strcmp(dlx89_status_name((dlx89_status)-1234), "UNKNOWN") == 0);
    T_ASSERT(dlx89_status_message((dlx89_status)-1234) != NULL);
}

static void test_write_arguments(void)
{
    dlx89_sink sink;
    dlx89_error e;

    e.status = DLX89_OK;
    T_STATUS(dlx89_write(NULL, NULL, &e), DLX89_EINVAL);
    sink.write = NULL;
    sink.ctx = NULL;
    T_STATUS(dlx89_write(NULL, &sink, &e), DLX89_EINVAL);
}

static void test_null_guards(void)
{
    dlx89_limits limits;
    dlx89_options options;

    dlx89_limits_default(NULL);
    dlx89_options_init(NULL);
    dlx89_alloc_init(NULL);

    memset(&limits, 0xff, sizeof(limits));
    dlx89_limits_default(&limits);
    T_ASSERT(limits.max_arity != 0);

    memset(&options, 0, sizeof(options));
    dlx89_options_init(&options);
    T_ASSERT(options.alloc.alloc != NULL);
}

static void test_error_and_alloc(void)
{
    dlx89_program *p;
    dlx89_status st;
    dlx89_alloc alloc;

    p = NULL;
    st = dlx89_parse(&p, "person(x).", 10, NULL, NULL);
    T_STATUS(st, DLX89_EFACT);
    T_ASSERT(p == NULL);

    p = NULL;
    st = dlx89_parse(&p, "p(", 2, NULL, NULL);
    T_STATUS(st, DLX89_ESYNTAX);
    T_ASSERT(p == NULL);

    memset(&alloc, 0, sizeof(alloc));
    dlx89_alloc_init(&alloc);
    p = NULL;
    st = dlx89_parse(&p, "ready().", 8, &alloc, NULL);
    T_STATUS(st, DLX89_OK);
    if (st == DLX89_OK)
    {
        dlx89_program_destroy(p);
    }
}

static void test_options(void)
{
    dlx89_options options;
    dlx89_limits limits;

    memset(&options, 0, sizeof(options));
    dlx89_options_init(&options);
    T_ASSERT(options.alloc.alloc != NULL);
    T_ASSERT(options.alloc.realloc != NULL);
    T_ASSERT(options.alloc.free != NULL);
    T_ASSERT(options.limits == NULL);

    memset(&limits, 0, sizeof(limits));
    dlx89_limits_default(&limits);
    T_ASSERT(limits.max_input_bytes != 0);
}

int main(void)
{
    test_parse_arguments();
    test_empty_input();
    test_null_views();
    test_status_totality();
    test_write_arguments();
    test_null_guards();
    test_error_and_alloc();
    test_options();
    return dlx89_test_summary();
}
