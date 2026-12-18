/* conformance_norm.c - run the Unicode 17.0.0 NormalizationTest.txt suite
   against libunicode89 unicode89_normalize and report every mismatch. Usage:
     conformance_norm <path/to/NormalizationTest.txt>
   Exit 0 when all rows pass, nonzero otherwise. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "unicode89.h"
#include <unicode89/normalize.h>

#include "conformance_parse.h"

#define MAXLEN 4096

static unsigned char cbuf[5][MAXLEN];
static size_t clen[5];
static unicode89_cp work[16384];

/* Parse one ';'-delimited field of hex scalars into cbuf[col]. Returns 0 on
   success. */
static int parse_col(char *field, int col)
{
    char *cursor;
    const char *token;
    unsigned char encoded[4];
    unicode89_cp cp;

    clen[col] = 0;
    cursor = field;
    while ((token = conformance_next_word(&cursor)) != NULL)
    {
        int n;

        if (!conformance_scalar(token, &cp))
        {
            return 1;
        }
        n = unicode89_utf8_encode(cp, encoded);
        if (n <= 0 || (size_t)n > MAXLEN - clen[col])
        {
            return 1;
        }
        memcpy(cbuf[col] + clen[col], encoded, (size_t)n);
        clen[col] = clen[col] + (size_t)n;
    }
    return 0;
}

/* NormalizationTest rows have five fields, each followed by a semicolon.
 * Preserve empty fields and never inspect past the five-element array. */
static int split_columns(char *line, char **cols)
{
    int i;
    char *end;

    for (i = 0; i < 5; i++)
    {
        cols[i] = line;
        end = strchr(line, ';');
        if (end == NULL)
        {
            return 0;
        }
        *end = '\0';
        line = end + 1;
    }
    return line[strspn(line, " \t\r\n")] == '\0';
}

static int expect_col(int mode, const unsigned char *s, size_t n, int col)
{
    unsigned char dst[8192];
    int r;
    size_t want;

    r = unicode89_normalize_ex(mode, s, n, dst, sizeof dst, work, 16384);
    if (r < 0)
    {
        return 0;
    }
    want = clen[col];
    if ((size_t)r != want)
    {
        return 0;
    }
    if (memcmp(dst, cbuf[col], want) != 0)
    {
        return 0;
    }
    return 1;
}

int main(int argc, char **argv)
{
    FILE *fh;
    char line[65536];
    char *cols[5];
    char *p;
    long line_no;
    long total;
    long failed;
    int ci;
    int pass;
    int any;

    if (argc < 2)
    {
        fprintf(stderr, "usage: %s NormalizationTest.txt\n", argv[0]);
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
        if (strncmp(line, "@Part", 5) == 0)
        {
            continue;
        }
        if (strncmp(line, "@Test", 5) == 0)
        {
            continue;
        }
        p = strchr(line, '#');
        if (p != NULL)
        {
            *p = 0;
        }
        any = 0;
        for (p = line; *p != 0; p = p + 1)
        {
            if (*p != ' ' && *p != '\t' && *p != '\r' && *p != '\n')
            {
                any = 1;
                break;
            }
        }
        if (!any)
        {
            continue;
        }
        if (!split_columns(line, cols))
        {
            fprintf(stderr, "line %ld: expected 5 columns\n", line_no);
            failed = failed + 1;
            continue;
        }
        total = total + 1;
        pass = 1;
        for (ci = 0; ci < 5; ci = ci + 1)
        {
            if (parse_col(cols[ci], ci) != 0)
            {
                pass = 0;
            }
        }
        if (!pass)
        {
            fprintf(stderr, "line %ld: invalid or oversized scalar field\n", line_no);
            failed = failed + 1;
            continue;
        }
        /* canonical identities over the five columns. */
        if (!expect_col(0, cbuf[0], clen[0], 1))
        {
            pass = 0;
        }
        if (!expect_col(0, cbuf[2], clen[2], 1))
        {
            pass = 0;
        }
        if (!expect_col(0, cbuf[1], clen[1], 1))
        {
            pass = 0;
        }
        if (!expect_col(0, cbuf[3], clen[3], 3))
        {
            pass = 0;
        }
        if (!expect_col(0, cbuf[4], clen[4], 3))
        {
            pass = 0;
        }
        if (!expect_col(1, cbuf[0], clen[0], 2))
        {
            pass = 0;
        }
        if (!expect_col(1, cbuf[1], clen[1], 2))
        {
            pass = 0;
        }
        if (!expect_col(1, cbuf[2], clen[2], 2))
        {
            pass = 0;
        }
        if (!expect_col(1, cbuf[3], clen[3], 4))
        {
            pass = 0;
        }
        if (!expect_col(1, cbuf[4], clen[4], 4))
        {
            pass = 0;
        }
        if (!expect_col(2, cbuf[0], clen[0], 3))
        {
            pass = 0;
        }
        if (!expect_col(2, cbuf[1], clen[1], 3))
        {
            pass = 0;
        }
        if (!expect_col(2, cbuf[2], clen[2], 3))
        {
            pass = 0;
        }
        if (!expect_col(2, cbuf[3], clen[3], 3))
        {
            pass = 0;
        }
        if (!expect_col(2, cbuf[4], clen[4], 3))
        {
            pass = 0;
        }
        if (!expect_col(3, cbuf[0], clen[0], 4))
        {
            pass = 0;
        }
        if (!expect_col(3, cbuf[1], clen[1], 4))
        {
            pass = 0;
        }
        if (!expect_col(3, cbuf[2], clen[2], 4))
        {
            pass = 0;
        }
        if (!expect_col(3, cbuf[3], clen[3], 4))
        {
            pass = 0;
        }
        if (!expect_col(3, cbuf[4], clen[4], 4))
        {
            pass = 0;
        }
        if (!pass)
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
    printf("NormalizationTest: %ld rows, %ld failed\n", total, failed);
    if (failed != 0)
    {
        return 1;
    }
    return 0;
}
