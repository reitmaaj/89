/* dlx89_lex.c - the DLX token stream.
 *
 * The lexer validates UTF-8, skips exactly SP/TAB/LF/CR, recognizes the
 * punctuation, decodes identifiers (verifying NFC), canonical integers, and
 * string literals, and reports the first lexical failure with a source span.
 * It recognizes no comments.
 *
 * Structure follows the green worker/controller discipline: controllers
 * orchestrate with thin blocks; workers compute at their own top level.
 */

#include "dlx89.h"
#include <string.h>

#include <unicode89.h>
#include <unicode89/identifier.h>

#include "dlx89_priv.h"

#include <dlx89/lexer.h>

struct dlx89_lexer
{
    dlx89_cursor cur;
    dlx89_alloc alloc;
    unsigned char *text;
    size_t text_len;
    size_t text_cap;
    dlx89_status failed;
    dlx89_error fail_error;
    int has_failed;
};

GREEN_PURE
static int is_ascii_digit(unsigned int cp)
{
    if (cp >= 0x30)
    {
        if (cp <= 0x39)
        {
            return 1;
        }
    }
    return 0;
}

GREEN_PURE
static int is_space(unsigned int cp)
{
    if (cp == 0x20)
    {
        return 1;
    }
    if (cp == 0x09)
    {
        return 1;
    }
    if (cp == 0x0A)
    {
        return 1;
    }
    if (cp == 0x0D)
    {
        return 1;
    }
    return 0;
}

GREEN_PURE
static int is_xid_start(unsigned int cp)
{
    return dlx89_priv_xid_start(cp);
}

GREEN_PURE
static int is_xid_continue(unsigned int cp)
{
    return dlx89_priv_xid_continue(cp);
}

GREEN_PURE
static int hex_value(unsigned int cp)
{
    if (cp >= 0x30)
    {
        if (cp <= 0x39)
        {
            return (int)(cp - 0x30);
        }
    }
    if (cp >= 0x61)
    {
        if (cp <= 0x66)
        {
            return (int)(cp - 0x61) + 10;
        }
    }
    if (cp >= 0x41)
    {
        if (cp <= 0x46)
        {
            return (int)(cp - 0x41) + 10;
        }
    }
    return -1;
}

GREEN_PURE
static int is_control(unsigned int cp)
{
    if (cp < 0x20)
    {
        return 1;
    }
    if (cp == 0x7F)
    {
        return 1;
    }
    if (cp >= 0x80)
    {
        if (cp <= 0x9F)
        {
            return 1;
        }
    }
    return 0;
}

GREEN_PURE
static int is_number_cont(unsigned int cp)
{
    if (is_ascii_digit(cp) != 0)
    {
        return 1;
    }
    if (is_xid_continue(cp) != 0)
    {
        return 1;
    }
    if (cp == '.')
    {
        return 1;
    }
    return 0;
}

GREEN_PURE
static dlx89_span span_join(dlx89_pos begin, dlx89_pos end)
{
    dlx89_span s;

    s.begin = begin;
    s.end = end;
    return s;
}

static void store_error(dlx89_error *dst, const dlx89_error *src)
{
    *dst = *src;
}

static void fail(dlx89_lexer *lx, dlx89_error *error, dlx89_status status,
                 dlx89_span span)
{
    lx->failed = status;
    lx->has_failed = 1;
    lx->fail_error.status = status;
    lx->fail_error.span = span;
    lx->fail_error.index = 0;
    if (error != NULL)
    {
        store_error(error, &lx->fail_error);
    }
}

static void token_set(dlx89_lexer_token *out, dlx89_lexer_tok_kind kind,
                      dlx89_pos begin, dlx89_pos end, size_t off, size_t len,
                      int negative)
{
    out->kind = kind;
    out->span.begin = begin;
    out->span.end = end;
    out->text_off = off;
    out->text_len = len;
    out->negative = negative;
}

static dlx89_pos here(const dlx89_lexer *lx)
{
    return dlx89_priv_cursor_pos(&lx->cur);
}

static void advance_one(dlx89_lexer *lx)
{
    (void)dlx89_priv_cursor_next(&lx->cur, NULL);
}

static unsigned int peek_cp(dlx89_lexer *lx)
{
    unsigned int cp;
    int r;

    cp = 0;
    r = dlx89_priv_cursor_peek(&lx->cur, &cp);
    (void)r;
    return cp;
}

static unsigned int peek_after(dlx89_lexer *lx)
{
    dlx89_cursor tmp;
    unsigned int cp;
    int r;

    tmp = lx->cur;
    cp = 0;
    r = dlx89_priv_cursor_next(&tmp, &cp);
    if (r != 1)
    {
        return 0;
    }
    r = dlx89_priv_cursor_next(&tmp, &cp);
    return r == 1 ? cp : 0;
}

static int at_end(const dlx89_lexer *lx)
{
    if (lx->cur.byte >= lx->cur.size)
    {
        return 1;
    }
    return 0;
}

static void apply_alloc(dlx89_lexer *lx, const dlx89_alloc *alloc)
{
    if (alloc == NULL)
    {
        dlx89_alloc_init(&lx->alloc);
        return;
    }
    lx->alloc = *alloc;
}

static void copy_fail_error(const dlx89_lexer *lexer, dlx89_error *error)
{
    if (error == NULL)
    {
        return;
    }
    *error = lexer->fail_error;
}

GREEN_PURE
static size_t cap_double(size_t cap)
{
    return cap * 2;
}

static dlx89_status text_reserve(dlx89_lexer *lx, size_t extra)
{
    size_t need;
    size_t cap;
    unsigned char *p;

    need = lx->text_len + extra;
    if (need <= lx->text_cap)
    {
        return DLX89_OK;
    }
    cap = lx->text_cap;
    while (cap < need)
    {
        cap = cap_double(cap);
    }
    p = dlx89_priv_realloc(&lx->alloc, lx->text, cap);
    if (p == NULL)
    {
        return DLX89_ENOMEM;
    }
    lx->text = p;
    lx->text_cap = cap;
    return DLX89_OK;
}

static dlx89_status text_append(dlx89_lexer *lx, const unsigned char *bytes,
                                size_t n)
{
    dlx89_status st;

    st = text_reserve(lx, n);
    if (st != DLX89_OK)
    {
        return st;
    }
    memcpy(lx->text + lx->text_len, bytes, n);
    lx->text_len = lx->text_len + n;
    return DLX89_OK;
}

static dlx89_status text_append_scalar(dlx89_lexer *lx, unsigned int cp)
{
    unsigned char buf[4];
    dlx89_status st;
    int n;

    n = unicode89_utf8_encode(cp, buf);
    st = text_append(lx, buf, (size_t)n);
    return st;
}

/* ---- whitespace --------------------------------------------------------- */

static int skip_one_space(dlx89_lexer *lx)
{
    unsigned int cp;
    int sp;

    cp = peek_cp(lx);
    sp = is_space(cp);
    if (sp == 0)
    {
        return 0;
    }
    advance_one(lx);
    return 1;
}

static void skip_space(dlx89_lexer *lx)
{
    int more;

    more = 1;
    while (more != 0)
    {
        more = skip_one_space(lx);
    }
}

/* ---- scanners ----------------------------------------------------------- */

static int eat_one_ident(dlx89_lexer *lx)
{
    unsigned int cp;

    cp = peek_cp(lx);
    if (is_xid_continue(cp) == 0)
    {
        return 0;
    }
    advance_one(lx);
    return 1;
}

static void eat_idents(dlx89_lexer *lx)
{
    int more;

    more = 1;
    while (more != 0)
    {
        more = eat_one_ident(lx);
    }
}

static int eat_one_digit(dlx89_lexer *lx)
{
    unsigned int cp;

    cp = peek_cp(lx);
    if (is_ascii_digit(cp) == 0)
    {
        return 0;
    }
    advance_one(lx);
    return 1;
}

static void eat_digits(dlx89_lexer *lx)
{
    int more;

    more = 1;
    while (more != 0)
    {
        more = eat_one_digit(lx);
    }
}

static int eat_one_bad(dlx89_lexer *lx)
{
    unsigned int cp;

    cp = peek_cp(lx);
    if (is_number_cont(cp) == 0)
    {
        return 0;
    }
    advance_one(lx);
    return 1;
}

static void eat_bad_tail(dlx89_lexer *lx)
{
    int more;

    more = 1;
    while (more != 0)
    {
        more = eat_one_bad(lx);
    }
}

static dlx89_status bad_number(dlx89_lexer *lx, dlx89_error *error,
                               dlx89_pos begin)
{
    dlx89_pos end;

    eat_bad_tail(lx);
    end = here(lx);
    fail(lx, error, DLX89_EINTEGER, span_join(begin, end));
    return DLX89_EINTEGER;
}

/* ---- integers ----------------------------------------------------------- */

static dlx89_status lex_integer(dlx89_lexer *lx, dlx89_lexer_token *out,
                                dlx89_error *error, int negative)
{
    unsigned int cp;
    dlx89_pos begin;
    dlx89_pos end;
    size_t off;
    size_t digits_at;
    size_t digits_len;
    dlx89_status st;
    int zero;

    begin = here(lx);
    off = lx->text_len;
    zero = 0;
    if (negative != 0)
    {
        advance_one(lx);
    }
    cp = peek_cp(lx);
    if (cp == 0x30)
    {
        zero = 1;
    }
    digits_at = lx->cur.byte;
    advance_one(lx);
    if (zero == 0)
    {
        eat_digits(lx);
    }
    if (zero != 0)
    {
        if (negative != 0)
        {
            st = bad_number(lx, error, begin);
            return st;
        }
    }
    end = here(lx);
    cp = peek_cp(lx);
    if (is_number_cont(cp) != 0)
    {
        st = bad_number(lx, error, begin);
        return st;
    }
    digits_len = lx->cur.byte - digits_at;
    st = text_append(lx, lx->cur.data + digits_at, digits_len);
    if (st != DLX89_OK)
    {
        fail(lx, error, st, span_join(begin, end));
        return st;
    }
    token_set(out, DLX89_TOK_INTEGER, begin, end, off, lx->text_len - off,
              negative);
    return DLX89_OK;
}

/* ---- identifiers -------------------------------------------------------- */

static dlx89_status lex_ident(dlx89_lexer *lx, dlx89_lexer_token *out,
                              dlx89_error *error)
{
    const unsigned char *bytes;
    dlx89_pos begin;
    dlx89_pos end;
    size_t off;
    size_t len;
    dlx89_status st;

    begin = here(lx);
    off = lx->text_len;
    advance_one(lx);
    eat_idents(lx);
    end = here(lx);
    len = lx->cur.byte - begin.byte;
    bytes = lx->cur.data + begin.byte;
    st = dlx89_priv_check_nfc(&lx->alloc, bytes, len);
    if (st != DLX89_OK)
    {
        fail(lx, error, st, span_join(begin, end));
        return st;
    }
    st = text_append(lx, bytes, len);
    if (st != DLX89_OK)
    {
        fail(lx, error, st, span_join(begin, end));
        return st;
    }
    token_set(out, DLX89_TOK_IDENT, begin, end, off, lx->text_len - off, 0);
    return DLX89_OK;
}

/* ---- strings ------------------------------------------------------------ */

static int escape_scalar(unsigned int cp, unsigned int *value)
{
    if (cp == '"')
    {
        *value = 0x22;
        return 1;
    }
    if (cp == '\\')
    {
        *value = 0x5C;
        return 1;
    }
    if (cp == 'n')
    {
        *value = 0x0A;
        return 1;
    }
    if (cp == 'r')
    {
        *value = 0x0D;
        return 1;
    }
    if (cp == 't')
    {
        *value = 0x09;
        return 1;
    }
    return 0;
}

static int hex_step(dlx89_lexer *lx, unsigned int *acc, int *count)
{
    unsigned int cp;
    int hv;

    cp = peek_cp(lx);
    if (cp == '}')
    {
        return 0;
    }
    hv = hex_value(cp);
    if (hv < 0)
    {
        return -1;
    }
    if (*count >= 6)
    {
        return -1;
    }
    *acc = *acc * 16 + (unsigned int)hv;
    *count = *count + 1;
    advance_one(lx);
    return 1;
}

static dlx89_status parse_hex_escape(dlx89_lexer *lx, unsigned int *value)
{
    unsigned int acc;
    int count;
    int scalar;
    int s;

    acc = 0;
    count = 0;
    for (;;)
    {
        s = hex_step(lx, &acc, &count);
        if (s == 0)
        {
            break;
        }
        if (s < 0)
        {
            return DLX89_ESTRING;
        }
    }
    if (count == 0)
    {
        return DLX89_ESTRING;
    }
    scalar = unicode89_is_scalar(acc);
    if (scalar == 0)
    {
        return DLX89_ESTRING;
    }
    advance_one(lx);
    *value = acc;
    return DLX89_OK;
}

static dlx89_status append_escape(dlx89_lexer *lx, dlx89_error *error,
                                  dlx89_pos begin, dlx89_pos end,
                                  unsigned int value)
{
    dlx89_status st;

    advance_one(lx);
    st = text_append_scalar(lx, value);
    if (st != DLX89_OK)
    {
        fail(lx, error, st, span_join(begin, end));
        return st;
    }
    return DLX89_OK;
}

static dlx89_status lex_escape(dlx89_lexer *lx, dlx89_error *error,
                               dlx89_pos begin)
{
    unsigned int cp;
    unsigned int value;
    dlx89_pos end;
    dlx89_status st;
    int simple;

    end = here(lx);
    if (at_end(lx) != 0)
    {
        fail(lx, error, DLX89_ESTRING, span_join(begin, end));
        return DLX89_ESTRING;
    }
    cp = peek_cp(lx);
    value = 0;
    simple = escape_scalar(cp, &value);
    if (simple != 0)
    {
        st = append_escape(lx, error, begin, end, value);
        return st;
    }
    if (cp != 'u')
    {
        fail(lx, error, DLX89_ESTRING, span_join(begin, end));
        return DLX89_ESTRING;
    }
    advance_one(lx);
    cp = peek_cp(lx);
    if (cp != '{')
    {
        fail(lx, error, DLX89_ESTRING, span_join(begin, end));
        return DLX89_ESTRING;
    }
    advance_one(lx);
    value = 0;
    st = parse_hex_escape(lx, &value);
    if (st != DLX89_OK)
    {
        fail(lx, error, st, span_join(begin, end));
        return st;
    }
    st = text_append_scalar(lx, value);
    if (st != DLX89_OK)
    {
        fail(lx, error, st, span_join(begin, end));
        return st;
    }
    return DLX89_OK;
}

static dlx89_status close_string(dlx89_lexer *lx, dlx89_error *error,
                                 dlx89_pos begin, int *done)
{
    (void)error;
    (void)begin;
    advance_one(lx);
    *done = 1;
    return DLX89_OK;
}

static dlx89_status escape_step(dlx89_lexer *lx, dlx89_error *error,
                                dlx89_pos begin, int *done)
{
    dlx89_status st;

    advance_one(lx);
    st = lex_escape(lx, error, begin);
    if (st != DLX89_OK)
    {
        return st;
    }
    *done = 0;
    return DLX89_OK;
}

static dlx89_status raw_step(dlx89_lexer *lx, dlx89_error *error,
                             dlx89_pos begin, unsigned int cp, int *done)
{
    dlx89_status st;

    advance_one(lx);
    st = text_append_scalar(lx, cp);
    if (st != DLX89_OK)
    {
        fail(lx, error, st, span_join(begin, begin));
        return st;
    }
    *done = 0;
    return DLX89_OK;
}

static dlx89_status string_step(dlx89_lexer *lx, dlx89_error *error,
                                dlx89_pos begin, int *done)
{
    unsigned int cp;
    dlx89_status st;

    if (at_end(lx) != 0)
    {
        fail(lx, error, DLX89_ESTRING, span_join(begin, here(lx)));
        return DLX89_ESTRING;
    }
    cp = peek_cp(lx);
    if (cp == '"')
    {
        st = close_string(lx, error, begin, done);
        return st;
    }
    if (cp == '\\')
    {
        st = escape_step(lx, error, begin, done);
        return st;
    }
    if (is_control(cp) != 0)
    {
        fail(lx, error, DLX89_ESTRING, span_join(begin, here(lx)));
        return DLX89_ESTRING;
    }
    st = raw_step(lx, error, begin, cp, done);
    return st;
}

static dlx89_status lex_string(dlx89_lexer *lx, dlx89_lexer_token *out,
                               dlx89_error *error)
{
    dlx89_pos begin;
    dlx89_pos end;
    size_t off;
    dlx89_status st;
    int done;

    begin = here(lx);
    off = lx->text_len;
    advance_one(lx);
    done = 0;
    while (done == 0)
    {
        st = string_step(lx, error, begin, &done);
        if (st != DLX89_OK)
        {
            return st;
        }
    }
    end = here(lx);
    token_set(out, DLX89_TOK_STRING, begin, end, off, lx->text_len - off, 0);
    return DLX89_OK;
}

/* ---- punctuation and dispatch ------------------------------------------- */

static dlx89_status simple_token(dlx89_lexer *lx, dlx89_lexer_token *out,
                                 dlx89_lexer_tok_kind kind)
{
    dlx89_pos begin;
    dlx89_pos end;

    begin = here(lx);
    advance_one(lx);
    end = here(lx);
    token_set(out, kind, begin, end, 0, 0, 0);
    return DLX89_OK;
}

static dlx89_status colon_error(dlx89_lexer *lx, dlx89_error *error,
                                dlx89_pos begin)
{
    dlx89_pos end;

    advance_one(lx);
    end = here(lx);
    fail(lx, error, DLX89_ETOKEN, span_join(begin, end));
    return DLX89_ETOKEN;
}

static dlx89_status lex_colon(dlx89_lexer *lx, dlx89_lexer_token *out,
                              dlx89_error *error)
{
    unsigned int next;
    dlx89_pos begin;
    dlx89_pos end;
    dlx89_status st;

    begin = here(lx);
    next = peek_after(lx);
    if (next != '-')
    {
        st = colon_error(lx, error, begin);
        return st;
    }
    advance_one(lx);
    advance_one(lx);
    end = here(lx);
    token_set(out, DLX89_TOK_COLON_DASH, begin, end, 0, 0, 0);
    return DLX89_OK;
}

static dlx89_status lex_unknown(dlx89_lexer *lx, dlx89_error *error)
{
    dlx89_pos begin;
    dlx89_pos end;

    begin = here(lx);
    advance_one(lx);
    end = here(lx);
    fail(lx, error, DLX89_ETOKEN, span_join(begin, end));
    return DLX89_ETOKEN;
}

static dlx89_status lex_minus(dlx89_lexer *lx, dlx89_lexer_token *out,
                              dlx89_error *error)
{
    unsigned int next;
    dlx89_status st;

    next = peek_after(lx);
    if (is_ascii_digit(next) != 0)
    {
        st = lex_integer(lx, out, error, 1);
        return st;
    }
    st = lex_unknown(lx, error);
    return st;
}

static dlx89_status lex_plus(dlx89_lexer *lx, dlx89_error *error)
{
    unsigned int next;
    dlx89_pos begin;
    dlx89_status st;

    next = peek_after(lx);
    if (is_ascii_digit(next) == 0)
    {
        st = lex_unknown(lx, error);
        return st;
    }
    begin = here(lx);
    advance_one(lx);
    st = bad_number(lx, error, begin);
    return st;
}

static dlx89_status lex_dispatch(dlx89_lexer *lx, dlx89_lexer_token *out,
                                 dlx89_error *error)
{
    unsigned int cp;
    dlx89_status st;

    cp = peek_cp(lx);
    if (cp == '(')
    {
        st = simple_token(lx, out, DLX89_TOK_LPAREN);
        return st;
    }
    if (cp == ')')
    {
        st = simple_token(lx, out, DLX89_TOK_RPAREN);
        return st;
    }
    if (cp == ',')
    {
        st = simple_token(lx, out, DLX89_TOK_COMMA);
        return st;
    }
    if (cp == '.')
    {
        st = simple_token(lx, out, DLX89_TOK_DOT);
        return st;
    }
    if (cp == ':')
    {
        st = lex_colon(lx, out, error);
        return st;
    }
    if (cp == '"')
    {
        st = lex_string(lx, out, error);
        return st;
    }
    if (cp == '-')
    {
        st = lex_minus(lx, out, error);
        return st;
    }
    if (cp == '+')
    {
        st = lex_plus(lx, error);
        return st;
    }
    if (is_ascii_digit(cp) != 0)
    {
        st = lex_integer(lx, out, error, 0);
        return st;
    }
    if (is_xid_start(cp) != 0)
    {
        st = lex_ident(lx, out, error);
        return st;
    }
    st = lex_unknown(lx, error);
    return st;
}

static void set_eof(dlx89_lexer *lx, dlx89_lexer_token *out)
{
    dlx89_pos p;

    p = here(lx);
    token_set(out, DLX89_TOK_EOF, p, p, 0, 0, 0);
}

static dlx89_status lex_one(dlx89_lexer *lx, dlx89_lexer_token *out,
                            dlx89_error *error)
{
    dlx89_status st;

    skip_space(lx);
    if (at_end(lx) != 0)
    {
        set_eof(lx, out);
        return DLX89_OK;
    }
    st = lex_dispatch(lx, out, error);
    return st;
}

/* ---- public API --------------------------------------------------------- */

static void advance_cursor(dlx89_cursor *c)
{
    (void)dlx89_priv_cursor_next(c, NULL);
}

static dlx89_status scan_error(const unsigned char *data, size_t size,
                               size_t bad, dlx89_error *error)
{
    dlx89_cursor c;
    dlx89_pos p;

    if (error == NULL)
    {
        return DLX89_EUTF8;
    }
    dlx89_priv_cursor_init(&c, data, size);
    while (c.byte < bad)
    {
        advance_cursor(&c);
    }
    p = dlx89_priv_cursor_pos(&c);
    error->status = DLX89_EUTF8;
    error->span.begin = p;
    error->span.end = p;
    error->index = bad;
    return DLX89_EUTF8;
}

dlx89_status dlx89_lexer_open(dlx89_lexer **out, const void *data, size_t size,
                              const dlx89_alloc *alloc, dlx89_error *error)
{
    dlx89_lexer *lx;
    const unsigned char *bytes;
    dlx89_status st;
    size_t bad;

    if (out == NULL)
    {
        return DLX89_EINVAL;
    }
    *out = NULL;
    bytes = (const unsigned char *)data;
    if (bytes == NULL)
    {
        if (size != 0)
        {
            return DLX89_EINVAL;
        }
    }
    bad = 0;
    st = dlx89_priv_utf8_scan(bytes, size, &bad);
    if (st != DLX89_OK)
    {
        st = scan_error(bytes, size, bad, error);
        return st;
    }
    lx = dlx89_priv_malloc(alloc, sizeof(*lx));
    if (lx == NULL)
    {
        return DLX89_ENOMEM;
    }
    dlx89_priv_cursor_init(&lx->cur, bytes, size);
    apply_alloc(lx, alloc);
    lx->text = dlx89_priv_malloc(&lx->alloc, 1);
    if (lx->text == NULL)
    {
        dlx89_priv_free(&lx->alloc, lx);
        return DLX89_ENOMEM;
    }
    lx->text_len = 0;
    lx->text_cap = 1;
    lx->failed = DLX89_OK;
    lx->has_failed = 0;
    *out = lx;
    return DLX89_OK;
}

void dlx89_lexer_close(dlx89_lexer *lexer)
{
    dlx89_alloc *alloc;

    if (lexer == NULL)
    {
        return;
    }
    alloc = &lexer->alloc;
    dlx89_priv_free(alloc, lexer->text);
    dlx89_priv_free(alloc, lexer);
}

dlx89_status dlx89_lexer_next(dlx89_lexer *lexer, dlx89_lexer_token *out,
                              dlx89_error *error)
{
    dlx89_status st;

    if (lexer == NULL || out == NULL)
    {
        return DLX89_EINVAL;
    }
    if (lexer->has_failed != 0)
    {
        copy_fail_error(lexer, error);
        return lexer->failed;
    }
    st = lex_one(lexer, out, error);
    return st;
}

GREEN_PURE
static const unsigned char *text_ptr(const dlx89_lexer *lexer, size_t off)
{
    return lexer->text + off;
}

static void set_len(size_t *len, size_t value)
{
    *len = value;
}

const unsigned char *dlx89_lexer_text(const dlx89_lexer *lexer,
                                      const dlx89_lexer_token *token,
                                      size_t *len)
{
    const unsigned char *p;

    if (token->kind != DLX89_TOK_IDENT)
    {
        if (token->kind != DLX89_TOK_STRING)
        {
            if (token->kind != DLX89_TOK_INTEGER)
            {
                return NULL;
            }
        }
    }
    if (len != NULL)
    {
        set_len(len, token->text_len);
    }
    p = text_ptr(lexer, token->text_off);
    return p;
}
