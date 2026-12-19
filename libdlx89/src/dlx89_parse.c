#include "dlx89.h"
#include <string.h>
/* dlx89_parse.c - recursive-descent parser and public dlx89_parse.
 *
 * The grammar is tiny:
 *
 *   document := clause*
 *   clause   := atom '.' | atom ':-' body '.'
 *   body     := atom (',' atom)*
 *   atom     := IDENT '(' [ term (',' term)* ] ')'
 *   term     := IDENT | STRING | INTEGER
 *
 * Lexical NFC validation already happened in the lexer. Structural validation
 * (fact groundness, head safety, limits) runs afterwards and lives in
 * dlx89_validate.c.
 */

#include "dlx89_priv.h"

#include <dlx89/lexer.h>

typedef struct dlx89_builder
{
    dlx89_program *prog;
    void *items;
    size_t count;
    size_t cap;
    size_t item_size;
} dlx89_builder;

typedef struct dlx89_parser
{
    dlx89_lexer *lex;
    dlx89_lexer_token tok;
    dlx89_program *prog;
    dlx89_error *error;
    const dlx89_limits *limits;
    size_t term_count;
} dlx89_parser;

GREEN_PURE
static size_t cap_double(size_t cap)
{
    return cap + cap;
}

static void fill_error(dlx89_error *error, dlx89_status status, dlx89_span span,
                       size_t index)
{
    if (error == NULL)
    {
        return;
    }
    error->status = status;
    error->span = span;
    error->index = index;
}

static dlx89_status syntax_error(dlx89_parser *ps, size_t index)
{
    fill_error(ps->error, DLX89_ESYNTAX, ps->tok.span, index);
    return DLX89_ESYNTAX;
}

static dlx89_status limit_error(dlx89_parser *ps, dlx89_span span, size_t index)
{
    fill_error(ps->error, DLX89_ELIMIT, span, index);
    return DLX89_ELIMIT;
}

GREEN_PURE
static int over_limit(size_t value, size_t limit)
{
    if (limit == 0)
    {
        return 0;
    }
    if (value > limit)
    {
        return 1;
    }
    return 0;
}

GREEN_PURE
static int limit_reached(size_t value, size_t limit)
{
    if (limit == 0)
    {
        return 0;
    }
    if (value >= limit)
    {
        return 1;
    }
    return 0;
}

GREEN_PURE
static dlx89_span zero_span(void)
{
    dlx89_span s;

    s.begin.byte = 0;
    s.begin.line = 0;
    s.begin.column = 0;
    s.end = s.begin;
    return s;
}

static dlx89_status parser_next(dlx89_parser *ps)
{
    dlx89_status st;

    st = dlx89_lexer_next(ps->lex, &ps->tok, ps->error);
    return st;
}

static void builder_init(dlx89_builder *b, dlx89_program *prog,
                         size_t item_size)
{
    b->prog = prog;
    b->items = NULL;
    b->count = 0;
    b->cap = 0;
    b->item_size = item_size;
}

static dlx89_status builder_grow(dlx89_builder *b)
{
    size_t cap;
    size_t bytes;
    size_t used;
    void *fresh;

    if (b->count < b->cap)
    {
        return DLX89_OK;
    }
    cap = b->cap;
    if (cap == 0)
    {
        cap = 4;
    }
    while (cap <= b->count)
    {
        cap = cap_double(cap);
    }
    bytes = cap * b->item_size;
    fresh = dlx89_priv_arena_alloc(b->prog, bytes);
    if (fresh == NULL)
    {
        return DLX89_ENOMEM;
    }
    used = b->count * b->item_size;
    if (b->count != 0)
    {
        memcpy(fresh, b->items, used);
    }
    b->items = fresh;
    b->cap = cap;
    return DLX89_OK;
}

static dlx89_status builder_push(dlx89_builder *b, void **out)
{
    dlx89_status st;

    st = builder_grow(b);
    if (st != DLX89_OK)
    {
        return st;
    }
    *out = (unsigned char *)b->items + b->count * b->item_size;
    b->count = b->count + 1;
    return DLX89_OK;
}

GREEN_PURE
static size_t term_limit(const dlx89_parser *ps, dlx89_term_kind kind)
{
    if (kind == DLX89_TERM_STRING)
    {
        return ps->limits->max_string_bytes;
    }
    return ps->limits->max_identifier_bytes;
}

static dlx89_status term_text(dlx89_parser *ps, dlx89_term *out,
                              dlx89_term_kind kind)
{
    const unsigned char *text;
    size_t len = 0;
    size_t limit;
    unsigned char *copy;
    dlx89_status st;

    text = dlx89_lexer_text(ps->lex, &ps->tok, &len);
    limit = term_limit(ps, kind);
    if (over_limit(len, limit) != 0)
    {
        st = limit_error(ps, ps->tok.span, 0);
        return st;
    }
    st = dlx89_priv_bytes_dup(ps->prog, text, len, &copy);
    if (st != DLX89_OK)
    {
        fill_error(ps->error, st, ps->tok.span, 0);
        return st;
    }
    out->kind = kind;
    out->name.data = copy;
    out->name.len = len;
    st = parser_next(ps);
    return st;
}

static dlx89_status term_integer(dlx89_parser *ps, dlx89_term *out)
{
    const unsigned char *text;
    size_t len;
    unsigned char *copy;
    dlx89_status st;

    text = dlx89_lexer_text(ps->lex, &ps->tok, &len);
    if (over_limit(len, ps->limits->max_integer_digits) != 0)
    {
        st = limit_error(ps, ps->tok.span, 0);
        return st;
    }
    st = dlx89_priv_bytes_dup(ps->prog, text, len, &copy);
    if (st != DLX89_OK)
    {
        fill_error(ps->error, st, ps->tok.span, 0);
        return st;
    }
    out->kind = DLX89_TERM_INTEGER;
    out->integer.negative = ps->tok.negative;
    out->integer.digits = copy;
    out->integer.len = len;
    st = parser_next(ps);
    return st;
}

static dlx89_status parse_term(dlx89_parser *ps, dlx89_term *out)
{
    dlx89_status st;

    ps->term_count = ps->term_count + 1;
    if (over_limit(ps->term_count, ps->limits->max_terms) != 0)
    {
        st = limit_error(ps, ps->tok.span, ps->term_count);
        return st;
    }
    out->span = ps->tok.span;
    out->name.data = NULL;
    out->name.len = 0;
    out->integer.negative = 0;
    out->integer.digits = NULL;
    out->integer.len = 0;
    if (ps->tok.kind == DLX89_TOK_IDENT)
    {
        st = term_text(ps, out, DLX89_TERM_VARIABLE);
        return st;
    }
    if (ps->tok.kind == DLX89_TOK_STRING)
    {
        st = term_text(ps, out, DLX89_TERM_STRING);
        return st;
    }
    if (ps->tok.kind == DLX89_TOK_INTEGER)
    {
        st = term_integer(ps, out);
        return st;
    }
    st = syntax_error(ps, 0);
    return st;
}

static dlx89_status push_term(dlx89_parser *ps, dlx89_builder *b)
{
    void *slot;
    dlx89_status st;

    st = builder_push(b, &slot);
    if (st != DLX89_OK)
    {
        return st;
    }
    st = parse_term(ps, (dlx89_term *)slot);
    return st;
}

static dlx89_status more_term(dlx89_parser *ps, dlx89_builder *b)
{
    dlx89_status st;

    st = parser_next(ps);
    if (st != DLX89_OK)
    {
        return st;
    }
    st = push_term(ps, b);
    return st;
}

static dlx89_status parse_term_list(dlx89_parser *ps, dlx89_builder *b)
{
    dlx89_status st;

    st = push_term(ps, b);
    if (st != DLX89_OK)
    {
        return st;
    }
    while (ps->tok.kind == DLX89_TOK_COMMA)
    {
        st = more_term(ps, b);
        if (st != DLX89_OK)
        {
            return st;
        }
    }
    return DLX89_OK;
}

static dlx89_status parse_atom(dlx89_parser *ps, dlx89_atom *out)
{
    dlx89_builder b;
    dlx89_status st;
    const unsigned char *text;
    size_t len;
    unsigned char *copy;
    dlx89_span close;

    out->predicate.data = NULL;
    out->predicate.len = 0;
    out->arity = 0;
    out->terms = NULL;
    out->span.begin = ps->tok.span.begin;
    if (ps->tok.kind != DLX89_TOK_IDENT)
    {
        st = syntax_error(ps, 0);
        return st;
    }
    text = dlx89_lexer_text(ps->lex, &ps->tok, &len);
    if (over_limit(len, ps->limits->max_identifier_bytes) != 0)
    {
        st = limit_error(ps, ps->tok.span, 0);
        return st;
    }
    st = dlx89_priv_bytes_dup(ps->prog, text, len, &copy);
    if (st != DLX89_OK)
    {
        fill_error(ps->error, st, ps->tok.span, 0);
        return st;
    }
    out->predicate.data = copy;
    out->predicate.len = len;
    st = parser_next(ps);
    if (st != DLX89_OK)
    {
        return st;
    }
    if (ps->tok.kind != DLX89_TOK_LPAREN)
    {
        st = syntax_error(ps, 0);
        return st;
    }
    st = parser_next(ps);
    if (st != DLX89_OK)
    {
        return st;
    }
    builder_init(&b, ps->prog, sizeof(dlx89_term));
    if (ps->tok.kind != DLX89_TOK_RPAREN)
    {
        st = parse_term_list(ps, &b);
        if (st != DLX89_OK)
        {
            return st;
        }
    }
    if (ps->tok.kind != DLX89_TOK_RPAREN)
    {
        st = syntax_error(ps, 0);
        return st;
    }
    if (over_limit(b.count, ps->limits->max_arity) != 0)
    {
        st = limit_error(ps, ps->tok.span, b.count);
        return st;
    }
    close = ps->tok.span;
    out->span.end = close.end;
    out->arity = b.count;
    out->terms = b.items;
    b.items = NULL;
    st = parser_next(ps);
    return st;
}

static dlx89_status push_atom(dlx89_parser *ps, dlx89_builder *b)
{
    void *slot;
    dlx89_status st;

    st = builder_push(b, &slot);
    if (st != DLX89_OK)
    {
        return st;
    }
    st = parse_atom(ps, (dlx89_atom *)slot);
    return st;
}

static dlx89_status more_atom(dlx89_parser *ps, dlx89_builder *b)
{
    dlx89_status st;

    st = parser_next(ps);
    if (st != DLX89_OK)
    {
        return st;
    }
    st = push_atom(ps, b);
    return st;
}

static dlx89_status parse_body(dlx89_parser *ps, dlx89_clause *clause)
{
    dlx89_builder b;
    dlx89_status st;

    builder_init(&b, ps->prog, sizeof(dlx89_atom));
    st = push_atom(ps, &b);
    if (st != DLX89_OK)
    {
        return st;
    }
    while (ps->tok.kind == DLX89_TOK_COMMA)
    {
        st = more_atom(ps, &b);
        if (st != DLX89_OK)
        {
            return st;
        }
    }
    if (over_limit(b.count, ps->limits->max_body_atoms) != 0)
    {
        st = limit_error(ps, ps->tok.span, b.count);
        return st;
    }
    clause->body = b.items;
    clause->body_count = b.count;
    b.items = NULL;
    return DLX89_OK;
}

static dlx89_status finish_fact(dlx89_parser *ps, dlx89_clause *c)
{
    dlx89_status st;

    c->is_rule = 0;
    c->span.end = ps->tok.span.end;
    st = parser_next(ps);
    return st;
}

static dlx89_status finish_rule(dlx89_parser *ps, dlx89_clause *c)
{
    dlx89_status st;

    c->span.end = ps->tok.span.end;
    st = parser_next(ps);
    return st;
}

static dlx89_status parse_clause(dlx89_parser *ps)
{
    dlx89_clause *c;
    dlx89_status st;

    if (limit_reached(ps->prog->clause_count, ps->limits->max_clauses) != 0)
    {
        st = limit_error(ps, ps->tok.span, ps->prog->clause_count);
        return st;
    }
    st = dlx89_priv_clause_append(ps->prog, &c);
    if (st != DLX89_OK)
    {
        fill_error(ps->error, st, ps->tok.span, 0);
        return st;
    }
    st = parse_atom(ps, &c->head);
    if (st != DLX89_OK)
    {
        return st;
    }
    c->span.begin = c->head.span.begin;
    if (ps->tok.kind == DLX89_TOK_DOT)
    {
        st = finish_fact(ps, c);
        return st;
    }
    if (ps->tok.kind != DLX89_TOK_COLON_DASH)
    {
        st = syntax_error(ps, 0);
        return st;
    }
    c->is_rule = 1;
    st = parser_next(ps);
    if (st != DLX89_OK)
    {
        return st;
    }
    st = parse_body(ps, c);
    if (st != DLX89_OK)
    {
        return st;
    }
    if (ps->tok.kind != DLX89_TOK_DOT)
    {
        st = syntax_error(ps, 0);
        return st;
    }
    st = finish_rule(ps, c);
    return st;
}

dlx89_status dlx89_priv_parse(const void *data, size_t size,
                              const dlx89_alloc *alloc,
                              const dlx89_limits *limits, dlx89_error *error,
                              dlx89_program **out)
{
    dlx89_lexer *lex;
    dlx89_program *prog;
    dlx89_parser ps;
    dlx89_status st;

    *out = NULL;
    if (over_limit(size, limits->max_input_bytes) != 0)
    {
        fill_error(error, DLX89_ELIMIT, zero_span(), 0);
        return DLX89_ELIMIT;
    }
    lex = NULL;
    st = dlx89_lexer_open(&lex, data, size, alloc, error);
    if (st != DLX89_OK)
    {
        return st;
    }
    st = dlx89_priv_program_new(alloc, &prog);
    if (st != DLX89_OK)
    {
        dlx89_lexer_close(lex);
        return st;
    }
    ps.lex = lex;
    ps.prog = prog;
    ps.error = error;
    ps.limits = limits;
    ps.term_count = 0;
    st = parser_next(&ps);
    while (st == DLX89_OK)
    {
        if (ps.tok.kind == DLX89_TOK_EOF)
        {
            break;
        }
        st = parse_clause(&ps);
    }
    dlx89_lexer_close(lex);
    if (st != DLX89_OK)
    {
        dlx89_priv_program_free(prog);
        return st;
    }
    *out = prog;
    return DLX89_OK;
}

static void use_defaults(dlx89_limits *defaults, const dlx89_limits **limits)
{
    dlx89_limits_default(defaults);
    *limits = defaults;
}

static void set_limits(const dlx89_limits **dst, const dlx89_limits *src)
{
    *dst = src;
}

static void resolve_options(const dlx89_options *options,
                            const dlx89_alloc **alloc,
                            const dlx89_limits **limits, dlx89_limits *defaults)
{
    *alloc = NULL;
    *limits = NULL;
    if (options == NULL)
    {
        use_defaults(defaults, limits);
        return;
    }
    *alloc = &options->alloc;
    if (options->limits != NULL)
    {
        set_limits(limits, options->limits);
        return;
    }
    dlx89_limits_default(defaults);
    *limits = defaults;
}

static void set_alloc(dlx89_options *options, const dlx89_alloc *alloc)
{
    if (alloc == NULL)
    {
        return;
    }
    options->alloc = *alloc;
}

dlx89_status dlx89_parse_ex(dlx89_program **out, const void *data, size_t size,
                            const dlx89_options *options, dlx89_error *error)
{
    dlx89_limits defaults;
    const dlx89_limits *limits;
    const dlx89_alloc *alloc;
    dlx89_program *prog;
    dlx89_status st;

    if (out == NULL)
    {
        return DLX89_EINVAL;
    }
    *out = NULL;
    alloc = NULL;
    limits = NULL;
    resolve_options(options, &alloc, &limits, &defaults);
    prog = NULL;
    st = dlx89_priv_parse(data, size, alloc, limits, error, &prog);
    if (st != DLX89_OK)
    {
        return st;
    }
    st = dlx89_priv_validate(prog, error);
    if (st != DLX89_OK)
    {
        dlx89_priv_program_free(prog);
        return st;
    }
    *out = prog;
    return DLX89_OK;
}

dlx89_status dlx89_parse(dlx89_program **out, const void *data, size_t size,
                         const dlx89_alloc *alloc, dlx89_error *error)
{
    dlx89_options options;
    dlx89_status st;

    dlx89_options_init(&options);
    set_alloc(&options, alloc);
    st = dlx89_parse_ex(out, data, size, &options, error);
    return st;
}
