#ifndef UNICODE89_CONFORMANCE_PARSE_H
#define UNICODE89_CONFORMANCE_PARSE_H

#include <string.h>

#include "unicode89.h"

/* In-place whitespace tokenizer with explicit caller-owned state. */
static char *conformance_next_word(char **cursor)
{
    char *start;
    char *end;

    start = *cursor + strspn(*cursor, " \t\r\n");
    if (*start == '\0')
    {
        *cursor = start;
        return NULL;
    }
    end = start + strcspn(start, " \t\r\n");
    if (*end != '\0')
    {
        *end = '\0';
        end = end + 1;
    }
    *cursor = end;
    return start;
}

/* Parse one complete hexadecimal Unicode scalar, with bounded arithmetic.
 * No prefix, sign, trailing junk, surrogate or out-of-range value is valid. */
static int conformance_scalar(const char *token, unicode89_cp *out)
{
    unicode89_cp value;
    unicode89_cp digit;
    const char *p;

    if (token == NULL || out == NULL || *token == '\0')
    {
        return 0;
    }
    value = 0;
    for (p = token; *p != '\0'; p = p + 1)
    {
        if (*p >= '0' && *p <= '9')
        {
            digit = (unicode89_cp)(*p - '0');
        }
        else if (*p >= 'A' && *p <= 'F')
        {
            digit = (unicode89_cp)(*p - 'A' + 10);
        }
        else if (*p >= 'a' && *p <= 'f')
        {
            digit = (unicode89_cp)(*p - 'a' + 10);
        }
        else
        {
            return 0;
        }
        if (value > (0x10FFFFUL - digit) / 16UL)
        {
            return 0;
        }
        value = value * (unicode89_cp)16 + digit;
    }
    if (!unicode89_is_scalar(value))
    {
        return 0;
    }
    *out = value;
    return 1;
}

#endif
