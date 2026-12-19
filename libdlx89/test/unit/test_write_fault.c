/* test_write_fault.c - a sink failure at any write aborts with DLX89_EIO. */

#include <string.h>

#include <dlx89.h>

#include "dlx89_test.h"

struct fail_sink
{
    size_t calls;
    size_t fail_at;
};

static int fs_write(void *ctx, const unsigned char *bytes, size_t len)
{
    struct fail_sink *f;

    (void)bytes;
    (void)len;
    f = (struct fail_sink *)ctx;
    f->calls = f->calls + 1;
    if (f->fail_at != 0)
    {
        if (f->calls == f->fail_at)
        {
            return 1;
        }
    }
    return 0;
}

static void check_case(const char *src)
{
    dlx89_program *p;
    dlx89_error e;
    dlx89_status st;
    struct fail_sink f;
    dlx89_sink sink;
    size_t total;
    size_t i;

    p = NULL;
    e.status = DLX89_OK;
    st = dlx89_parse(&p, src, strlen(src), NULL, &e);
    T_STATUS(st, DLX89_OK);
    if (st != DLX89_OK)
    {
        return;
    }

    f.calls = 0;
    f.fail_at = 0;
    sink.write = fs_write;
    sink.ctx = &f;
    T_STATUS(dlx89_write(p, &sink, NULL), DLX89_OK);
    total = f.calls;
    T_ASSERT(total > 0);

    for (i = 1; i <= total; i = i + 1)
    {
        f.calls = 0;
        f.fail_at = i;
        T_STATUS(dlx89_write(p, &sink, NULL), DLX89_EIO);
    }
    dlx89_program_destroy(p);
}

int main(void)
{
    check_case("ready().");
    check_case("p(x, \"a\\nb\", -42) :- q(x), r(\"caf\\u{e9}\").");
    check_case("\xE7\xA5\x96\xE5\x85\x88(\xE7\x94\xB2, \xE4\xB8\x99) :- "
               "\xE8\xA6\xAA(\xE7\x94\xB2, \xE4\xB9\x99), "
               "\xE7\xA5\x96\xE5\x85\x88(\xE4\xB9\x99, \xE4\xB8\x99).");
    check_case("n(0).\nn(-42).\nn(999999999999999999999).\n");
    return dlx89_test_summary();
}
