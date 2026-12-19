/* dlx89_write.c - canonical DLX serialization.
 *
 * One deterministic spelling per validated program:
 *   pred( immediately, ", " between terms, ") ", " :- ", ", " between body
 *   atoms, and '.' followed by one LF after every clause. Clause, body, and
 *   term order are preserved. Strings escape '"', '\\', LF, CR, TAB, and every
 *   remaining control scalar as \u{HH}.
 */

#include "dlx89.h"
#include <stddef.h>
#include <unicode89.h>

#include "dlx89_priv.h"

static const unsigned char LIT_MINUS[] = "-";
static const unsigned char LIT_LPAREN[] = "(";
static const unsigned char LIT_RPAREN[] = ")";
static const unsigned char LIT_COMMA[] = ", ";
static const unsigned char LIT_NECK[] = " :- ";
static const unsigned char LIT_PERIOD[] = ".";
static const unsigned char LIT_LF[] = "\n";
static const unsigned char LIT_QUOTE[] = "\"";
static const unsigned char ESC_QUOTE[] = "\\\"";
static const unsigned char ESC_BACKSLASH[] = "\\\\";
static const unsigned char ESC_LF[] = "\\n";
static const unsigned char ESC_CR[] = "\\r";
static const unsigned char ESC_TAB[] = "\\t";

GREEN_PURE
static unsigned char hex_char(unsigned int d)
{
    return (unsigned char)"0123456789abcdef"[d & 0x0Fu];
}

GREEN_PURE
static int is_string_control(unsigned int cp)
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

static dlx89_status emit_bytes(const dlx89_sink *sink,
                               const unsigned char *bytes, size_t len)
{
    int r;

    r = sink->write(sink->ctx, bytes, len);
    if (r != 0)
    {
        return DLX89_EIO;
    }
    return DLX89_OK;
}

static dlx89_status write_control(const dlx89_sink *sink, unsigned int cp)
{
    unsigned char buf[7];
    dlx89_status st;
    unsigned int hi;
    unsigned int lo;

    hi = (cp >> 4) & 0x0Fu;
    lo = cp & 0x0Fu;
    buf[0] = '\\';
    buf[1] = 'u';
    buf[2] = '{';
    buf[3] = hex_char(hi);
    buf[4] = hex_char(lo);
    buf[5] = '}';
    st = emit_bytes(sink, buf, 6);
    return st;
}

static dlx89_status write_raw(const dlx89_sink *sink, unsigned int cp)
{
    unsigned char buf[4];
    dlx89_status st;
    int n;

    n = unicode89_utf8_encode(cp, buf);
    st = emit_bytes(sink, buf, (size_t)n);
    return st;
}

static dlx89_status write_scalar(const dlx89_sink *sink, unsigned int cp)
{
    dlx89_status st;

    if (cp == '"')
    {
        st = emit_bytes(sink, ESC_QUOTE, 2);
        return st;
    }
    if (cp == '\\')
    {
        st = emit_bytes(sink, ESC_BACKSLASH, 2);
        return st;
    }
    if (cp == 0x0A)
    {
        st = emit_bytes(sink, ESC_LF, 2);
        return st;
    }
    if (cp == 0x0D)
    {
        st = emit_bytes(sink, ESC_CR, 2);
        return st;
    }
    if (cp == 0x09)
    {
        st = emit_bytes(sink, ESC_TAB, 2);
        return st;
    }
    if (is_string_control(cp) != 0)
    {
        st = write_control(sink, cp);
        return st;
    }
    st = write_raw(sink, cp);
    return st;
}

static dlx89_status write_string(const dlx89_sink *sink, dlx89_str s)
{
    dlx89_cursor c;
    unsigned int cp;
    dlx89_status st;
    int r;

    st = emit_bytes(sink, LIT_QUOTE, 1);
    if (st != DLX89_OK)
    {
        return st;
    }
    dlx89_priv_cursor_init(&c, s.data, s.len);
    for (;;)
    {
        r = dlx89_priv_cursor_next(&c, &cp);
        if (r != 1)
        {
            break;
        }
        st = write_scalar(sink, cp);
        if (st != DLX89_OK)
        {
            return st;
        }
    }
    st = emit_bytes(sink, LIT_QUOTE, 1);
    return st;
}

static dlx89_status write_integer(const dlx89_sink *sink, dlx89_integer v)
{
    dlx89_status st;

    if (v.negative != 0)
    {
        st = emit_bytes(sink, LIT_MINUS, 1);
        if (st != DLX89_OK)
        {
            return st;
        }
    }
    st = emit_bytes(sink, v.digits, v.len);
    return st;
}

static dlx89_status write_term(const dlx89_sink *sink, const dlx89_term *t)
{
    dlx89_status st;

    if (t->kind == DLX89_TERM_INTEGER)
    {
        st = write_integer(sink, t->integer);
        return st;
    }
    if (t->kind == DLX89_TERM_STRING)
    {
        st = write_string(sink, t->name);
        return st;
    }
    st = emit_bytes(sink, t->name.data, t->name.len);
    return st;
}

static dlx89_status write_term_at(const dlx89_sink *sink, const dlx89_atom *a,
                                  size_t i)
{
    dlx89_status st;

    if (i != 0)
    {
        st = emit_bytes(sink, LIT_COMMA, 2);
        if (st != DLX89_OK)
        {
            return st;
        }
    }
    st = write_term(sink, &a->terms[i]);
    return st;
}

static dlx89_status write_terms(const dlx89_sink *sink, const dlx89_atom *a)
{
    size_t i;
    dlx89_status st;

    for (i = 0; i < a->arity; i = i + 1)
    {
        st = write_term_at(sink, a, i);
        if (st != DLX89_OK)
        {
            return st;
        }
    }
    return DLX89_OK;
}

static dlx89_status write_atom(const dlx89_sink *sink, const dlx89_atom *a)
{
    dlx89_status st;

    st = emit_bytes(sink, a->predicate.data, a->predicate.len);
    if (st != DLX89_OK)
    {
        return st;
    }
    st = emit_bytes(sink, LIT_LPAREN, 1);
    if (st != DLX89_OK)
    {
        return st;
    }
    st = write_terms(sink, a);
    if (st != DLX89_OK)
    {
        return st;
    }
    st = emit_bytes(sink, LIT_RPAREN, 1);
    return st;
}

static dlx89_status write_body_at(const dlx89_sink *sink, const dlx89_clause *c,
                                  size_t i)
{
    dlx89_status st;

    if (i != 0)
    {
        st = emit_bytes(sink, LIT_COMMA, 2);
        if (st != DLX89_OK)
        {
            return st;
        }
    }
    st = write_atom(sink, &c->body[i]);
    return st;
}

static dlx89_status write_body(const dlx89_sink *sink, const dlx89_clause *c)
{
    size_t i;
    dlx89_status st;

    st = emit_bytes(sink, LIT_NECK, 4);
    if (st != DLX89_OK)
    {
        return st;
    }
    for (i = 0; i < c->body_count; i = i + 1)
    {
        st = write_body_at(sink, c, i);
        if (st != DLX89_OK)
        {
            return st;
        }
    }
    return DLX89_OK;
}

static dlx89_status write_clause(const dlx89_sink *sink, const dlx89_clause *c)
{
    dlx89_status st;

    st = write_atom(sink, &c->head);
    if (st != DLX89_OK)
    {
        return st;
    }
    if (c->is_rule != 0)
    {
        st = write_body(sink, c);
        if (st != DLX89_OK)
        {
            return st;
        }
    }
    st = emit_bytes(sink, LIT_PERIOD, 1);
    if (st != DLX89_OK)
    {
        return st;
    }
    st = emit_bytes(sink, LIT_LF, 1);
    return st;
}

dlx89_status dlx89_write_clause(const dlx89_clause *clause, dlx89_sink *sink,
                                dlx89_error *error)
{
    dlx89_status st;

    (void)error;
    if (clause == NULL)
    {
        return DLX89_EINVAL;
    }
    if (sink == NULL)
    {
        return DLX89_EINVAL;
    }
    if (sink->write == NULL)
    {
        return DLX89_EINVAL;
    }
    st = write_clause(sink, clause);
    return st;
}

dlx89_status dlx89_write(const dlx89_program *program, dlx89_sink *sink,
                         dlx89_error *error)
{
    size_t i;
    dlx89_status st;

    (void)error;
    if (program == NULL)
    {
        return DLX89_EINVAL;
    }
    if (sink == NULL)
    {
        return DLX89_EINVAL;
    }
    if (sink->write == NULL)
    {
        return DLX89_EINVAL;
    }
    for (i = 0; i < program->clause_count; i = i + 1)
    {
        st = write_clause(sink, program->clauses[i]);
        if (st != DLX89_OK)
        {
            return st;
        }
    }
    return DLX89_OK;
}
