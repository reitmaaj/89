/* test_regression.c - the highest-value regression corpus. */

#include <string.h>

#include <dlx89.h>

#include "dlx89_test.h"

static void ok(const char *src)
{
    dlx89_program *p;
    dlx89_error e;
    dlx89_status st;

    p = NULL;
    e.status = DLX89_OK;
    st = dlx89_parse(&p, src, strlen(src), NULL, &e);
    T_STATUS(st, DLX89_OK);
    if (st == DLX89_OK)
    {
        dlx89_program_destroy(p);
    }
}

static void bad(const char *src, dlx89_status want)
{
    dlx89_program *p;
    dlx89_error e;
    dlx89_status st;

    p = NULL;
    e.status = DLX89_OK;
    st = dlx89_parse(&p, src, strlen(src), NULL, &e);
    T_STATUS(st, want);
    T_ASSERT(p == NULL);
}

static void test_valid(void)
{
    ok("ready().\n");
    ok("loop(x) :- edge(x, x).\n");
    ok("has_parent(x) :- parent(x, y).\n");
    ok("edge(edge, edge) :- edge_source(edge).\n");
    ok("red(red) :- color(red, \"red\").\n");
    ok("p(x) :- p(), p(x, x).\n");
    ok("\xE7\xA5\x96\xE5\x85\x88(\xE7\x94\xB2, \xE4\xB8\x99) :- "
       "\xE8\xA6\xAA(\xE7\x94\xB2, \xE4\xB9\x99), "
       "\xE7\xA5\x96\xE5\x85\x88(\xE4\xB9\x99, \xE4\xB8\x99).\n");
    ok("\xCF\x80(x) :- \xCF\x81(x).\n");
    ok("same(a, \xD0\xB0) :- pair(a, \xD0\xB0).\n");
    ok("zero(0).\npositive(42).\nnegative(-42).\n"
       "huge(999999999999999999999999999999999999999999).\n");
}

static void test_rejected(void)
{
    bad("person(x).\n", DLX89_EFACT);
    bad("bad(x) :- ready().\n", DLX89_EUNSAFE);
    bad("bad(x) :- q(y).\n", DLX89_EUNSAFE);
    bad("n(-0).\n", DLX89_EINTEGER);
    bad("n(+1).\n", DLX89_EINTEGER);
    bad("n(01).\n", DLX89_EINTEGER);
    bad("n(1.0).\n", DLX89_EINTEGER);
    bad("n(1e3).\n", DLX89_EINTEGER);
    bad("42(x).\n", DLX89_ESYNTAX);
    bad("p(42x).\n", DLX89_EINTEGER);
    bad("# comment\n", DLX89_ETOKEN);
    bad("/* comment */\n", DLX89_ETOKEN);
    bad("cafe\xCC\x81(\"x\").\n", DLX89_ENFC);
    bad("p(\"a\"\x80).\n", DLX89_EUTF8);
}

int main(void)
{
    test_valid();
    test_rejected();
    return dlx89_test_summary();
}
