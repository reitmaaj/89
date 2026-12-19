#include "pmr89_priv.h"
#include <pmr89.h>
#include <pmr89/text.h>
#include <string89.h>

#include <limits.h>
#include <stdlib.h>
#include <unicode89.h>
#include <unicode89/identifier.h>
#include <unicode89/normalize.h>

typedef struct parser
{
    const unsigned char *source;
    size_t size;
    size_t pos;
    pmr89_text_symbols *symbols;
    pmr89_priv_table vars;
    pmr89_text_diagnostic *diagnostic;
} parser;

typedef struct atoms
{
    pmr89_atom *items;
    size_t count;
    size_t capacity;
} atoms;

static pmr89_status fail(parser *p, pmr89_status st, size_t start, size_t end,
                         const char *code, const char *message)
{
    pmr89_text_diagnostic *d;
    size_t i;

    d = p->diagnostic;
    if (d != NULL)
    {
        d->status = st;
        d->offset = start;
        d->end_offset = end;
        d->line = 1;
        d->column = 1;
        for (i = 0; i < start; ++i)
        {
            if (p->source[i] == 0x0a)
            {
                ++d->line;
                d->column = 1;
            }
            else
            {
                ++d->column;
            }
        }
        d->code = code;
        d->message = message;
    }
    return st;
}

static pmr89_status syntax(parser *p, const char *code, const char *message)
{
    return fail(p, PMR89_ESYNTAX, p->pos, p->pos, code, message);
}

static void skip_ws(parser *p)
{
    unsigned char c;

    while (p->pos < p->size)
    {
        c = p->source[p->pos];
        if (c != 0x20 && c != 0x09 && c != 0x0a && c != 0x0d)
        {
            break;
        }
        ++p->pos;
    }
}

static int take(parser *p, unsigned char c)
{
    skip_ws(p);
    if (p->pos < p->size && p->source[p->pos] == c)
    {
        ++p->pos;
        return 1;
    }
    return 0;
}

static int arrow(parser *p)
{
    skip_ws(p);
    if (p->size - p->pos >= 2 && p->source[p->pos] == '-' &&
        p->source[p->pos + 1] == '>')
    {
        p->pos += 2;
        return 1;
    }
    return 0;
}

static pmr89_status normalization_error(int rc)
{
    if (rc == UNICODE89_EUTF8)
    {
        return PMR89_EUTF8;
    }
    if (rc == UNICODE89_EOVERFLOW)
    {
        return PMR89_EOVERFLOW;
    }
    return PMR89_EINTERNAL;
}

static pmr89_status normalize(const unsigned char *s, size_t n, string89 *out)
{
    size_t wn;
    size_t nn;
    unicode89_cp *work;
    unsigned char *bytes;
    int rc;
    string89_view view;
    pmr89_status st;

    rc = unicode89_normalize_work_bound(s, n, &wn);
    if (rc < 0)
    {
        return normalization_error(rc);
    }
    if (wn > PMR89_PRIV_SIZE_MAX / sizeof(*work))
    {
        return PMR89_EOVERFLOW;
    }
    work = wn == 0 ? NULL : malloc(wn * sizeof(*work));
    if (wn != 0 && work == NULL)
    {
        return PMR89_ENOMEM;
    }
    rc = unicode89_normalize_ex(0, s, n, NULL, 0, work, wn);
    if (rc < 0)
    {
        free(work);
        return normalization_error(rc);
    }
    nn = (size_t)rc;
    bytes = nn == 0 ? NULL : malloc(nn);
    if (nn != 0 && bytes == NULL)
    {
        free(work);
        return PMR89_ENOMEM;
    }
    rc = unicode89_normalize_ex(0, s, n, bytes, nn, work, wn);
    free(work);
    if (rc < 0 || (size_t)rc != nn)
    {
        free(bytes);
        return normalization_error(rc);
    }
    view.data = bytes;
    view.len = nn;
    st = pmr89_priv_string_status(string89_from_view(out, NULL, view));
    free(bytes);
    return st;
}

static pmr89_status identifier(parser *p, string89 *out)
{
    size_t start;
    size_t next;
    unicode89_cp cp;
    int first;

    skip_ws(p);
    start = p->pos;
    first = 1;
    while (p->pos < p->size)
    {
        if (unicode89_utf8_decode(p->source, p->size, p->pos, &cp, &next) !=
            UNICODE89_OK)
        {
            return PMR89_EUTF8;
        }
        if (first ? !unicode89_identifier_xid_start(cp)
                  : !unicode89_identifier_xid_continue(cp))
        {
            break;
        }
        p->pos = next;
        first = 0;
    }
    if (first)
    {
        return syntax(p, "expected-identifier", "expected identifier");
    }
    return normalize(p->source + start, p->pos - start, out);
}

static int hex(unsigned char c)
{
    if (c >= '0' && c <= '9')
        return (int)(c - '0');
    if (c >= 'a' && c <= 'f')
        return (int)(c - 'a') + 10;
    if (c >= 'A' && c <= 'F')
        return (int)(c - 'A') + 10;
    return -1;
}

static pmr89_status u4(parser *p, unsigned int *out)
{
    unsigned int v;
    size_t i;
    int h;

    v = 0;
    for (i = 0; i < 4; ++i)
    {
        if (p->pos == p->size || (h = hex(p->source[p->pos])) < 0)
        {
            return syntax(p, "invalid-escape", "expected four hex digits");
        }
        ++p->pos;
        v = v * 16U + (unsigned int)h;
    }
    *out = v;
    return PMR89_OK;
}

static pmr89_status escape(parser *p, unicode89_cp *cp)
{
    unsigned int a = 0;
    unsigned int b = 0;
    pmr89_status st;
    unsigned char c;

    if (p->pos == p->size)
    {
        return syntax(p, "invalid-escape", "unterminated escape");
    }
    c = p->source[p->pos++];
    switch (c)
    {
    case '"':
    case '\\':
    case '/':
        *cp = c;
        return PMR89_OK;
    case 'b':
        *cp = 8;
        return PMR89_OK;
    case 'f':
        *cp = 12;
        return PMR89_OK;
    case 'n':
        *cp = 10;
        return PMR89_OK;
    case 'r':
        *cp = 13;
        return PMR89_OK;
    case 't':
        *cp = 9;
        return PMR89_OK;
    case 'u':
        st = u4(p, &a);
        if (st != PMR89_OK)
            return st;
        if (unicode89_utf16_is_high_surrogate(a))
        {
            if (p->size - p->pos < 2 || p->source[p->pos] != '\\' ||
                p->source[p->pos + 1] != 'u')
            {
                return syntax(p, "invalid-surrogate", "expected low surrogate");
            }
            p->pos += 2;
            st = u4(p, &b);
            if (st != PMR89_OK)
                return st;
            if (!unicode89_utf16_decode_pair(a, b, cp))
            {
                return syntax(p, "invalid-surrogate", "invalid surrogate pair");
            }
        }
        else if (unicode89_utf16_is_low_surrogate(a))
        {
            return syntax(p, "invalid-surrogate", "unpaired low surrogate");
        }
        else
        {
            *cp = (unicode89_cp)a;
        }
        return PMR89_OK;
    default:
        return syntax(p, "invalid-escape", "unknown string escape");
    }
}

static pmr89_status string_literal(parser *p, string89 *out)
{
    string89_buf buf;
    pmr89_status st;
    unicode89_cp cp = 0;
    size_t next = 0;
    int closed;

    string89_buf_init(&buf);
    ++p->pos; /* opening quote */
    st = PMR89_OK;
    closed = 0;
    while (p->pos < p->size && st == PMR89_OK)
    {
        if (p->source[p->pos] == '"')
        {
            ++p->pos;
            closed = 1;
            break;
        }
        if (p->source[p->pos] == '\\')
        {
            ++p->pos;
            st = escape(p, &cp);
        }
        else
        {
            if (unicode89_utf8_decode(p->source, p->size, p->pos, &cp, &next) !=
                UNICODE89_OK)
            {
                st = PMR89_EUTF8;
                break;
            }
            if (cp < 32U)
            {
                st = syntax(p, "raw-control", "unescaped control in string");
                break;
            }
            p->pos = next;
        }
        if (st == PMR89_OK)
        {
            st = pmr89_priv_string_status(
                string89_buf_append_cp(&buf, NULL, cp));
        }
    }
    if (st == PMR89_OK)
    {
        st = closed
                 ? pmr89_priv_string_status(string89_take(out, &buf))
                 : syntax(p, "unterminated-string", "expected closing quote");
    }
    string89_buf_free(&buf, NULL);
    return st;
}

static int digit(unsigned char c) { return c >= '0' && c <= '9'; }

static pmr89_status integer_literal(parser *p, string89 *out)
{
    size_t start;
    int negative;
    string89_buf buf;
    string89_view v;
    pmr89_status st;

    negative = p->source[p->pos] == '-';
    if (negative || p->source[p->pos] == '+')
        ++p->pos;
    start = p->pos;
    while (p->pos < p->size && digit(p->source[p->pos]))
        ++p->pos;
    if (start == p->pos)
    {
        return syntax(p, "expected-integer", "expected decimal digits");
    }
    while (p->pos - start > 1 && p->source[start] == '0')
        ++start;
    if (p->source[start] == '0')
        negative = 0;
    string89_buf_init(&buf);
    st = negative ? pmr89_priv_append_ascii(&buf, "-") : PMR89_OK;
    v.data = p->source + start;
    v.len = p->pos - start;
    if (st == PMR89_OK)
        st = pmr89_priv_string_status(string89_buf_append(&buf, NULL, v));
    if (st == PMR89_OK)
        st = pmr89_priv_string_status(string89_take(out, &buf));
    string89_buf_free(&buf, NULL);
    return st;
}

/* rhs disallows newly introduced variables. */
static pmr89_status term(parser *p, int rhs, pmr89_term *out)
{
    string89 name;
    pmr89_status st;
    size_t index = 0;
    size_t old;
    size_t start;
    unsigned char c;
    pmr89_priv_kind kind;
    pmr89_priv_table *table;

    skip_ws(p);
    if (p->pos == p->size)
        return syntax(p, "expected-term", "expected term");
    start = p->pos;
    c = p->source[p->pos];
    string89_init(&name);
    if (c == '"')
    {
        kind = PMR89_PRIV_STRING;
        st = string_literal(p, &name);
    }
    else if (digit(c) || c == '+' || c == '-')
    {
        kind = PMR89_PRIV_INTEGER;
        st = integer_literal(p, &name);
    }
    else
    {
        kind = PMR89_PRIV_NAME;
        st = identifier(p, &name);
    }
    if (st == PMR89_OK)
    {
        table = kind == PMR89_PRIV_NAME ? &p->vars : &p->symbols->constants;
        old = table->count;
        st = pmr89_priv_intern(table, kind, 0, string89_view_of(&name),
                               kind == PMR89_PRIV_NAME
                                   ? (unsigned long)(-(LONG_MIN + 1))
                                   : (unsigned long)LONG_MAX,
                               &index);
        if (st == PMR89_OK)
        {
            if (kind == PMR89_PRIV_NAME && rhs && index >= old)
            {
                st = fail(p, PMR89_ERULE, start, p->pos, "unbound-variable",
                          "right-side variable must occur on the left");
            }
            else if (kind == PMR89_PRIV_NAME)
            {
                *out = -(pmr89_term)index - 1;
            }
            else
            {
                *out = (pmr89_term)index;
            }
        }
    }
    string89_free(&name, NULL);
    return st;
}

static pmr89_status atom(parser *p, int rhs, pmr89_atom *out)
{
    pmr89_status st;
    string89 name;
    pmr89_term *terms;
    pmr89_term value = 0;
    size_t count;
    size_t capacity;
    size_t index = 0;
    void *mem = NULL;

    terms = NULL;
    count = 0;
    capacity = 0;
    string89_init(&name);
    st = identifier(p, &name);
    if (st == PMR89_OK && !take(p, '('))
        st = syntax(p, "expected-lparen", "expected '('");
    if (st == PMR89_OK && !take(p, ')'))
    {
        do
        {
            st = term(p, rhs, &value);
            if (st != PMR89_OK)
                break;
            st = pmr89_priv_reserve(terms, count, sizeof(*terms), &capacity,
                                    &mem);
            if (st != PMR89_OK)
                break;
            terms = mem;
            terms[count++] = value;
        } while (take(p, ','));
        if (st == PMR89_OK && !take(p, ')'))
            st = syntax(p, "expected-rparen", "expected ')'");
    }
    if (st == PMR89_OK)
        st = pmr89_priv_intern(&p->symbols->predicates, PMR89_PRIV_NAME, count,
                               string89_view_of(&name), ULONG_MAX, &index);
    if (st == PMR89_OK)
    {
        out->predicate = (unsigned long)index;
        out->arity = count;
        out->terms = terms;
    }
    else
    {
        free(terms);
    }
    string89_free(&name, NULL);
    return st;
}

/* Parse a nonempty multiset; caller recognizes empty sides. */
static pmr89_status multiset(parser *p, int rhs, atoms *side)
{
    pmr89_status st;
    void *mem = NULL;

    do
    {
        st = pmr89_priv_reserve(side->items, side->count, sizeof(*side->items),
                                &side->capacity, &mem);
        if (st != PMR89_OK)
            return st;
        side->items = mem;
        st = atom(p, rhs, &side->items[side->count]);
        if (st != PMR89_OK)
            return st;
        ++side->count;
    } while (take(p, ','));
    return PMR89_OK;
}

static pmr89_status statement(parser *p, pmr89_text_document *doc, atoms *facts)
{
    atoms lhs = {NULL, 0, 0};
    atoms rhs = {NULL, 0, 0};
    pmr89_status st;
    int is_rule;
    void *mem = NULL;
    pmr89_rule *rule;
    size_t start;

    start = p->pos;
    is_rule = arrow(p);
    st = is_rule ? PMR89_OK : multiset(p, 0, &lhs);
    if (st == PMR89_OK && !is_rule)
        is_rule = arrow(p);
    if (st == PMR89_OK && is_rule)
    {
        if (!take(p, '.'))
        {
            st = multiset(p, 1, &rhs);
            if (st == PMR89_OK && !take(p, '.'))
                st = syntax(p, "expected-period", "expected '.'");
        }
        if (st == PMR89_OK)
            st = pmr89_priv_reserve(doc->rules, doc->count, sizeof(*doc->rules),
                                    &doc->capacity, &mem);
        if (st == PMR89_OK)
        {
            doc->rules = mem;
            rule = &doc->rules[doc->count++];
            rule->nvars = p->vars.count;
            rule->lhs = lhs.items;
            rule->nlhs = lhs.count;
            rule->rhs = rhs.items;
            rule->nrhs = rhs.count;
            lhs.items = NULL;
            lhs.count = 0;
            rhs.items = NULL;
            rhs.count = 0;
        }
    }
    else if (st == PMR89_OK)
    {
        if (lhs.count != 1)
            st = syntax(p, "expected-arrow", "expected '->' after multiset");
        else if (!take(p, '.'))
            st = syntax(p, "expected-period", "expected '.' or '->'");
        else if (p->vars.count != 0)
            st = fail(p, PMR89_ERULE, start, p->pos, "nonground-fact",
                      "standalone facts must be ground");
        if (st == PMR89_OK)
            st = pmr89_priv_reserve(facts->items, facts->count,
                                    sizeof(*facts->items), &facts->capacity,
                                    &mem);
        if (st == PMR89_OK)
        {
            facts->items = mem;
            facts->items[facts->count++] = lhs.items[0];
            lhs.count = 0;
        }
    }
    pmr89_priv_atoms_free(lhs.items, lhs.count);
    pmr89_priv_atoms_free(rhs.items, rhs.count);
    pmr89_priv_table_truncate(&p->vars, 0);
    return st;
}

pmr89_status pmr89_text_parse(pmr89_text_symbols *symbols,
                              const unsigned char *source, size_t size,
                              pmr89_text_document **out,
                              pmr89_text_diagnostic *diagnostic)
{
    parser p;
    pmr89_text_document *doc;
    pmr89_status st;
    size_t np;
    size_t nc;
    size_t i;
    size_t next;
    atoms facts = {NULL, 0, 0};
    pmr89_fact *initial;

    p.source = source;
    p.size = size;
    p.pos = 0;
    p.symbols = symbols;
    p.vars.items = NULL;
    p.vars.count = 0;
    p.vars.capacity = 0;
    p.diagnostic = diagnostic;
    if (symbols == NULL || out == NULL || (source == NULL && size != 0))
        return fail(&p, PMR89_EINVAL, 0, 0, "invalid-argument",
                    "invalid argument");
    if (diagnostic != NULL)
        diagnostic->status = PMR89_OK;
    /* Validate the entire source, including text after a syntax error. */
    i = 0;
    while (i < size)
    {
        if (unicode89_utf8_decode(source, size, i, NULL, &next) != UNICODE89_OK)
            return fail(&p, PMR89_EUTF8, i, i + 1, "invalid-utf8",
                        "malformed UTF-8");
        i = next;
    }
    doc = malloc(sizeof(*doc));
    if (doc == NULL)
        return fail(&p, PMR89_ENOMEM, 0, 0, "out-of-memory",
                    "allocation failed");
    doc->state = NULL;
    doc->rules = NULL;
    doc->count = 0;
    doc->capacity = 0;
    np = symbols->predicates.count;
    nc = symbols->constants.count;
    st = PMR89_OK;
    skip_ws(&p);
    while (p.pos < size && st == PMR89_OK)
    {
        st = statement(&p, doc, &facts);
        skip_ws(&p);
    }
    initial = NULL;
    if (st == PMR89_OK && facts.count != 0)
    {
        if (facts.count > PMR89_PRIV_SIZE_MAX / sizeof(*initial))
            st = PMR89_EOVERFLOW;
        else
        {
            initial = malloc(facts.count * sizeof(*initial));
            if (initial == NULL)
                st = PMR89_ENOMEM;
        }
    }
    if (st == PMR89_OK)
    {
        for (i = 0; i < facts.count; ++i)
        {
            initial[i].atom = facts.items[i];
            initial[i].count = 1;
        }
        st = pmr89_state_new(initial, facts.count, &doc->state);
    }
    free(initial);
    pmr89_priv_atoms_free(facts.items, facts.count);
    pmr89_priv_table_free(&p.vars);
    if (st != PMR89_OK)
    {
        pmr89_text_document_free(doc);
        pmr89_priv_table_truncate(&symbols->predicates, np);
        pmr89_priv_table_truncate(&symbols->constants, nc);
        if (diagnostic != NULL && diagnostic->status == PMR89_OK)
            fail(&p, st, p.pos, p.pos, "parse-failure",
                 "could not construct document");
        return st;
    }
    *out = doc;
    if (diagnostic != NULL)
        fail(&p, PMR89_OK, size, size, "ok", "success");
    return PMR89_OK;
}
