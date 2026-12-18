/* test_roundtrip.c - Tier 11: canonical write is parseable and idempotent. */

#include <string.h>

#include <dlx89.h>

#include "dlx89_test.h"

struct out_buf
{
    unsigned char bytes[4096];
    size_t len;
};

static int sink_write(void *ctx, const unsigned char *bytes, size_t len)
{
    struct out_buf *o;

    o = (struct out_buf *)ctx;
    if (o->len + len > sizeof(o->bytes))
    {
        return 1;
    }
    memcpy(o->bytes + o->len, bytes, len);
    o->len = o->len + len;
    return 0;
}

static size_t render(const dlx89_program *p, unsigned char *buf, size_t cap)
{
    struct out_buf o;
    dlx89_sink sink;

    (void)cap;
    o.len = 0;
    sink.write = sink_write;
    sink.ctx = &o;
    T_STATUS(dlx89_write(p, &sink, NULL), DLX89_OK);
    memcpy(buf, o.bytes, o.len);
    return o.len;
}

static void check_roundtrip(const char *src)
{
    dlx89_program *p1;
    dlx89_program *p2;
    dlx89_error e;
    dlx89_status st;
    unsigned char t1[4096];
    unsigned char t2[4096];
    size_t n1;
    size_t n2;

    p1 = NULL;
    e.status = DLX89_OK;
    st = dlx89_parse(&p1, src, strlen(src), NULL, &e);
    T_STATUS(st, DLX89_OK);
    if (st != DLX89_OK)
    {
        return;
    }
    n1 = render(p1, t1, sizeof(t1));
    p2 = NULL;
    st = dlx89_parse(&p2, t1, n1, NULL, &e);
    T_STATUS(st, DLX89_OK);
    if (st != DLX89_OK)
    {
        dlx89_program_destroy(p1);
        return;
    }
    n2 = render(p2, t2, sizeof(t2));
    T_EQ_SIZE(n1, n2);
    T_ASSERT(memcmp(t1, t2, n1) == 0);
    dlx89_program_destroy(p1);
    dlx89_program_destroy(p2);
}

static void test_corpus(void)
{
    check_roundtrip("");
    check_roundtrip("ready().\n");
    check_roundtrip("parent(\"alice\", \"bob\").\n");
    check_roundtrip("ancestor(x, y) :- parent(x, y).\n");
    check_roundtrip("ancestor(x, z) :- parent(x, y), ancestor(y, z).\n");
    check_roundtrip("loop(x) :- edge(x, x).\n");
    check_roundtrip("edge(edge, edge) :- edge_source(edge).\n");
    check_roundtrip("red(red) :- color(red, \"red\").\n");
    check_roundtrip("p(x) :- p(), p(x, x).\n");
    check_roundtrip("same(a, \xD0\xB0) :- pair(a, \xD0\xB0).\n");
    check_roundtrip("zero(0).\npositive(42).\nnegative(-42).\n");
    check_roundtrip("huge(999999999999999999999999999999999999999999).\n");
    check_roundtrip("\xE7\xA5\x96\xE5\x85\x88(\xE7\x94\xB2, \xE4\xB8\x99) :- "
                    "\xE8\xA6\xAA(\xE7\x94\xB2, \xE4\xB9\x99), "
                    "\xE7\xA5\x96\xE5\x85\x88(\xE4\xB9\x99, \xE4\xB8\x99).\n");
    check_roundtrip("text(\"#\").\ntext(\"/* */\").\n");
}

int main(void)
{
    test_corpus();
    return dlx89_test_summary();
}
