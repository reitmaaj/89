/* GNU/ELF linker allocation-fault injection. Not required for the portable
 * C89 test target; run with just text-fault on Linux. */
#include <pmr89.h>
#include <pmr89/text.h>
#include <string89.h>

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/* Linker wrapping is invisible to the optimizer, including under LTO. */
static volatile size_t fault;
static volatile size_t allocation;

void *__real_malloc(size_t size);
void *__real_realloc(void *ptr, size_t size);
void *__wrap_malloc(size_t size);
void *__wrap_realloc(void *ptr, size_t size);

static int fail(void)
{
    ++allocation;
    return fault != 0 && allocation == fault;
}

void *__wrap_malloc(size_t size) { return fail() ? NULL : __real_malloc(size); }

void *__wrap_realloc(void *ptr, size_t size)
{
    return fail() ? NULL : __real_realloc(ptr, size);
}

static pmr89_status parse(pmr89_text_symbols *symbols, const char *s,
                          pmr89_text_document **doc)
{
    return pmr89_text_parse(symbols, (const unsigned char *)s, strlen(s), doc,
                            NULL);
}

int main(void)
{
    static const char source[] = "p(\"a\\u0000\",-123). p(\"a\\u0000\",-123). "
                                 "p(X,Y), p(X,Y) -> q(Y,X). -> r().";
    pmr89_text_symbols *symbols;
    pmr89_text_document *doc;
    pmr89_text_document *sentinel;
    const pmr89_fact *facts;
    size_t n;
    size_t i;
    size_t limit;
    pmr89_status st;
    string89 out;

    /* Measure the successful path. Each failure run starts from the same
     * initial symbol namespace and allocation-capacity state. */
    fault = 0;
    assert(pmr89_text_symbols_new(&symbols) == PMR89_OK);
    assert(parse(symbols, "known(0).", &sentinel) == PMR89_OK);
    allocation = 0;
    assert(parse(symbols, source, &doc) == PMR89_OK);
    limit = allocation;
    pmr89_text_document_free(doc);
    pmr89_text_document_free(sentinel);
    pmr89_text_symbols_free(symbols);
    for (i = 1; i <= limit; ++i)
    {
        fault = 0;
        assert(pmr89_text_symbols_new(&symbols) == PMR89_OK);
        assert(parse(symbols, "known(0).", &sentinel) == PMR89_OK);
        doc = sentinel;
        allocation = 0;
        fault = i;
        st = parse(symbols, source, &doc);
        fault = 0;
        assert(st < 0 && doc == sentinel);
        assert(parse(symbols, "fresh(1).", &doc) == PMR89_OK);
        facts = pmr89_state_facts(pmr89_text_document_state(doc), &n);
        assert(n == 1 && facts[0].atom.predicate == 1 &&
               facts[0].atom.terms[0] == 1);
        pmr89_text_document_free(doc);
        pmr89_text_document_free(sentinel);
        pmr89_text_symbols_free(symbols);
    }
    assert(pmr89_text_symbols_new(&symbols) == PMR89_OK);
    assert(parse(symbols, source, &doc) == PMR89_OK);
    string89_init(&out);
    allocation = 0;
    assert(pmr89_text_print_document(symbols, doc, &out) == PMR89_OK);
    limit = allocation;
    string89_free(&out, NULL);
    for (i = 1; i <= limit; ++i)
    {
        allocation = 0;
        fault = i;
        st = pmr89_text_print_document(symbols, doc, &out);
        fault = 0;
        assert(st < 0 && out.data == NULL && out.len == 0);
    }
    pmr89_text_document_free(doc);
    pmr89_text_symbols_free(symbols);
    return 0;
}
