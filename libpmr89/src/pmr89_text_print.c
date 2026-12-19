#include "pmr89_priv.h"
#include <pmr89.h>
#include <pmr89/text.h>
#include <string89.h>

#include <limits.h>
#include <stdlib.h>
#include <unicode89.h>

typedef struct printing
{
    const pmr89_text_symbols *symbols;
    string89_buf *buf;
    size_t *names;
    size_t nvars;
    size_t next_var;
    int lhs;
} printing;

typedef struct printed_fact
{
    string89 text;
    size_t count;
} printed_fact;

static pmr89_status ascii(printing *p, const char *s)
{
    return pmr89_priv_append_ascii(p->buf, s);
}

static pmr89_status spelling(printing *p, const string89 *s)
{
    return pmr89_priv_string_status(
        string89_buf_append(p->buf, NULL, string89_view_of(s)));
}

static pmr89_status number(printing *p, size_t n)
{
    /* Decimal conversion without C99 %zu or a fixed machine-width assumption.
     */
    char digits[sizeof(size_t) * CHAR_BIT + 1];
    size_t i;

    i = sizeof(digits) - 1;
    digits[i] = '\0';
    do
    {
        digits[--i] = (char)('0' + (int)(n % 10));
        n /= 10;
    } while (n != 0);
    return ascii(p, digits + i);
}

static pmr89_status quoted(printing *p, const string89 *s)
{
    static const char hex[] = "0123456789abcdef";
    size_t pos;
    size_t next;
    unicode89_cp cp;
    pmr89_status st;
    char escaped[7] = "\\u0000";

    st = ascii(p, "\"");
    pos = 0;
    while (pos < s->len && st == PMR89_OK)
    {
        if (unicode89_utf8_decode(s->data, s->len, pos, &cp, &next) !=
            UNICODE89_OK)
            return PMR89_EUTF8;
        pos = next;
        switch (cp)
        {
        case '"':
            st = ascii(p, "\\\"");
            break;
        case '\\':
            st = ascii(p, "\\\\");
            break;
        case 8:
            st = ascii(p, "\\b");
            break;
        case 9:
            st = ascii(p, "\\t");
            break;
        case 10:
            st = ascii(p, "\\n");
            break;
        case 12:
            st = ascii(p, "\\f");
            break;
        case 13:
            st = ascii(p, "\\r");
            break;
        default:
            if (cp < 32U)
            {
                escaped[4] = hex[cp / 16U];
                escaped[5] = hex[cp % 16U];
                st = ascii(p, escaped);
            }
            else
                st = pmr89_priv_string_status(
                    string89_buf_append_cp(p->buf, NULL, cp));
        }
    }
    if (st == PMR89_OK)
        st = ascii(p, "\"");
    return st;
}

static pmr89_status term(printing *p, pmr89_term t)
{
    unsigned long index;
    const pmr89_priv_symbol *s;
    size_t i;
    pmr89_status st;

    if (t >= 0)
    {
        index = (unsigned long)t;
        if (index >= p->symbols->constants.count)
            return PMR89_EINVAL;
        s = &p->symbols->constants.items[(size_t)index];
        return s->kind == PMR89_PRIV_STRING ? quoted(p, &s->spelling)
                                            : spelling(p, &s->spelling);
    }
    index = (unsigned long)(-(t + 1));
    if (index >= p->nvars)
        return PMR89_ERULE;
    i = (size_t)index;
    if (p->names[i] == PMR89_PRIV_SIZE_MAX)
    {
        if (!p->lhs)
            return PMR89_ERULE;
        p->names[i] = p->next_var++;
    }
    st = ascii(p, "V");
    return st == PMR89_OK ? number(p, p->names[i]) : st;
}

static pmr89_status atom(printing *p, const pmr89_atom *a)
{
    const pmr89_priv_symbol *s;
    size_t i;
    pmr89_status st;

    if (a->predicate >= p->symbols->predicates.count ||
        (a->arity != 0 && a->terms == NULL))
        return PMR89_EINVAL;
    s = &p->symbols->predicates.items[(size_t)a->predicate];
    if (s->arity != a->arity)
        return PMR89_EINVAL;
    st = spelling(p, &s->spelling);
    if (st == PMR89_OK)
        st = ascii(p, "(");
    for (i = 0; i < a->arity && st == PMR89_OK; ++i)
    {
        if (i != 0)
            st = ascii(p, ", ");
        if (st == PMR89_OK)
            st = term(p, a->terms[i]);
    }
    if (st == PMR89_OK)
        st = ascii(p, ")");
    return st;
}

static pmr89_status multiset(printing *p, const pmr89_atom *atoms, size_t n)
{
    size_t i;
    pmr89_status st;

    if (n != 0 && atoms == NULL)
        return PMR89_EINVAL;
    st = PMR89_OK;
    for (i = 0; i < n && st == PMR89_OK; ++i)
    {
        if (i != 0)
            st = ascii(p, ", ");
        if (st == PMR89_OK)
            st = atom(p, &atoms[i]);
    }
    return st;
}

static pmr89_status rule(printing *p, const pmr89_rule *r)
{
    pmr89_status st;
    size_t i;

    if (r == NULL)
        return PMR89_EINVAL;
    if (r->nvars > PMR89_PRIV_SIZE_MAX / sizeof(*p->names))
        return PMR89_EOVERFLOW;
    p->names = r->nvars == 0 ? NULL : malloc(r->nvars * sizeof(*p->names));
    if (r->nvars != 0 && p->names == NULL)
        return PMR89_ENOMEM;
    p->nvars = r->nvars;
    p->next_var = 0;
    p->lhs = 1;
    for (i = 0; i < p->nvars; ++i)
        p->names[i] = PMR89_PRIV_SIZE_MAX;
    st = multiset(p, r->lhs, r->nlhs);
    if (st == PMR89_OK && p->next_var != p->nvars)
        st = PMR89_ERULE;
    p->lhs = 0;
    if (st == PMR89_OK && r->nlhs != 0)
        st = ascii(p, " ");
    if (st == PMR89_OK)
        st = ascii(p, "->");
    if (st == PMR89_OK)
        st = ascii(p, " ");
    if (st == PMR89_OK)
        st = multiset(p, r->rhs, r->nrhs);
    if (st == PMR89_OK)
        st = ascii(p, ".\n");
    free(p->names);
    p->names = NULL;
    p->nvars = 0;
    return st;
}

static int fact_compare(const void *a, const void *b)
{
    const printed_fact *x;
    const printed_fact *y;

    x = a;
    y = b;
    return string89_view_compare(string89_view_of(&x->text),
                                 string89_view_of(&y->text));
}

static pmr89_status state(printing *p, const pmr89_state *s)
{
    size_t n;
    size_t i;
    size_t j;
    size_t total;
    size_t len;
    const pmr89_fact *facts;
    printed_fact *lines;
    string89_buf tmp;
    string89_buf *target;
    pmr89_status st;

    if (s == NULL)
        return PMR89_EINVAL;
    facts = pmr89_state_facts(s, &n);
    if (n == 0)
        return PMR89_OK;
    if (n > PMR89_PRIV_SIZE_MAX / sizeof(*lines))
        return PMR89_EOVERFLOW;
    lines = malloc(n * sizeof(*lines));
    if (lines == NULL)
        return PMR89_ENOMEM;
    for (i = 0; i < n; ++i)
        string89_init(&lines[i].text);
    string89_buf_init(&tmp);
    target = p->buf;
    p->buf = &tmp;
    total = target->len;
    st = PMR89_OK;
    for (i = 0; i < n && st == PMR89_OK; ++i)
    {
        st = atom(p, &facts[i].atom);
        if (st == PMR89_OK)
            st = ascii(p, ".\n");
        if (st == PMR89_OK)
            st = pmr89_priv_string_status(string89_take(&lines[i].text, &tmp));
        if (st == PMR89_OK)
        {
            len = lines[i].text.len;
            lines[i].count = facts[i].count;
            if (len == 0)
                st = PMR89_EINTERNAL;
            else if (lines[i].count > (PMR89_PRIV_SIZE_MAX - total) / len)
                st = PMR89_EOVERFLOW;
            else
                total += len * lines[i].count;
        }
    }
    p->buf = target;
    string89_buf_free(&tmp, NULL);
    if (st == PMR89_OK)
        st =
            pmr89_priv_string_status(string89_buf_reserve(target, NULL, total));
    if (st == PMR89_OK)
    {
        qsort(lines, n, sizeof(*lines), fact_compare);
        for (i = 0; i < n && st == PMR89_OK; ++i)
            for (j = 0; j < lines[i].count && st == PMR89_OK; ++j)
                st = spelling(p, &lines[i].text);
    }
    for (i = 0; i < n; ++i)
        string89_free(&lines[i].text, NULL);
    free(lines);
    return st;
}

static int init(printing *p, const pmr89_text_symbols *symbols,
                string89_buf *buf, const string89 *out)
{
    if (symbols == NULL || out == NULL || out->data != NULL || out->len != 0)
        return 0;
    string89_buf_init(buf);
    p->symbols = symbols;
    p->buf = buf;
    p->names = NULL;
    p->nvars = 0;
    p->next_var = 0;
    p->lhs = 0;
    return 1;
}

static pmr89_status finish(string89_buf *buf, string89 *out, pmr89_status st)
{
    if (st == PMR89_OK)
        st = pmr89_priv_string_status(string89_take(out, buf));
    string89_buf_free(buf, NULL);
    return st;
}

pmr89_status pmr89_text_print_state(const pmr89_text_symbols *symbols,
                                    const pmr89_state *s, string89 *out)
{
    printing p;
    string89_buf buf;

    if (!init(&p, symbols, &buf, out))
        return PMR89_EINVAL;
    return finish(&buf, out, state(&p, s));
}

pmr89_status pmr89_text_print_rule(const pmr89_text_symbols *symbols,
                                   const pmr89_rule *r, string89 *out)
{
    printing p;
    string89_buf buf;

    if (!init(&p, symbols, &buf, out))
        return PMR89_EINVAL;
    return finish(&buf, out, rule(&p, r));
}

pmr89_status pmr89_text_print_document(const pmr89_text_symbols *symbols,
                                       const pmr89_text_document *doc,
                                       string89 *out)
{
    printing p;
    string89_buf buf;
    pmr89_status st;
    size_t i;

    if (doc == NULL || !init(&p, symbols, &buf, out))
        return PMR89_EINVAL;
    st = state(&p, doc->state);
    if (st == PMR89_OK && doc->count != 0 && buf.len != 0)
        st = ascii(&p, "\n");
    for (i = 0; i < doc->count && st == PMR89_OK; ++i)
        st = rule(&p, &doc->rules[i]);
    return finish(&buf, out, st);
}
