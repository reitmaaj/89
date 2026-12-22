#ifndef DLX89_H
#define DLX89_H

/* dlx89.h - DLX 1 interchange format: reader, validator, canonical writer.
 *
 * DLX is a textual interchange format for finite positive Datalog programs.
 * This library owns syntax, lexical representation, structural validity, and
 * canonical serialization. It performs no evaluation.
 *
 * The primary pipeline is:
 *
 *   dlx89_parse  -> borrowed validated program
 *   dlx89_write  -> canonical UTF-8 bytes through a caller sink
 *
 * A program is opaque; its clauses, atoms, and terms are inspected through the
 * read-only views below. Every byte pointer in a view is borrowed from the
 * program and remains valid until dlx89_program_destroy.
 */

#include <stddef.h>

#ifdef __cplusplus
extern "C"
{
#endif

#define DLX89_VERSION_MAJOR 0
#define DLX89_VERSION_MINOR 0
#define DLX89_VERSION_PATCH 0

    /* Status of a fallible operation. DLX89_OK is zero; every failure is
     * negative. Explicit values are part of the contract and never change. */
    typedef enum dlx89_status
    {
        DLX89_OK = 0,
        DLX89_EUTF8 = -1,
        DLX89_ETOKEN = -2,
        DLX89_ESTRING = -3,
        DLX89_EINTEGER = -4,
        DLX89_ESYNTAX = -5,
        DLX89_ENFC = -6,
        DLX89_EFACT = -7,
        DLX89_EUNSAFE = -8,
        DLX89_ELIMIT = -9,
        DLX89_ENOMEM = -10,
        DLX89_EINVAL = -11,
        DLX89_EIO = -12,
        DLX89_EINTERNAL = -13
    } dlx89_status;

    /* Stable ASCII token, e.g. "OK" or "ESYNTAX"; "UNKNOWN" for any other
     * value. Immutable static storage; allocation free; total. */
    const char *dlx89_status_name(dlx89_status status);

    /* Human-readable static text; wording is not part of the contract.
     * Immutable static storage; allocation free; total. */
    const char *dlx89_status_message(dlx89_status status);

    /* Version string "MAJOR.MINOR.PATCH". Immutable static storage; the caller
     * must not free or modify it. */
    const char *dlx89_version_string(void);

    /* ---- Allocation seam ----------------------------------------------------
     */

    typedef void *(*dlx89_alloc_fn)(void *userdata, size_t size);
    typedef void *(*dlx89_realloc_fn)(void *userdata, void *ptr, size_t size);
    typedef void (*dlx89_free_fn)(void *userdata, void *ptr);

    /* Caller-provided allocator. A NULL pointer selects malloc/realloc/free. */
    typedef struct dlx89_alloc
    {
        dlx89_alloc_fn alloc;
        dlx89_realloc_fn realloc;
        dlx89_free_fn free;
        void *userdata;
    } dlx89_alloc;

    /* Fill *alloc with the default malloc/realloc/free pair. */
    void dlx89_alloc_init(dlx89_alloc *alloc);

    /* ---- Source positions ---------------------------------------------------
     */

    /* byte is a zero-based byte offset; line is zero-based; column counts
     * Unicode scalar values, not bytes and not display cells. */
    typedef struct dlx89_pos
    {
        size_t byte;
        size_t line;
        size_t column;
    } dlx89_pos;

    /* Half-open source range [begin, end). */
    typedef struct dlx89_span
    {
        dlx89_pos begin;
        dlx89_pos end;
    } dlx89_span;

    /* Structured diagnostic. The library allocates nothing to report an error;
     * passing NULL discards it. index is the offending term or clause index
     * when the error names one, and 0 otherwise. */
    typedef struct dlx89_error
    {
        dlx89_status status;
        dlx89_span span;
        size_t index;
    } dlx89_error;

    /* ---- Program model ------------------------------------------------------
     */

    typedef enum dlx89_term_kind
    {
        DLX89_TERM_VARIABLE = 1,
        DLX89_TERM_STRING = 2,
        DLX89_TERM_INTEGER = 3
    } dlx89_term_kind;

    /* Borrowed UTF-8 byte range. */
    typedef struct dlx89_str
    {
        const unsigned char *data;
        size_t len;
    } dlx89_str;

    /* Arbitrary-precision integer in canonical form: no leading zero, and
     * negative is zero when the value is zero. digits holds ASCII '0'..'9'. */
    typedef struct dlx89_integer
    {
        int negative;
        const unsigned char *digits;
        size_t len;
    } dlx89_integer;

    typedef struct dlx89_term
    {
        dlx89_term_kind kind;
        dlx89_str name; /* VARIABLE (identifier) and STRING (decoded bytes) */
        dlx89_integer integer; /* INTEGER only */
        dlx89_span span;
    } dlx89_term;

    typedef struct dlx89_atom
    {
        dlx89_str predicate;
        size_t arity;
        const dlx89_term *terms;
        dlx89_span span;
    } dlx89_atom;

    typedef struct dlx89_clause
    {
        int is_rule; /* 0 fact, 1 rule */
        dlx89_atom head;
        size_t body_count;
        const dlx89_atom *body;
        dlx89_span span;
    } dlx89_clause;

    typedef struct dlx89_program dlx89_program;

    /* ---- Implementation limits and options ----------------------------------
     */

    /* Defensive caps on otherwise unbounded input. A field of 0 imposes no
     * limit. Exceeding a limit is DLX89_ELIMIT: the document is valid DLX, but
     * this implementation refuses it. */
    typedef struct dlx89_limits
    {
        size_t max_input_bytes;
        size_t max_identifier_bytes;
        size_t max_string_bytes;
        size_t max_integer_digits;
        size_t max_arity;
        size_t max_clauses;
        size_t max_body_atoms;
        size_t max_terms;
    } dlx89_limits;

    /* Fill *limits with the finite defaults used by dlx89_parse. */
    void dlx89_limits_default(dlx89_limits *limits);

    typedef struct dlx89_options
    {
        dlx89_alloc alloc;          /* zero fields select libc */
        const dlx89_limits *limits; /* NULL selects the default limits */
    } dlx89_options;

    /* Fill *options with the default allocator and NULL limits. */
    void dlx89_options_init(dlx89_options *options);

    /* ---- Operations ---------------------------------------------------------
     */

    /* Parse and validate data[0..size). Validates UTF-8, lexes, parses,
     * verifies identifier NFC, rejects non-ground facts and unsafe rules, and
     * enforces implementation limits. On DLX89_OK *out receives a fresh
     * program. On any other status *out is set to NULL and error, when
     * non-NULL, receives the location and category of the first failure.
     *
     * data may be NULL only when size is 0. alloc may be NULL. */
    dlx89_status dlx89_parse(dlx89_program **out, const void *data, size_t size,
                             const dlx89_alloc *alloc, dlx89_error *error);

    /* Parse and validate with explicit options. A NULL options selects the
     * default allocator and default limits. All other behaviour matches
     * dlx89_parse, including *out == NULL on every failure. */
    dlx89_status dlx89_parse_ex(dlx89_program **out, const void *data,
                                size_t size, const dlx89_options *options,
                                dlx89_error *error);

    /* Release a program. NULL is accepted and ignored. */
    void dlx89_program_destroy(dlx89_program *program);

    size_t dlx89_program_clause_count(const dlx89_program *program);

    /* Borrowed clause view, or NULL when index is out of range. */
    const dlx89_clause *dlx89_program_clause_at(const dlx89_program *program,
                                                size_t index);

    /* ---- Canonical writer ---------------------------------------------------
     */

    /* A sink receives canonical bytes. write returns 0 on success and nonzero
     * on failure; a nonzero return aborts the write with DLX89_EIO. */
    typedef struct dlx89_sink
    {
        int (*write)(void *ctx, const unsigned char *bytes, size_t len);
        void *ctx;
    } dlx89_sink;

    /* Emit the one canonical DLX spelling of program: 'pred(' immediately,
     * ", " between terms, ") ", " :- ", ", " between body atoms, '.' and one
     * LF after each clause. Clauses and terms keep program order. Returns
     * DLX89_OK, DLX89_EINVAL for a NULL program or sink, or DLX89_EIO when the
     * sink reports failure. */
    dlx89_status dlx89_write(const dlx89_program *program, dlx89_sink *sink,
                             dlx89_error *error);

    /* Emit the canonical DLX spelling of one clause view, including its
     * trailing LF, without requiring the owning program. The bytes are
     * identical to the clause's bytes in dlx89_write output. Returns DLX89_OK,
     * DLX89_EINVAL for a NULL clause, sink, or write callback, or DLX89_EIO
     * when the sink reports failure. */
    dlx89_status dlx89_write_clause(const dlx89_clause *clause,
                                    dlx89_sink *sink, dlx89_error *error);

#ifdef __cplusplus
}
#endif

#endif /* DLX89_H */
