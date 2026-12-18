/* fuzz_parse.c - deterministic random-byte smoke for the whole reader.
 *
 * Every input either fails cleanly or parses; a parsed program must write and
 * reparse (the round-trip invariant). Run under ASan/UBSan by the sanitizer
 * suite.
 */

#include <string.h>

#include <dlx89.h>

#include "dlx89_test.h"

#define FUZZ_BYTES 96
#define FUZZ_ITERS 20000

static unsigned int rng_state = 0x12345678u;

static unsigned int next_rand(void)
{
    rng_state = rng_state * 1103515245u + 12345u;
    return (rng_state >> 16) & 0x7fffu;
}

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

static void one_case(size_t len)
{
    unsigned char data[FUZZ_BYTES];
    dlx89_program *p;
    dlx89_error e;
    dlx89_status st;
    size_t i;
    struct out_buf o;
    dlx89_sink sink;

    for (i = 0; i < len; i = i + 1)
    {
        data[i] = (unsigned char)(next_rand() & 0xff);
    }
    p = NULL;
    e.status = DLX89_OK;
    st = dlx89_parse(&p, data, len, NULL, &e);
    if (st != DLX89_OK)
    {
        T_ASSERT(p == NULL);
        return;
    }
    o.len = 0;
    sink.write = sink_write;
    sink.ctx = &o;
    st = dlx89_write(p, &sink, NULL);
    T_STATUS(st, DLX89_OK);
    dlx89_program_destroy(p);
    if (st != DLX89_OK)
    {
        return;
    }
    p = NULL;
    st = dlx89_parse(&p, o.bytes, o.len, NULL, &e);
    T_STATUS(st, DLX89_OK);
    if (st == DLX89_OK)
    {
        dlx89_program_destroy(p);
    }
}

static void mutate_seed(const char *seed)
{
    unsigned char data[FUZZ_BYTES];
    size_t base;
    size_t i;
    size_t flips;
    dlx89_program *p;
    dlx89_error e;
    dlx89_status st;

    base = strlen(seed);
    if (base > FUZZ_BYTES)
    {
        base = FUZZ_BYTES;
    }
    memcpy(data, seed, base);
    flips = (size_t)(next_rand() % 4);
    for (i = 0; i < flips; i = i + 1)
    {
        size_t at;

        at = (size_t)(next_rand() % base);
        data[at] = (unsigned char)(next_rand() & 0xff);
    }
    p = NULL;
    e.status = DLX89_OK;
    st = dlx89_parse(&p, data, base, NULL, &e);
    if (st == DLX89_OK)
    {
        dlx89_program_destroy(p);
    }
}

static const char *const seeds[] = {
    "p(x) :- q(x).\n",
    "parent(\"alice\", \"bob\").\n",
    "ancestor(x, z) :- parent(x, y), ancestor(y, z).\n",
    "n(-42, 0, 99999999999999999999).\n",
    ("\xE7\xA5\x96\xE5\x85\x88(\xE7\x94\xB2) :- "
     "\xE8\xA6\xAA(\xE7\x94\xB2, \xE4\xB9\x99).\n"),
    "text(\"a\\n\\u{61}\\n\").\n"};

int main(void)
{
    size_t iter;
    size_t len;
    size_t s;

    for (iter = 0; iter < FUZZ_ITERS; iter = iter + 1)
    {
        len = (size_t)(next_rand() % (FUZZ_BYTES + 1));
        one_case(len);
    }
    for (iter = 0; iter < FUZZ_ITERS; iter = iter + 1)
    {
        s = (size_t)(next_rand() % (sizeof(seeds) / sizeof(seeds[0])));
        mutate_seed(seeds[s]);
    }
    return dlx89_test_summary();
}
