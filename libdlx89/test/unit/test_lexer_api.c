/* test_lexer_api.c - lexer extension boundary behaviour. */

#include "dlx89.h"
#include <string.h>

#include <dlx89/lexer.h>

#include "dlx89_test.h"

static void test_open_arguments(void)
{
    dlx89_lexer *lx;
    dlx89_error e;

    e.status = DLX89_OK;
    T_STATUS(dlx89_lexer_open(NULL, "p", 1, NULL, &e), DLX89_EINVAL);

    lx = NULL;
    T_STATUS(dlx89_lexer_open(&lx, NULL, 1, NULL, &e), DLX89_EINVAL);
    T_ASSERT(lx == NULL);

    lx = NULL;
    T_STATUS(dlx89_lexer_open(&lx, "p", 1, NULL, &e), DLX89_OK);
    T_STATUS(dlx89_lexer_next(NULL, NULL, &e), DLX89_EINVAL);
    T_STATUS(dlx89_lexer_next(lx, NULL, &e), DLX89_EINVAL);
    dlx89_lexer_close(lx);
    dlx89_lexer_close(NULL);
}

static void test_utf8_error(void)
{
    dlx89_lexer *lx;
    dlx89_error e;

    lx = NULL;
    e.status = DLX89_OK;
    T_STATUS(dlx89_lexer_open(&lx, "\x80", 1, NULL, &e), DLX89_EUTF8);
    T_ASSERT(lx == NULL);
    T_ASSERT(e.status == DLX89_EUTF8);

    lx = NULL;
    T_STATUS(dlx89_lexer_open(&lx, "\x80", 1, NULL, NULL), DLX89_EUTF8);
    T_ASSERT(lx == NULL);
}

static void test_failed_lexer(void)
{
    dlx89_lexer *lx;
    dlx89_lexer_token tok = {0};
    dlx89_error e;
    dlx89_status st;

    lx = NULL;
    e.status = DLX89_OK;
    T_STATUS(dlx89_lexer_open(&lx, "#", 1, NULL, &e), DLX89_OK);
    if (lx == NULL)
    {
        return;
    }
    st = dlx89_lexer_next(lx, &tok, &e);
    T_STATUS(st, DLX89_ETOKEN);
    st = dlx89_lexer_next(lx, &tok, &e);
    T_STATUS(st, DLX89_ETOKEN);
    T_ASSERT(e.status == DLX89_ETOKEN);
    st = dlx89_lexer_next(lx, &tok, NULL);
    T_STATUS(st, DLX89_ETOKEN);
    dlx89_lexer_close(lx);
}

static void test_text_kinds(void)
{
    dlx89_lexer *lx;
    dlx89_lexer_token tok = {0};
    dlx89_error e;
    size_t len;

    lx = NULL;
    T_STATUS(dlx89_lexer_open(&lx, "(\"a\"", 4, NULL, &e), DLX89_OK);
    if (lx == NULL)
    {
        return;
    }
    T_STATUS(dlx89_lexer_next(lx, &tok, &e), DLX89_OK);
    T_ASSERT(tok.kind == DLX89_TOK_LPAREN);
    T_ASSERT(dlx89_lexer_text(lx, &tok, &len) == NULL);
    T_STATUS(dlx89_lexer_next(lx, &tok, &e), DLX89_OK);
    T_ASSERT(tok.kind == DLX89_TOK_STRING);
    T_ASSERT(dlx89_lexer_text(lx, &tok, NULL) != NULL);
    dlx89_lexer_close(lx);
}

int main(void)
{
    test_open_arguments();
    test_utf8_error();
    test_failed_lexer();
    test_text_kinds();
    return dlx89_test_summary();
}
