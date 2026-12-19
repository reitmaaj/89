/* test_lexer.c - Tier 3: tokenization, payload decoding, and lexical errors. */

#include "dlx89.h"
#include <string.h>

#include <dlx89/lexer.h>

#include "dlx89_test.h"

static void expect_seq(const char *src, const dlx89_lexer_tok_kind *kinds,
                       size_t n)
{
    dlx89_lexer *lx;
    dlx89_lexer_token tok;
    dlx89_error err;
    dlx89_status st;
    size_t i;

    lx = NULL;
    st = dlx89_lexer_open(&lx, src, strlen(src), NULL, &err);
    T_STATUS(st, DLX89_OK);
    if (st != DLX89_OK)
    {
        return;
    }
    for (i = 0; i < n; i = i + 1)
    {
        st = dlx89_lexer_next(lx, &tok, &err);
        T_STATUS(st, DLX89_OK);
        if (st != DLX89_OK)
        {
            dlx89_lexer_close(lx);
            return;
        }
        T_ASSERT(tok.kind == kinds[i]);
    }
    st = dlx89_lexer_next(lx, &tok, &err);
    T_STATUS(st, DLX89_OK);
    T_ASSERT(tok.kind == DLX89_TOK_EOF);
    dlx89_lexer_close(lx);
}

static void expect_fail(const char *src, dlx89_status want)
{
    dlx89_lexer *lx;
    dlx89_lexer_token tok;
    dlx89_error err;
    dlx89_status st;
    int guard;

    lx = NULL;
    st = dlx89_lexer_open(&lx, src, strlen(src), NULL, &err);
    if (st != DLX89_OK)
    {
        T_STATUS(st, want);
        return;
    }
    guard = 0;
    st = DLX89_OK;
    while (st == DLX89_OK)
    {
        guard = guard + 1;
        if (guard > 32)
        {
            break;
        }
        st = dlx89_lexer_next(lx, &tok, &err);
        if (st != DLX89_OK)
        {
            break;
        }
        if (tok.kind == DLX89_TOK_EOF)
        {
            break;
        }
    }
    T_STATUS(st, want);
    dlx89_lexer_close(lx);
}

static void expect_ident(const char *src, const char *want)
{
    dlx89_lexer *lx;
    dlx89_lexer_token tok;
    dlx89_error err;
    dlx89_status st;
    const unsigned char *text;
    size_t len = 0;

    lx = NULL;
    st = dlx89_lexer_open(&lx, src, strlen(src), NULL, &err);
    T_STATUS(st, DLX89_OK);
    if (st != DLX89_OK)
    {
        return;
    }
    st = dlx89_lexer_next(lx, &tok, &err);
    T_STATUS(st, DLX89_OK);
    if (st != DLX89_OK)
    {
        dlx89_lexer_close(lx);
        return;
    }
    T_ASSERT(tok.kind == DLX89_TOK_IDENT);
    if (tok.kind != DLX89_TOK_IDENT)
    {
        dlx89_lexer_close(lx);
        return;
    }
    text = dlx89_lexer_text(lx, &tok, &len);
    T_EQ_SIZE(len, strlen(want));
    T_ASSERT(memcmp(text, want, len) == 0);
    dlx89_lexer_close(lx);
}

static void expect_integer(const char *src, int negative, const char *digits)
{
    dlx89_lexer *lx;
    dlx89_lexer_token tok;
    dlx89_error err;
    dlx89_status st;
    const unsigned char *text;
    size_t len = 0;

    lx = NULL;
    st = dlx89_lexer_open(&lx, src, strlen(src), NULL, &err);
    T_STATUS(st, DLX89_OK);
    if (st != DLX89_OK)
    {
        return;
    }
    st = dlx89_lexer_next(lx, &tok, &err);
    T_STATUS(st, DLX89_OK);
    if (st != DLX89_OK)
    {
        dlx89_lexer_close(lx);
        return;
    }
    T_ASSERT(tok.kind == DLX89_TOK_INTEGER);
    if (tok.kind != DLX89_TOK_INTEGER)
    {
        dlx89_lexer_close(lx);
        return;
    }
    T_ASSERT(tok.negative == negative);
    text = dlx89_lexer_text(lx, &tok, &len);
    T_EQ_SIZE(len, strlen(digits));
    T_ASSERT(memcmp(text, digits, len) == 0);
    dlx89_lexer_close(lx);
}

static void expect_string(const char *src, const unsigned char *want,
                          size_t want_len)
{
    dlx89_lexer *lx;
    dlx89_lexer_token tok;
    dlx89_error err;
    dlx89_status st;
    const unsigned char *text;
    size_t len = 0;

    lx = NULL;
    st = dlx89_lexer_open(&lx, src, strlen(src), NULL, &err);
    T_STATUS(st, DLX89_OK);
    if (st != DLX89_OK)
    {
        return;
    }
    st = dlx89_lexer_next(lx, &tok, &err);
    T_STATUS(st, DLX89_OK);
    if (st != DLX89_OK)
    {
        dlx89_lexer_close(lx);
        return;
    }
    T_ASSERT(tok.kind == DLX89_TOK_STRING);
    if (tok.kind != DLX89_TOK_STRING)
    {
        dlx89_lexer_close(lx);
        return;
    }
    text = dlx89_lexer_text(lx, &tok, &len);
    T_EQ_SIZE(len, want_len);
    T_ASSERT(memcmp(text, want, len) == 0);
    dlx89_lexer_close(lx);
}

static void test_punctuation(void)
{
    static const dlx89_lexer_tok_kind parens[] = {
        DLX89_TOK_LPAREN, DLX89_TOK_RPAREN, DLX89_TOK_COMMA, DLX89_TOK_DOT};
    static const dlx89_lexer_tok_kind colon[] = {DLX89_TOK_COLON_DASH};

    expect_seq("( ) , .", parens, 4);
    expect_seq(":-", colon, 1);
    expect_fail(":", DLX89_ETOKEN);
    expect_fail("::", DLX89_ETOKEN);
    expect_fail("-", DLX89_ETOKEN);
    expect_fail("->", DLX89_ETOKEN);
    expect_fail("<-", DLX89_ETOKEN);
}

static void test_whitespace(void)
{
    static const dlx89_lexer_tok_kind two[] = {DLX89_TOK_LPAREN,
                                               DLX89_TOK_RPAREN};

    expect_seq(" \t\r\n( )", two, 2);
    expect_fail("\xC2\xA0", DLX89_ETOKEN);
    expect_fail("\xE2\x80\x83", DLX89_ETOKEN);
    expect_fail("\xE2\x80\xA8", DLX89_ETOKEN);
}

static void test_identifiers(void)
{
    expect_ident("foo", "foo");
    expect_ident("foo1", "foo1");
    expect_ident("caf\xC3\xA9", "caf\xC3\xA9");
    expect_ident("\xCF\x80", "\xCF\x80");
    expect_ident("\xE7\xA5\x96\xE5\x85\x88", "\xE7\xA5\x96\xE5\x85\x88");
    expect_fail("cafe\xCC\x81", DLX89_ENFC);
}

static void test_integers(void)
{
    expect_integer("0", 0, "0");
    expect_integer("1", 0, "1");
    expect_integer("42", 0, "42");
    expect_integer("-1", 1, "1");
    expect_integer("-987", 1, "987");

    expect_fail("-0", DLX89_EINTEGER);
    expect_fail("+1", DLX89_EINTEGER);
    expect_fail("00", DLX89_EINTEGER);
    expect_fail("01", DLX89_EINTEGER);
    expect_fail("1_000", DLX89_EINTEGER);
    expect_fail("0x10", DLX89_EINTEGER);
    expect_fail("1.0", DLX89_EINTEGER);
    expect_fail("1e3", DLX89_EINTEGER);
    expect_fail("42x", DLX89_EINTEGER);
    expect_fail("12\xCF\x80", DLX89_EINTEGER);
}

static void test_strings(void)
{
    expect_string("\"\"", (const unsigned char *)"", 0);
    expect_string("\"a\"", (const unsigned char *)"a", 1);
    expect_string("\"caf\xC3\xA9\"", (const unsigned char *)"caf\xC3\xA9", 5);
    expect_string("\"\xE6\x9D\xB1\xE4\xBA\xAC\"",
                  (const unsigned char *)"\xE6\x9D\xB1\xE4\xBA\xAC", 6);
    expect_string("\"\\\"\"", (const unsigned char *)"\"", 1);
    expect_string("\"\\\\\"", (const unsigned char *)"\\", 1);
    expect_string("\"\\n\"", (const unsigned char *)"\n", 1);
    expect_string("\"\\r\"", (const unsigned char *)"\r", 1);
    expect_string("\"\\t\"", (const unsigned char *)"\t", 1);
    expect_string("\"\\u{61}\"", (const unsigned char *)"a", 1);
    expect_string("\"\\u{10ffff}\"", (const unsigned char *)"\xF4\x8F\xBF\xBF",
                  4);
    expect_string("\"\\u{4A}\"", (const unsigned char *)"J", 1);

    expect_fail("\"abc", DLX89_ESTRING);
    expect_fail("\"a\\", DLX89_ESTRING);
    expect_fail("\"a\\x\"", DLX89_ESTRING);
    expect_fail("\"\\u{}\"", DLX89_ESTRING);
    expect_fail("\"\\u{0000000}\"", DLX89_ESTRING);
    expect_fail("\"\\u{110000}\"", DLX89_ESTRING);
    expect_fail("\"\\u{d800}\"", DLX89_ESTRING);
    expect_fail("\"a\x01"
                "b\"",
                DLX89_ESTRING);
    expect_fail("\"a\x7f"
                "b\"",
                DLX89_ESTRING);
    expect_fail("\"a\xC2\x80"
                "b\"",
                DLX89_ESTRING);
}

static void test_comments(void)
{
    expect_fail("#", DLX89_ETOKEN);
    expect_fail("//", DLX89_ETOKEN);
    expect_fail("/*", DLX89_ETOKEN);
    expect_fail("%", DLX89_ETOKEN);
    expect_fail("--", DLX89_ETOKEN);
    expect_string("\"#\"", (const unsigned char *)"#", 1);
    expect_string("\"//\"", (const unsigned char *)"//", 2);
    expect_string("\"/* */\"", (const unsigned char *)"/* */", 5);
}

static void test_utf8_error(void)
{
    dlx89_lexer *lx;
    dlx89_error err;
    dlx89_status st;

    lx = NULL;
    st = dlx89_lexer_open(&lx, "a\x80", 2, NULL, &err);
    T_STATUS(st, DLX89_EUTF8);
    T_ASSERT(lx == NULL);
}

int main(void)
{
    test_punctuation();
    test_whitespace();
    test_identifiers();
    test_integers();
    test_strings();
    test_comments();
    test_utf8_error();
    return dlx89_test_summary();
}
