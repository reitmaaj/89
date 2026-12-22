#include <pmr89.h>
#include <pmr89/text.h>
#include <string89.h>

#include <assert.h>
#include <stdio.h>
#include <string.h>

static pmr89_status parse(pmr89_text_symbols *symbols, const char *s,
                          pmr89_text_document **doc)
{
    return pmr89_text_parse(symbols, (const unsigned char *)s, strlen(s), doc,
                            NULL);
}

static int equal(const string89 *a, const char *b)
{
    return a->len == strlen(b) &&
           (a->len == 0 || memcmp(a->data, b, a->len) == 0);
}

static void canonical(void)
{
    static const char input[] =
        "value(+0042). value(42). value(\"42\").\r\n"
        "value(-000). value(-000000123456789012345678901234567890).\n"
        "p(\"\\u0000\\b\\t\\n\\f\\r\\\"\\\\\\/\\uD83D\\uDE00\").\n"
        "coin(\"player\"). coin(\"player\"). ready().\n"
        "coin(person),coin(person)->ticket(person).\n"
        "ready()->. -> ready(). -> .";
    static const char expected[] =
        "coin(\"player\").\ncoin(\"player\").\n"
        "p(\"\\u0000\\b\\t\\n\\f\\r\\\"\\\\/\360\237\230\200\").\n"
        "ready().\nvalue(\"42\").\n"
        "value(-123456789012345678901234567890).\nvalue(0).\n"
        "value(42).\nvalue(42).\n\n"
        "coin(V0), coin(V0) -> ticket(V0).\n"
        "ready() -> .\n-> ready().\n-> .\n";
    pmr89_text_symbols *s;
    pmr89_text_symbols *other;
    pmr89_text_document *doc;
    pmr89_text_document *reparsed;
    string89 result;
    string89 second;
    const pmr89_fact *facts;
    size_t n;
    size_t i;
    size_t copies;

    assert(pmr89_text_symbols_new(&s) == PMR89_OK);
    assert(parse(s, input, &doc) == PMR89_OK);
    facts = pmr89_state_facts(pmr89_text_document_state(doc), &n);
    assert(n == 7);
    copies = 0;
    for (i = 0; i < n; ++i)
        copies += facts[i].count;
    assert(copies == 9);
    string89_init(&result);
    assert(pmr89_text_print_document(s, doc, &result) == PMR89_OK);
    assert(equal(&result, expected));
    assert(pmr89_text_symbols_new(&other) == PMR89_OK);
    /* A different symbol allocation order must not affect printed facts. */
    assert(pmr89_text_parse(other, result.data, result.len, &reparsed, NULL) ==
           PMR89_OK);
    string89_init(&second);
    assert(pmr89_text_print_document(other, reparsed, &second) == PMR89_OK);
    assert(string89_view_equal(string89_view_of(&result),
                               string89_view_of(&second)));
    string89_free(&second, NULL);
    string89_free(&result, NULL);
    pmr89_text_document_free(reparsed);
    pmr89_text_document_free(doc);
    pmr89_text_symbols_free(other);
    pmr89_text_symbols_free(s);
}

static void unicode(void)
{
    /* Same predicate, same variable, but two distinct string constants. */
    static const char input[] =
        "cafe\314\201(\"e\314\201\"). caf\303\251(\"\303\251\").\n"
        "caf\303\251(e\314\201) -> seen(\303\251).\n"
        "\316\261(1). \344\270\226\347\225\214().";
    pmr89_text_symbols *s;
    pmr89_text_document *doc;
    const pmr89_rule *r;
    const pmr89_fact *f;
    size_t n;
    string89 out;

    assert(pmr89_text_symbols_new(&s) == PMR89_OK);
    assert(parse(s, input, &doc) == PMR89_OK);
    f = pmr89_state_facts(pmr89_text_document_state(doc), &n);
    assert(n == 4 && f[0].atom.predicate == f[1].atom.predicate);
    assert(f[0].atom.terms[0] != f[1].atom.terms[0]);
    r = pmr89_text_document_rules(doc, &n);
    assert(n == 1 && r[0].nvars == 1);
    assert(r[0].lhs[0].terms[0] == -1 && r[0].rhs[0].terms[0] == -1);
    string89_init(&out);
    assert(pmr89_text_print_rule(s, r, &out) == PMR89_OK);
    assert(equal(&out, "caf\303\251(V0) -> seen(V0).\n"));
    string89_free(&out, NULL);
    pmr89_text_document_free(doc);
    pmr89_text_symbols_free(s);
}

struct match_context
{
    const pmr89_state *state;
    pmr89_state *next;
    size_t visits;
};

static pmr89_status match(void *context, const pmr89_instance *instance)
{
    struct match_context *m;

    m = context;
    ++m->visits;
    assert(m->next == NULL);
    return pmr89_apply(m->state, instance, 1, &m->next);
}

static void execution(void)
{
    static const char initial[] = "coin(\"a\"). coin(\"a\"). coin(\"b\").";
    /* The namespace interns coin/1, then ticket/1, in this order. */
    static const pmr89_term x[] = {-1};
    static const pmr89_atom lhs[] = {{0, 1, x}, {0, 1, x}};
    static const pmr89_atom rhs[] = {{1, 1, x}};
    static const pmr89_rule native = {1, lhs, 2, rhs, 1};
    pmr89_text_symbols *s;
    pmr89_text_document *world;
    pmr89_text_document *program;
    const pmr89_rule *rules;
    struct match_context m;
    size_t n;
    string89 out;

    assert(pmr89_text_symbols_new(&s) == PMR89_OK);
    assert(parse(s, initial, &world) == PMR89_OK);
    assert(parse(s, "coin(X), coin(X) -> ticket(X).", &program) == PMR89_OK);
    rules = pmr89_text_document_rules(program, &n);
    assert(n == 1 && rules[0].nvars == 1);
    m.state = pmr89_text_document_state(world);
    m.next = NULL;
    m.visits = 0;
    assert(pmr89_match(m.state, rules, match, &m) == PMR89_OK);
    assert(m.visits == 1 && m.next != NULL);
    string89_init(&out);
    assert(pmr89_text_print_state(s, m.next, &out) == PMR89_OK);
    assert(equal(&out, "coin(\"b\").\nticket(\"a\").\n"));
    string89_free(&out, NULL);
    pmr89_state_free(m.next);
    m.next = NULL;
    m.visits = 0;
    assert(pmr89_match(m.state, &native, match, &m) == PMR89_OK);
    assert(m.visits == 1 && m.next != NULL);
    assert(pmr89_text_print_state(s, m.next, &out) == PMR89_OK);
    assert(equal(&out, "coin(\"b\").\nticket(\"a\").\n"));
    string89_free(&out, NULL);
    pmr89_state_free(m.next);
    pmr89_text_document_free(world);
    pmr89_text_document_free(program);
    pmr89_text_symbols_free(s);
}

static void errors(void)
{
    static const char *bad[] = {".",
                                "p",
                                "p(1,).",
                                "p(1) q(2).",
                                "p(1), q(2).",
                                "p(1) - > q(1).",
                                "p(+).",
                                "p(-).",
                                "p(1.2).",
                                "p(\"x).",
                                "p(\"\\z\").",
                                "p(\"\\u123\").",
                                "p(\"\\uD800\").",
                                "p(\"\\uDC00\").",
                                "p(\"\\uD800\\u1234\").",
                                "p(\"\n\").",
                                "p(1). # comment",
                                "p(1).\300\257",
                                "p(X).",
                                "p(X)->q(Y).",
                                "-> q(X)."};
    pmr89_text_symbols *s;
    pmr89_text_document *doc;
    pmr89_text_document *sentinel;
    pmr89_text_diagnostic d;
    const pmr89_fact *facts;
    const char *src;
    size_t n;
    size_t i;
    pmr89_status st;

    assert(pmr89_text_symbols_new(&s) == PMR89_OK);
    assert(parse(s, "known(0).", &doc) == PMR89_OK);
    sentinel = doc;
    for (i = 0; i < sizeof(bad) / sizeof(*bad); ++i)
    {
        st = pmr89_text_parse(s, (const unsigned char *)bad[i], strlen(bad[i]),
                              &doc, &d);
        assert(st < 0 && doc == sentinel && d.status == st);
        assert(d.code != NULL && d.message != NULL && d.line >= 1 &&
               d.column >= 1);
        assert(d.offset <= d.end_offset && d.end_offset <= strlen(bad[i]));
    }
    src = "new(999).\nnewer(888).\nnewer(X)->bad(Y).";
    assert(pmr89_text_parse(s, (const unsigned char *)src, strlen(src), &doc,
                            &d) == PMR89_ERULE);
    assert(doc == sentinel && d.line == 3 && d.column == 15);
    pmr89_text_document_free(sentinel);
    /* A failed parse must not consume any symbol IDs. */
    assert(parse(s, "newest(777).", &doc) == PMR89_OK);
    facts = pmr89_state_facts(pmr89_text_document_state(doc), &n);
    assert(n == 1 && facts[0].atom.predicate == 1 &&
           facts[0].atom.terms[0] == 1);
    pmr89_text_document_free(doc);
    pmr89_text_symbols_free(s);
}

static void empty_and_native(void)
{
    pmr89_text_symbols *s;
    pmr89_text_document *doc;
    const pmr89_fact *facts;
    size_t n;
    string89 out;
    pmr89_term terms[] = {-2, -1};
    pmr89_atom a;
    pmr89_rule r;

    assert(pmr89_text_symbols_new(&s) == PMR89_OK);
    assert(pmr89_text_parse(s, NULL, 0, &doc, NULL) == PMR89_OK);
    string89_init(&out);
    assert(pmr89_text_print_document(s, doc, &out) == PMR89_OK && out.len == 0);
    string89_free(&out, NULL);
    pmr89_text_document_free(doc);
    assert(parse(s, "p(0, 1). p().", &doc) == PMR89_OK);
    facts = pmr89_state_facts(pmr89_text_document_state(doc), &n);
    assert(n == 2 && facts[0].atom.predicate != facts[1].atom.predicate);
    a.predicate = facts[0].atom.predicate;
    a.arity = 2;
    a.terms = terms;
    r.nvars = 2;
    r.lhs = &a;
    r.nlhs = 1;
    r.rhs = NULL;
    r.nrhs = 0;
    assert(pmr89_text_print_rule(s, &r, &out) == PMR89_OK);
    assert(equal(&out, "p(V0, V1) -> .\n"));
    string89_free(&out, NULL);
    r.nvars = 3;
    assert(pmr89_text_print_rule(s, &r, &out) == PMR89_ERULE);
    assert(out.data == NULL && out.len == 0);
    r.nvars = 2;
    a.predicate = 99;
    assert(pmr89_text_print_rule(s, &r, &out) == PMR89_EINVAL);
    assert(out.data == NULL && out.len == 0);
    pmr89_text_document_free(doc);
    pmr89_text_symbols_free(s);
}

static void print_overflow(void)
{
    pmr89_text_symbols *s;
    pmr89_text_document *doc;
    pmr89_state *large;
    const pmr89_fact *facts;
    pmr89_fact f;
    size_t n;
    string89 out;

    assert(pmr89_text_symbols_new(&s) == PMR89_OK);
    assert(parse(s, "p().", &doc) == PMR89_OK);
    facts = pmr89_state_facts(pmr89_text_document_state(doc), &n);
    assert(n == 1);
    f = facts[0];
    f.count = (size_t)-1;
    assert(pmr89_state_new(&f, 1, &large) == PMR89_OK);
    string89_init(&out);
    assert(pmr89_text_print_state(s, large, &out) == PMR89_EOVERFLOW);
    assert(out.data == NULL && out.len == 0);
    pmr89_state_free(large);
    pmr89_text_document_free(doc);
    pmr89_text_symbols_free(s);
}

/* Deterministic corpus: mutate every byte of valid inputs, including UTF-8,
 * and ensure any accepted mutant survives a canonical round trip. */
static void mutations(void)
{
    static const char *seeds[] = {"p(1). p(X)->q(X).",
                                  "p(\"\\u0000\\uD83D\\uDE00\"). -> r().",
                                  "caf\303\251(42). cafe\314\201(X)->q(X)."};
    static const unsigned char replacements[] = {
        0,    ' ',  '(', ')', '.',  ',',  '-',  '>',
        '\"', '\\', '0', 'X', 0x80, 0xc0, 0xed, 0xff};
    unsigned char src[128];
    size_t i;
    size_t j;
    size_t k;
    size_t len;
    pmr89_text_symbols *s;
    pmr89_text_symbols *other;
    pmr89_text_document *doc;
    pmr89_text_document *round;
    pmr89_status st;
    string89 out;
    string89 again;

    for (i = 0; i < sizeof(seeds) / sizeof(*seeds); ++i)
    {
        len = strlen(seeds[i]);
        assert(len <= sizeof(src));
        for (j = 0; j < len; ++j)
        {
            for (k = 0; k < sizeof(replacements); ++k)
            {
                memcpy(src, seeds[i], len);
                src[j] = replacements[k];
                assert(pmr89_text_symbols_new(&s) == PMR89_OK);
                doc = NULL;
                st = pmr89_text_parse(s, src, len, &doc, NULL);
                if (st == PMR89_OK)
                {
                    string89_init(&out);
                    string89_init(&again);
                    assert(pmr89_text_print_document(s, doc, &out) == PMR89_OK);
                    assert(pmr89_text_symbols_new(&other) == PMR89_OK);
                    assert(pmr89_text_parse(other, out.data, out.len, &round,
                                            NULL) == PMR89_OK);
                    assert(pmr89_text_print_document(other, round, &again) ==
                           PMR89_OK);
                    assert(string89_view_equal(string89_view_of(&out),
                                               string89_view_of(&again)));
                    string89_free(&again, NULL);
                    string89_free(&out, NULL);
                    pmr89_text_document_free(round);
                    pmr89_text_document_free(doc);
                    pmr89_text_symbols_free(other);
                }
                else
                {
                    assert(st < 0 && doc == NULL);
                }
                pmr89_text_symbols_free(s);
            }
        }
    }
}

int main(void)
{
    canonical();
    unicode();
    execution();
    errors();
    empty_and_native();
    print_overflow();
    mutations();
    puts("pmr89 text tests passed");
    return 0;
}
