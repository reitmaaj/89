/* conformance_grapheme.c - run the Unicode 17.0.0 GraphemeBreakTest.txt suite
   against libunicode89 extended grapheme cluster boundaries. Usage:
     conformance_grapheme <path/to/GraphemeBreakTest.txt>
   Every row is checked four ways: boundary predicate, forward traversal,
   backward traversal, and the prev(next(p)) == p inverse relation.
   Exit 0 when all rows pass, nonzero otherwise. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "unicode89.h"
#include <unicode89/grapheme.h>

#include "conformance_parse.h"

#define MAX_TOK 1024
#define MAX_CP 512
#define MAX_BYTES 4096

static unsigned char data[MAX_BYTES];
static size_t starts[MAX_CP];
static int brk[MAX_CP];
static char *toks[MAX_TOK];
static size_t bounds[MAX_CP + 2];

static int is_div(const char *t)
{
    return strcmp(t, "\xC3\xB7") == 0;
}

static int is_mul(const char *t)
{
    return strcmp(t, "\xC3\x97") == 0;
}

/* Returns 1 on pass, 0 on mismatch, -1 for malformed data, 2 for blank/comment. */
static int check_line(const char *line)
{
    char buf[8192];
    char *cursor;
    char *tok;
    size_t ntok;
    size_t ncps;
    size_t nbytes;
    size_t nb;
    size_t i;
    size_t j;
    size_t p;
    size_t q;
    size_t k;
    int pass;
    unicode89_cp cp;
    int len;
    unsigned char encoded[4];

    size_t line_len;

    line_len = strlen(line);
    if (line_len >= sizeof buf)
    {
        return -1;
    }
    memcpy(buf, line, line_len + 1);
    tok = strchr(buf, '#');
    if (tok != NULL)
    {
        *tok = 0;
    }
    ntok = 0;
    cursor = buf;
    while ((tok = conformance_next_word(&cursor)) != NULL)
    {
        if (ntok == MAX_TOK)
        {
            return -1;
        }
        toks[ntok] = tok;
        ntok = ntok + 1;
    }
    if (ntok == 0)
    {
        return 2;
    }
    if (ntok < 3 || ntok % 2 == 0 || !is_div(toks[ntok - 1]))
    {
        return -1;
    }
    ncps = 0;
    nbytes = 0;
    for (i = 0; i + 1 < ntok; i = i + 2)
    {
        const char *m;
        const char *h;

        m = toks[i];
        h = toks[i + 1];
        if (!is_div(m) && !is_mul(m))
        {
            return -1;
        }
        if (ncps >= MAX_CP)
        {
            return -1;
        }
        if (!conformance_scalar(h, &cp))
        {
            return -1;
        }
        starts[ncps] = nbytes;
        brk[ncps] = is_div(m);
        len = unicode89_utf8_encode(cp, encoded);
        if (len <= 0 || (size_t)len > MAX_BYTES - nbytes)
        {
            return -1;
        }
        memcpy(data + nbytes, encoded, (size_t)len);
        nbytes = nbytes + (size_t)len;
        ncps = ncps + 1;
    }
    if (brk[0] != 1)
    {
        return -1;
    }

    nb = 0;
    bounds[nb] = 0;
    nb = nb + 1;
    for (i = 1; i < ncps; i++)
    {
        if (brk[i])
        {
            bounds[nb] = starts[i];
            nb = nb + 1;
        }
    }
    bounds[nb] = nbytes;
    nb = nb + 1;

    pass = 1;
    for (i = 0; i < nb; i++)
    {
        if (!unicode89_grapheme_boundary(data, nbytes, bounds[i]))
        {
            pass = 0;
        }
    }
    for (i = 1; i < ncps; i++)
    {
        if (brk[i])
        {
            continue;
        }
        if (unicode89_grapheme_boundary(data, nbytes, starts[i]))
        {
            pass = 0;
        }
    }
    for (i = 0; i < nbytes; i++)
    {
        int at_start;

        at_start = 0;
        for (j = 0; j < ncps; j++)
        {
            if (starts[j] == i)
            {
                at_start = 1;
            }
        }
        if (!at_start)
        {
            if (unicode89_grapheme_boundary(data, nbytes, i))
            {
                pass = 0;
            }
        }
    }

    p = 0;
    k = 0;
    while (p < nbytes)
    {
        q = unicode89_grapheme_next(data, nbytes, p);
        if (q <= p || q > nbytes)
        {
            pass = 0;
            break;
        }
        if (k + 1 >= nb || bounds[k + 1] != q)
        {
            pass = 0;
            break;
        }
        p = q;
        k = k + 1;
    }
    if (p != nbytes || k != nb - 1)
    {
        pass = 0;
    }

    p = nbytes;
    k = nb - 1;
    while (p > 0)
    {
        q = unicode89_grapheme_prev(data, nbytes, p);
        if (q >= p)
        {
            pass = 0;
            break;
        }
        if (k == 0 || bounds[k - 1] != q)
        {
            pass = 0;
            break;
        }
        p = q;
        k = k - 1;
    }
    if (p != 0 || k != 0)
    {
        pass = 0;
    }

    for (i = 1; i < nb; i++)
    {
        if (unicode89_grapheme_prev(data, nbytes, bounds[i]) != bounds[i - 1])
        {
            pass = 0;
        }
    }
    return pass;
}

int main(int argc, char **argv)
{
    FILE *fh;
    char line[65536];
    long line_no;
    long total;
    long failed;
    long skipped;
    int r;

    if (argc < 2)
    {
        fprintf(stderr, "usage: %s GraphemeBreakTest.txt\n", argv[0]);
        return 2;
    }
    fh = fopen(argv[1], "r");
    if (fh == NULL)
    {
        fprintf(stderr, "cannot open %s\n", argv[1]);
        return 2;
    }
    total = 0;
    failed = 0;
    skipped = 0;
    line_no = 0;
    while (fgets(line, sizeof line, fh) != NULL)
    {
        line_no = line_no + 1;
        if (strchr(line, '\n') == NULL && !feof(fh))
        {
            fprintf(stderr, "line %ld: row too long\n", line_no);
            fclose(fh);
            return 2;
        }
        if (line[0] == '#')
        {
            continue;
        }
        if (strncmp(line, "@", 1) == 0)
        {
            continue;
        }
        r = check_line(line);
        if (r == 2)
        {
            skipped = skipped + 1;
            continue;
        }
        total = total + 1;
        if (r <= 0)
        {
            failed = failed + 1;
            if (failed <= 20)
            {
                fprintf(stderr, "FAIL line %ld\n", line_no);
            }
        }
    }
    if (ferror(fh))
    {
        fclose(fh);
        return 2;
    }
    fclose(fh);
    printf("GraphemeBreakTest: %ld rows, %ld failed, %ld skipped\n", total,
           failed, skipped);
    if (failed != 0)
    {
        return 1;
    }
    return 0;
}
