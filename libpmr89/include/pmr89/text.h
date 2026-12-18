#ifndef PMR89_TEXT_H
#define PMR89_TEXT_H

#include <pmr89.h>
#include <string89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    typedef struct pmr89_text_symbols pmr89_text_symbols;
    typedef struct pmr89_text_document pmr89_text_document;

    typedef struct pmr89_text_diagnostic
    {
        pmr89_status status;
        size_t offset;
        size_t end_offset;
        size_t line;
        size_t column;
        const char *code;
        const char *message;
    } pmr89_text_diagnostic;

    /* A namespace owns interned names. IDs are stable until it is freed.
     * Constructors and printers leave outputs unchanged on non-OK. */
    pmr89_status pmr89_text_symbols_new(pmr89_text_symbols **out);
    void pmr89_text_symbols_free(pmr89_text_symbols *symbols);

    /* Parse a complete UTF-8 document, copying all input. On failure no new
     * symbols remain interned. diagnostic is optional and receives static
     * strings and byte offsets (one-based line and byte column).
     * Do not concurrently mutate or destroy the namespace. */
    pmr89_status pmr89_text_parse(pmr89_text_symbols *symbols,
                                  const unsigned char *source, size_t size,
                                  pmr89_text_document **out,
                                  pmr89_text_diagnostic *diagnostic);
    void pmr89_text_document_free(pmr89_text_document *document);

    /* Borrowed immutable views, valid until document destruction. The namespace
     * need not outlive a document unless its symbolic interpretation is needed.
     */
    const pmr89_state *
    pmr89_text_document_state(const pmr89_text_document *document);
    const pmr89_rule *
    pmr89_text_document_rules(const pmr89_text_document *document,
                              size_t *count);

    /* Use the namespace in which the IDs were allocated. Unknown IDs fail with
     * PMR89_EINVAL. out must point to an initialized empty string89; free a
     * successful result with string89_free(out, NULL). No trailing NUL
     * required. */
    pmr89_status pmr89_text_print_state(const pmr89_text_symbols *symbols,
                                        const pmr89_state *state,
                                        string89 *out);
    pmr89_status pmr89_text_print_rule(const pmr89_text_symbols *symbols,
                                       const pmr89_rule *rule, string89 *out);
    pmr89_status pmr89_text_print_document(const pmr89_text_symbols *symbols,
                                           const pmr89_text_document *document,
                                           string89 *out);

#ifdef __cplusplus
}
#endif

#endif
