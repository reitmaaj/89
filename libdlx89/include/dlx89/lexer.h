#ifndef DLX89_LEXER_H
#define DLX89_LEXER_H

/* dlx89/lexer.h - the token stream (named extension).
 *
 * The lexer is an explicit context over borrowed source bytes. It validates
 * UTF-8, decodes identifiers, integers, and strings, verifies that identifiers
 * are NFC, records source spans, and reports the first lexical failure. It
 * recognizes no comments.
 *
 * A token's payload bytes live in a buffer owned by the lexer and are reached
 * through dlx89_lexer_text. The source buffer is borrowed and must remain
 * valid for the lexer's lifetime.
 */

#include <stddef.h>

#include <dlx89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    typedef enum dlx89_lexer_tok_kind
    {
        DLX89_TOK_EOF = 0,
        DLX89_TOK_IDENT,
        DLX89_TOK_INTEGER,
        DLX89_TOK_STRING,
        DLX89_TOK_LPAREN,
        DLX89_TOK_RPAREN,
        DLX89_TOK_COMMA,
        DLX89_TOK_DOT,
        DLX89_TOK_COLON_DASH
    } dlx89_lexer_tok_kind;

    /* text_off/text_len select payload bytes in the lexer's text buffer. They
     * are meaningful for IDENT (identifier spelling), INTEGER (canonical
     * digits), and STRING (decoded scalar sequence); they are zero for
     * punctuation and EOF. negative is the sign of an INTEGER. */
    typedef struct dlx89_lexer_token
    {
        dlx89_lexer_tok_kind kind;
        dlx89_span span;
        size_t text_off;
        size_t text_len;
        int negative;
    } dlx89_lexer_token;

    typedef struct dlx89_lexer dlx89_lexer;

    /* Create a lexer over data[0..size). data is borrowed and must outlive the
     * lexer. alloc may be NULL. Returns DLX89_OK with a fresh lexer in *out,
     * DLX89_EINVAL for a NULL out or NULL data with size > 0, DLX89_EUTF8 for
     * malformed input, or DLX89_ENOMEM. On failure *out is NULL. */
    dlx89_status dlx89_lexer_open(dlx89_lexer **out, const void *data,
                                  size_t size, const dlx89_alloc *alloc,
                                  dlx89_error *error);

    void dlx89_lexer_close(dlx89_lexer *lexer);

    /* Produce the next token. At end of input writes an EOF token and returns
     * DLX89_OK. At the first lexical error writes error when non-NULL and
     * returns the failure status; after that the lexer keeps returning the
     * same status. Returns DLX89_EINVAL for a NULL lexer or out. */
    dlx89_status dlx89_lexer_next(dlx89_lexer *lexer, dlx89_lexer_token *out,
                                  dlx89_error *error);

    /* Borrowed payload bytes for an IDENT, INTEGER, or STRING token. Returns
     * NULL for other kinds; *len receives the payload length when len is
     * non-NULL. */
    const unsigned char *dlx89_lexer_text(const dlx89_lexer *lexer,
                                          const dlx89_lexer_token *token,
                                          size_t *len);

#ifdef __cplusplus
}
#endif

#endif /* DLX89_LEXER_H */
