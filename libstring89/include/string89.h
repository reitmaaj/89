#ifndef STRING89_H
#define STRING89_H

#include <stddef.h>

#include <unicode89.h>

#ifdef __cplusplus
extern "C"
{
#endif

/* libstring89 - owning, validated UTF-8 strings for strict C89.
 *
 * A string89 string is an exact sequence of Unicode scalar values encoded as
 * well-formed UTF-8, preserving the original UTF-8 byte representation. Each
 * scalar has one canonical encoding, so preserving the bytes preserves the
 * scalar sequence exactly.
 *
 * Consequences: byte length is explicit; embedded U+0000 is an ordinary
 * scalar; there is no strlen() semantics and no required trailing NUL; no
 * normalization, case folding, locale, or collation is applied; equality is
 * byte equality; offsets are UTF-8 byte offsets; operations that split text
 * require a Unicode scalar boundary. Grapheme boundaries remain a libunicode89
 * concern.
 *
 * Three types:
 *   string89_view  borrowed validated UTF-8 bytes
 *   string89       owning finalized UTF-8 bytes
 *   string89_buf   owning mutable UTF-8 builder
 *
 * All Unicode facts (UTF-8 validity, scalar validity, encoding, boundaries)
 * come from libunicode89. libstring89 contains no Unicode tables and no UTF-8
 * codec.
 */

/* Offset returned by string89_view_find when the needle is absent. */
#define STRING89_NPOS ((size_t)-1)

    typedef enum string89_status
    {
        STRING89_OK = 0,
        STRING89_EINVAL = -1,
        STRING89_ENOMEM = -2,
        STRING89_EUTF8 = -3,
        STRING89_ERANGE = -4,
        STRING89_EBOUND = -5
    } string89_status;

    /* Stable ASCII token, e.g. "OK" or "EINVAL"; "UNKNOWN" for any other
     * value. Immutable static storage; allocation free; total. */
    const char *string89_status_name(string89_status status);

    /* Human-readable static text; wording is not part of the contract.
     * Immutable static storage; allocation free; total. */
    const char *string89_status_message(string89_status status);

    /* ---- Allocator ----------------------------------------------------------
     *
     * A NULL allocator selects malloc/realloc/free from the C library.
     *
     * A non-NULL allocator must provide non-NULL malloc_fn, realloc_fn, and
     * free_fn callbacks forming one allocation domain. Blocks returned by
     * malloc_fn or realloc_fn must be acceptable to realloc_fn and free_fn.
     *
     * realloc_fn must preserve the original block when it returns NULL.
     *
     * Owning values do not retain the allocator. The allocator supplied to
     * later mutation or destruction of a block must belong to the same
     * allocation domain as the allocator that produced that block.
     */

    typedef void *(*string89_malloc_fn)(void *ctx, size_t size);
    typedef void *(*string89_realloc_fn)(void *ctx, void *ptr, size_t size);
    typedef void (*string89_free_fn)(void *ctx, void *ptr);

    typedef struct string89_alloc
    {
        void *ctx;
        string89_malloc_fn malloc_fn;
        string89_realloc_fn realloc_fn;
        string89_free_fn free_fn;
    } string89_alloc;

    /* ---- Types
     * --------------------------------------------------------------- */

    typedef struct string89_view
    {
        const unsigned char *data;
        size_t len;
    } string89_view;

    typedef struct string89
    {
        unsigned char *data;
        size_t len;
    } string89;

    typedef struct string89_buf
    {
        unsigned char *data;
        size_t len;
        size_t cap;
    } string89_buf;

    /* ---- Views
     * ---------------------------------------------------------------
     *
     * string89_view_init is the validation boundary: it validates the complete
     * byte sequence with libunicode89. After success, a view means validated
     * Unicode text. A view fabricated directly by a caller is the caller's
     * responsibility.
     *
     *   data == NULL && len == 0   -> empty view, STRING89_OK
     *   data == NULL && len != 0   -> STRING89_EINVAL
     *   malformed UTF-8            -> STRING89_EUTF8
     *
     * On failure *out is unchanged.
     */

    int string89_view_init(string89_view *out, const unsigned char *data,
                           size_t len);

    /* Borrowed views of owning values. */
    string89_view string89_view_of(const string89 *s);
    string89_view string89_buf_view(const string89_buf *s);

    /* 1 when offset is a scalar boundary of s. Out-of-range offsets return 0
     * and read no memory. */
    int string89_view_is_boundary(string89_view s, size_t offset);

    /* Subview [offset, offset + len). Both ends must be scalar boundaries.
     * Returns STRING89_ERANGE for an out-of-range range and STRING89_EBOUND for
     * a split scalar. On failure *out is unchanged. */
    int string89_view_sub(string89_view s, size_t offset, size_t len,
                          string89_view *out);

    /* Exact byte equality: no normalization, no case folding, no collation. */
    int string89_view_equal(string89_view a, string89_view b);

    /* Unsigned-byte lexicographical comparison. Returns a negative value, 0, or
     * a positive value; only the sign is meaningful. */
    int string89_view_compare(string89_view a, string89_view b);

    /* First occurrence of needle in haystack at or after byte offset `from`.
     * `from` must be <= haystack.len and on a scalar boundary. On STRING89_OK
     * the match offset is written to *offset, or STRING89_NPOS when absent. An
     * empty needle matches at `from`. */
    int string89_view_find(string89_view haystack, string89_view needle,
                           size_t from, size_t *offset);

    /* ---- Owning strings
     * ------------------------------------------------------ */

    void string89_init(string89 *s);

    /* Copy a validated view into a fresh allocation. `*out` must be an
     * initialized empty string. Empty input performs no allocation. On failure
     * *out is unchanged. */
    int string89_from_view(string89 *out, const string89_alloc *alloc,
                           string89_view src);

    /* Copy an owning string. `*out` must be an initialized empty string;
     * copying a string onto itself is a no-op. */
    int string89_copy(string89 *out, const string89_alloc *alloc,
                      const string89 *src);

    /* Release the block and reset to the empty representation. Repeated calls
     * are safe. The allocator must match the one used to allocate. */
    void string89_free(string89 *s, const string89_alloc *alloc);

    /* ---- Mutable strings
     * ----------------------------------------------------- */

    /*
     * Unless stated otherwise, a source string89_view passed to a mutating
     * string89_buf operation must not refer into storage owned by that same
     * string89_buf. Violating this precondition gives undefined behavior.
     *
     * Internal movement within the destination buffer performed by the
     * library remains overlap-safe.
     */

    void string89_buf_init(string89_buf *s);

    /* Set len = 0; the allocation is retained. */
    void string89_buf_clear(string89_buf *s);

    /* Release the block and reset to {NULL, 0, 0}. Repeated calls are safe. */
    void string89_buf_free(string89_buf *s, const string89_alloc *alloc);

    /* Ensure cap >= capacity. Never changes bytes or len, never shrinks, and
     * leaves the buffer unchanged on failure. */
    int string89_buf_reserve(string89_buf *s, const string89_alloc *alloc,
                             size_t capacity);

    /* Replace the contents with src. */
    int string89_buf_set(string89_buf *s, const string89_alloc *alloc,
                         string89_view src);

    /* Append src. */
    int string89_buf_append(string89_buf *s, const string89_alloc *alloc,
                            string89_view src);

    /* Insert src at byte offset `offset`, which must be a scalar boundary. */
    int string89_buf_insert(string89_buf *s, const string89_alloc *alloc,
                            size_t offset, string89_view src);

    /* Remove [offset, offset + len). Both ends must be scalar boundaries. */
    int string89_buf_erase(string89_buf *s, size_t offset, size_t len);

    /* Replace [offset, offset + len) with src. Both ends must be scalar
     * boundaries. */
    int string89_buf_replace(string89_buf *s, const string89_alloc *alloc,
                             size_t offset, size_t len, string89_view src);

    /* Append or insert one Unicode scalar value. A non-scalar returns
     * STRING89_EINVAL. */
    int string89_buf_append_cp(string89_buf *s, const string89_alloc *alloc,
                               unicode89_cp cp);
    int string89_buf_insert_cp(string89_buf *s, const string89_alloc *alloc,
                               size_t offset, unicode89_cp cp);

    /*
     * Transfer builder ownership into a finalized string.
     *
     * Preconditions:
     *   - out and src point to distinct, non-overlapping objects;
     *   - out is an initialized empty string: {NULL, 0};
     *   - src is a valid initialized buffer.
     *
     * On success, out receives exactly src's allocation and logical length;
     * src becomes {NULL, 0, 0}. No allocation, copy, free, or allocator
     * callback occurs. The allocation domain associated with src transfers to
     * out.
     *
     * If out is not empty, returns STRING89_EINVAL and leaves both objects
     * unchanged.
     */
    int string89_take(string89 *out, string89_buf *src);

#ifdef __cplusplus
}
#endif

#endif
