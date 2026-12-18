/* test_diagnostics.c - Tier 20: error spans and positions. */

#include <string.h>

#include <dlx89.h>

#include "dlx89_test.h"

static dlx89_status parse(const char *src, dlx89_error *e)
{
    dlx89_program *p;
    dlx89_status st;

    p = NULL;
    e->status = DLX89_OK;
    e->span.begin.byte = 0;
    e->span.end.byte = 0;
    e->span.begin.line = 0;
    e->span.begin.column = 0;
    st = dlx89_parse(&p, src, strlen(src), NULL, e);
    T_ASSERT(p == NULL);
    return st;
}

static void test_fact_variable_span(void)
{
    dlx89_error e;
    dlx89_status st;

    st = parse("person(x).", &e);
    T_STATUS(st, DLX89_EFACT);
    T_EQ_SIZE(e.span.begin.byte, 7);
    T_EQ_SIZE(e.span.end.byte, 8);
    T_EQ_SIZE(e.index, 0);
}

static void test_unsafe_head_span(void)
{
    dlx89_error e;
    dlx89_status st;

    st = parse("p(x) :- q(y).", &e);
    T_STATUS(st, DLX89_EUNSAFE);
    T_EQ_SIZE(e.span.begin.byte, 2);
    T_EQ_SIZE(e.span.end.byte, 3);
}

static void test_multibyte_column(void)
{
    dlx89_error e;
    dlx89_status st;

    /* One LF then a two-byte scalar before the offending variable. */
    st = parse("\n\xCF\x80(x) :- q().", &e);
    T_STATUS(st, DLX89_EUNSAFE);
    T_EQ_SIZE(e.span.begin.byte, 4);
    T_EQ_SIZE(e.span.begin.line, 1);
    T_EQ_SIZE(e.span.begin.column, 2);
}

static void test_utf8_span(void)
{
    dlx89_error e;
    dlx89_status st;

    st = parse("p(\"a\"\x80).", &e);
    T_STATUS(st, DLX89_EUTF8);
    T_EQ_SIZE(e.span.begin.byte, 5);
    T_EQ_SIZE(e.span.end.byte, 5);
    T_EQ_SIZE(e.span.begin.column, 5);
}

static void test_nfc_span(void)
{
    dlx89_error e;
    dlx89_status st;

    st = parse("cafe\xCC\x81(\"x\").", &e);
    T_STATUS(st, DLX89_ENFC);
    T_EQ_SIZE(e.span.begin.byte, 0);
    T_EQ_SIZE(e.span.end.byte, 6);
}

static void test_integer_span(void)
{
    dlx89_error e;
    dlx89_status st;

    st = parse("n(-0).", &e);
    T_STATUS(st, DLX89_EINTEGER);
    T_EQ_SIZE(e.span.begin.byte, 2);
    T_EQ_SIZE(e.span.end.byte, 4);
}

int main(void)
{
    test_fact_variable_span();
    test_unsafe_head_span();
    test_multibyte_column();
    test_utf8_span();
    test_nfc_span();
    test_integer_span();
    return dlx89_test_summary();
}
