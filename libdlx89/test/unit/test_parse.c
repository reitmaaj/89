/* test_parse.c - Tiers 4-9: syntax, groundness, safety, and identity. */

#include <string.h>

#include <dlx89.h>

#include "dlx89_test.h"

static void expect_ok(const char *src)
{
    dlx89_program *p;
    dlx89_error e;
    dlx89_status st;

    p = NULL;
    e.status = DLX89_OK;
    st = dlx89_parse(&p, src, strlen(src), NULL, &e);
    T_STATUS(st, DLX89_OK);
    if (st != DLX89_OK)
    {
        return;
    }
    T_ASSERT(p != NULL);
    dlx89_program_destroy(p);
}

static void expect_reject(const char *src, dlx89_status want)
{
    dlx89_program *p;
    dlx89_error e;
    dlx89_status st;

    p = NULL;
    e.status = DLX89_OK;
    st = dlx89_parse(&p, src, strlen(src), NULL, &e);
    T_STATUS(st, want);
    T_ASSERT(p == NULL);
    T_ASSERT(e.status == want);
}

static void test_documents(void)
{
    expect_ok("");
    expect_ok("\n\n");
    expect_ok("ready().");
    expect_ok("ready().\n");
    expect_ok("p().\nq().\n");
    expect_ok("p(\"x\").\n\r\nq(\"y\").");
}

static void test_atoms_syntax(void)
{
    expect_ok("p().");
    expect_ok("p(x) :- q(x).");
    expect_ok("p() :- q().");
    expect_ok("p(x, y) :- q(x), r(y), s(x, y).");
    expect_ok("p(x, \"x\", -1) :- q(x).");
    expect_ok("\xE7\xA5\x96\xE5\x85\x88(\xE7\x94\xB2, \xE4\xB9\x99) :- "
              "\xE8\xA6\xAA(\xE7\x94\xB2, \xE4\xB9\x99).");
}

static void test_syntax_rejections(void)
{
    expect_reject("p", DLX89_ESYNTAX);
    expect_reject("p(", DLX89_ESYNTAX);
    expect_reject("p()", DLX89_ESYNTAX);
    expect_reject("p(x", DLX89_ESYNTAX);
    expect_reject("p(x).", DLX89_EFACT);
    expect_reject("p(x) :-", DLX89_ESYNTAX);
    expect_reject("p(x) :- .", DLX89_ESYNTAX);
    expect_reject("p(x) :- q(x)", DLX89_ESYNTAX);
    expect_reject("p(x) :- , q(x).", DLX89_ESYNTAX);
    expect_reject("p(x) :- q(x),.", DLX89_ESYNTAX);
    expect_reject("\"p\"(x).", DLX89_ESYNTAX);
    expect_reject("42(x).", DLX89_ESYNTAX);
    expect_reject("p(,).", DLX89_ESYNTAX);
    expect_reject("p(x,).", DLX89_ESYNTAX);
    expect_reject(".", DLX89_ESYNTAX);
    expect_reject(":- p().", DLX89_ESYNTAX);
}

static void test_fact_groundness(void)
{
    expect_ok("person(\"alice\").");
    expect_ok("number(0).");
    expect_ok("number(-42).");
    expect_ok("pair(\"alice\", 42).");
    expect_ok("\xE6\x9D\xB1\xE4\xBA\xAC(\"\xE6\x9D\xB1\xE4\xBA\xAC\").");
    expect_ok("person(\"x\").");

    expect_reject("person(x).", DLX89_EFACT);
    expect_reject("pair(\"alice\", y).", DLX89_EFACT);
    expect_reject("p(x, \"x\").", DLX89_EFACT);
    expect_reject("\xE7\xA5\x96\xE5\x85\x88(\xE7\x94\xB2).", DLX89_EFACT);
}

static void test_rule_safety(void)
{
    expect_ok("p(x) :- q(x).");
    expect_ok("p(x) :- q(x, y).");
    expect_ok("p(x, y) :- q(y, x).");
    expect_ok("p(x) :- q(x), r(y).");
    expect_ok("p() :- q().");
    expect_ok("p(\"fixed\") :- q(y).");
    expect_ok("p(42) :- ready().");

    expect_reject("p(x) :- q().", DLX89_EUNSAFE);
    expect_reject("p(x) :- q(y).", DLX89_EUNSAFE);
    expect_reject("p(x, y) :- q(x).", DLX89_EUNSAFE);
    expect_reject("p(x, y, z) :- q(x, y).", DLX89_EUNSAFE);
}

static void test_identity(void)
{
    dlx89_program *p;
    dlx89_error e;
    const dlx89_clause *c;

    p = NULL;
    e.status = DLX89_OK;
    T_STATUS(
        dlx89_parse(&p, "p(p) :- q(p).", strlen("p(p) :- q(p)."), NULL, &e),
        DLX89_OK);
    if (p == NULL)
    {
        return;
    }
    T_EQ_SIZE(dlx89_program_clause_count(p), 1);
    c = dlx89_program_clause_at(p, 0);
    T_ASSERT(c != NULL);
    if (c == NULL)
    {
        dlx89_program_destroy(p);
        return;
    }
    T_ASSERT(c->is_rule == 1);
    T_EQ_STR(c->head.predicate, "p");
    T_EQ_SIZE(c->head.arity, 1);
    T_ASSERT(c->head.terms[0].kind == DLX89_TERM_VARIABLE);
    T_EQ_STR(c->head.terms[0].name, "p");
    T_EQ_SIZE(c->body_count, 1);
    T_EQ_STR(c->body[0].predicate, "q");
    T_ASSERT(c->body[0].terms[0].kind == DLX89_TERM_VARIABLE);
    T_EQ_STR(c->body[0].terms[0].name, "p");
    T_ASSERT(dlx89_program_clause_at(p, 1) == NULL);
    dlx89_program_destroy(p);
}

static void test_arity_identity(void)
{
    dlx89_program *p;
    dlx89_error e;
    const dlx89_clause *c;

    p = NULL;
    e.status = DLX89_OK;
    {
        const char *src =
            "p().\np(\"x\").\np(\"x\", \"y\").\nr(x) :- p(), p(x), p(x, x).\n";
        T_STATUS(dlx89_parse(&p, src, strlen(src), NULL, &e), DLX89_OK);
    }
    if (p == NULL)
    {
        return;
    }
    T_EQ_SIZE(dlx89_program_clause_count(p), 4);
    c = dlx89_program_clause_at(p, 0);
    T_EQ_STR(c->head.predicate, "p");
    T_EQ_SIZE(c->head.arity, 0);
    c = dlx89_program_clause_at(p, 1);
    T_EQ_STR(c->head.predicate, "p");
    T_EQ_SIZE(c->head.arity, 1);
    c = dlx89_program_clause_at(p, 2);
    T_EQ_STR(c->head.predicate, "p");
    T_EQ_SIZE(c->head.arity, 2);
    c = dlx89_program_clause_at(p, 3);
    T_EQ_STR(c->head.predicate, "r");
    T_EQ_SIZE(c->head.arity, 1);
    T_EQ_SIZE(c->body_count, 3);
    T_EQ_SIZE(c->body[0].arity, 0);
    T_EQ_SIZE(c->body[1].arity, 1);
    T_EQ_SIZE(c->body[2].arity, 2);
    dlx89_program_destroy(p);
}

static void test_integer_view(void)
{
    dlx89_program *p;
    dlx89_error e;
    const dlx89_clause *c;

    p = NULL;
    e.status = DLX89_OK;
    T_STATUS(dlx89_parse(&p, "n(-42).", strlen("n(-42)."), NULL, &e), DLX89_OK);
    if (p == NULL)
    {
        return;
    }
    c = dlx89_program_clause_at(p, 0);
    T_ASSERT(c->head.terms[0].kind == DLX89_TERM_INTEGER);
    T_ASSERT(c->head.terms[0].integer.negative == 1);
    T_EQ_SIZE(c->head.terms[0].integer.len, 2);
    T_ASSERT(memcmp(c->head.terms[0].integer.digits, "42", 2) == 0);
    dlx89_program_destroy(p);
}

int main(void)
{
    test_documents();
    test_atoms_syntax();
    test_syntax_rejections();
    test_fact_groundness();
    test_rule_safety();
    test_identity();
    test_arity_identity();
    test_integer_view();
    return dlx89_test_summary();
}
