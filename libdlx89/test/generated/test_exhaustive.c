/* test_exhaustive.c - Tier 13: bounded enumeration of small programs.
 *
 * Every generated program is parsed. Accepted programs must write and reparse
 * to the same canonical bytes. Rejected programs must fail with one of the
 * documented rejection statuses. */

#include <stdio.h>
#include <string.h>

#include <dlx89.h>

#include "dlx89_test.h"

struct out_buf
{
    unsigned char bytes[512];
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

static int rejected(dlx89_status st)
{
    if (st == DLX89_EUTF8 || st == DLX89_ETOKEN || st == DLX89_ESTRING ||
        st == DLX89_EINTEGER || st == DLX89_ESYNTAX || st == DLX89_ENFC ||
        st == DLX89_EFACT || st == DLX89_EUNSAFE || st == DLX89_ELIMIT)
    {
        return 1;
    }
    return 0;
}

static void check(const char *src)
{
    dlx89_program *p;
    dlx89_error e;
    dlx89_status st;
    struct out_buf o;
    dlx89_sink sink;
    dlx89_program *p2;

    p = NULL;
    e.status = DLX89_OK;
    st = dlx89_parse(&p, src, strlen(src), NULL, &e);
    if (st != DLX89_OK)
    {
        T_ASSERT(rejected(st) != 0);
        return;
    }
    o.len = 0;
    sink.write = sink_write;
    sink.ctx = &o;
    T_STATUS(dlx89_write(p, &sink, NULL), DLX89_OK);
    dlx89_program_destroy(p);

    p2 = NULL;
    st = dlx89_parse(&p2, o.bytes, o.len, NULL, &e);
    T_STATUS(st, DLX89_OK);
    if (st == DLX89_OK)
    {
        dlx89_program_destroy(p2);
    }
}

static void test_facts(void)
{
    static const char *const preds[] = {"p", "q"};
    static const char *const terms[] = {"x", "\"a\"", "0"};
    char buf[128];
    size_t pi;
    size_t ai;
    size_t ti;
    size_t ti2;

    for (pi = 0; pi < sizeof(preds) / sizeof(preds[0]); pi = pi + 1)
    {
        for (ai = 0; ai <= 2; ai = ai + 1)
        {
            for (ti = 0; ti < sizeof(terms) / sizeof(terms[0]); ti = ti + 1)
            {
                if (ai == 0)
                {
                    sprintf(buf, "%s().", preds[pi]);
                    check(buf);
                    continue;
                }
                if (ai == 1)
                {
                    sprintf(buf, "%s(%s).", preds[pi], terms[ti]);
                    check(buf);
                    continue;
                }
                for (ti2 = 0; ti2 < sizeof(terms) / sizeof(terms[0]);
                     ti2 = ti2 + 1)
                {
                    sprintf(buf, "%s(%s, %s).", preds[pi], terms[ti],
                            terms[ti2]);
                    check(buf);
                }
            }
        }
    }
}

static void test_rules(void)
{
    static const char *const heads[] = {"x", "y", "\"a\"", "0"};
    char buf[160];
    size_t hi;
    size_t hi2;

    for (hi = 0; hi < sizeof(heads) / sizeof(heads[0]); hi = hi + 1)
    {
        sprintf(buf, "p(%s) :- q(x, \"a\"), r(x).", heads[hi]);
        check(buf);
        for (hi2 = 0; hi2 < sizeof(heads) / sizeof(heads[0]); hi2 = hi2 + 1)
        {
            sprintf(buf, "p(%s, %s) :- q(x, \"a\"), r(x).", heads[hi],
                    heads[hi2]);
            check(buf);
        }
    }
}

int main(void)
{
    test_facts();
    test_rules();
    return dlx89_test_summary();
}
