/* test_writer.c - Tier 10: canonical serialization. */

#include <string.h>

#include <dlx89.h>

#include "dlx89_test.h"

struct out_buf
{
    unsigned char bytes[1024];
    size_t len;
    int fail;
};

static int sink_write(void *ctx, const unsigned char *bytes, size_t len)
{
    struct out_buf *o;

    o = (struct out_buf *)ctx;
    if (o->fail != 0)
    {
        return 1;
    }
    if (o->len + len > sizeof(o->bytes))
    {
        return 1;
    }
    memcpy(o->bytes + o->len, bytes, len);
    o->len = o->len + len;
    return 0;
}

static void expect_write(const char *src, const char *want)
{
    dlx89_program *p;
    dlx89_error e;
    dlx89_status st;
    struct out_buf o;
    dlx89_sink sink;
    size_t want_len;

    p = NULL;
    e.status = DLX89_OK;
    st = dlx89_parse(&p, src, strlen(src), NULL, &e);
    T_STATUS(st, DLX89_OK);
    if (st != DLX89_OK)
    {
        return;
    }
    memset(&o, 0, sizeof(o));
    sink.write = sink_write;
    sink.ctx = &o;
    st = dlx89_write(p, &sink, &e);
    T_STATUS(st, DLX89_OK);
    want_len = strlen(want);
    T_EQ_SIZE(o.len, want_len);
    T_ASSERT(memcmp(o.bytes, want, want_len) == 0);
    dlx89_program_destroy(p);
}

static void test_facts(void)
{
    expect_write("ready().", "ready().\n");
    expect_write("p().\nq().\n", "p().\nq().\n");
    expect_write("p(  \"x\"  ).", "p(\"x\").\n");
    expect_write("p(\"\\u{78}\").", "p(\"x\").\n");
    expect_write("n(-42).", "n(-42).\n");
    expect_write("n(0).", "n(0).\n");
}

static void test_rules(void)
{
    expect_write("p(x) :- q(x).", "p(x) :- q(x).\n");
    expect_write("p(x,y) :- q(x), r(y), s(x,y).",
                 "p(x, y) :- q(x), r(y), s(x, y).\n");
    expect_write("p() :- q().", "p() :- q().\n");
    expect_write("p(\"fixed\") :- q(y).", "p(\"fixed\") :- q(y).\n");
}

static void test_strings(void)
{
    expect_write("p(\"a\\\"b\").", "p(\"a\\\"b\").\n");
    expect_write("p(\"a\\\\b\").", "p(\"a\\\\b\").\n");
    expect_write("p(\"a\\nb\").", "p(\"a\\nb\").\n");
    expect_write("p(\"a\\tb\").", "p(\"a\\tb\").\n");
    expect_write("p(\"a\\rb\").", "p(\"a\\rb\").\n");
    expect_write("p(\"\\u{1f}\").", "p(\"\\u{1f}\").\n");
    expect_write("p(\"\\u{7f}\").", "p(\"\\u{7f}\").\n");
    expect_write("p(\"\\u{80}\").", "p(\"\\u{80}\").\n");
    expect_write("p(\"caf\\u{e9}\").", "p(\"caf\xC3\xA9\").\n");
}

static void test_unicode_identifiers(void)
{
    expect_write("\xE7\xA5\x96\xE5\x85\x88(\xE7\x94\xB2) :- "
                 "\xE8\xA6\xAA(\xE7\x94\xB2).",
                 "\xE7\xA5\x96\xE5\x85\x88(\xE7\x94\xB2) :- "
                 "\xE8\xA6\xAA(\xE7\x94\xB2).\n");
}

static void expect_write_clause(const char *src, size_t index, const char *want)
{
    dlx89_program *p;
    dlx89_error e;
    dlx89_status st;
    const dlx89_clause *clause;
    struct out_buf o;
    dlx89_sink sink;
    size_t want_len;

    p = NULL;
    e.status = DLX89_OK;
    st = dlx89_parse(&p, src, strlen(src), NULL, &e);
    T_STATUS(st, DLX89_OK);
    if (st != DLX89_OK)
    {
        return;
    }
    clause = dlx89_program_clause_at(p, index);
    T_ASSERT(clause != NULL);
    if (clause == NULL)
    {
        dlx89_program_destroy(p);
        return;
    }
    memset(&o, 0, sizeof(o));
    sink.write = sink_write;
    sink.ctx = &o;
    st = dlx89_write_clause(clause, &sink, &e);
    T_STATUS(st, DLX89_OK);
    want_len = strlen(want);
    T_EQ_SIZE(o.len, want_len);
    T_ASSERT(memcmp(o.bytes, want, want_len) == 0);
    dlx89_program_destroy(p);
}

static void test_single_clause(void)
{
    expect_write_clause("p(\"x\").", 0, "p(\"x\").\n");
    expect_write_clause("p(x) :- q(x), r(x).", 0, "p(x) :- q(x), r(x).\n");
    expect_write_clause("a().\nb().\nc().\n", 1, "b().\n");
}

static void test_errors(void)
{
    dlx89_program *p;
    const dlx89_clause *clause;
    dlx89_error e;
    dlx89_status st;
    struct out_buf o;
    dlx89_sink sink;

    e.status = DLX89_OK;
    st = dlx89_write(NULL, NULL, &e);
    T_STATUS(st, DLX89_EINVAL);

    st = dlx89_write_clause(NULL, NULL, &e);
    T_STATUS(st, DLX89_EINVAL);

    p = NULL;
    st = dlx89_parse(&p, "p(\"x\").", strlen("p(\"x\")."), NULL, &e);
    T_STATUS(st, DLX89_OK);
    if (p == NULL)
    {
        return;
    }
    clause = dlx89_program_clause_at(p, 0);
    T_ASSERT(clause != NULL);
    if (clause == NULL)
    {
        dlx89_program_destroy(p);
        return;
    }
    sink.write = NULL;
    sink.ctx = NULL;
    st = dlx89_write(p, &sink, &e);
    T_STATUS(st, DLX89_EINVAL);

    st = dlx89_write(p, NULL, &e);
    T_STATUS(st, DLX89_EINVAL);
    T_STATUS(dlx89_write_clause(clause, NULL, &e), DLX89_EINVAL);
    T_STATUS(dlx89_write_clause(clause, &sink, &e), DLX89_EINVAL);

    memset(&o, 0, sizeof(o));
    o.fail = 1;
    sink.write = sink_write;
    sink.ctx = &o;
    st = dlx89_write(p, &sink, &e);
    T_STATUS(st, DLX89_EIO);
    T_STATUS(dlx89_write_clause(clause, &sink, &e), DLX89_EIO);
    dlx89_program_destroy(p);
}

int main(void)
{
    test_facts();
    test_rules();
    test_strings();
    test_unicode_identifiers();
    test_single_clause();
    test_errors();
    return dlx89_test_summary();
}
