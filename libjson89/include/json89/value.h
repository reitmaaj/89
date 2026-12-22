#ifndef JSON89_VALUE_H
#define JSON89_VALUE_H

#include <json89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Immutable, reference-counted values independent of an arena's lifetime.
     */
    typedef struct json89_value json89_value;

    typedef enum json89_value_kind
    {
        JSON89_VALUE_NULL = 0,
        JSON89_VALUE_BOOLEAN = 1,
        JSON89_VALUE_NUMBER = 2,
        JSON89_VALUE_STRING = 3,
        JSON89_VALUE_ARRAY = 4,
        JSON89_VALUE_OBJECT = 5
    } json89_value_kind;

    typedef struct json89_value_alloc
    {
        void *(*alloc)(void *ctx, size_t size);
        void *(*realloc)(void *ctx, void *ptr, size_t size);
        void (*free)(void *ctx, void *ptr);
        void *ctx;
    } json89_value_alloc;

    typedef struct json89_value_member
    {
        const char *key;
        size_t key_len;
        json89_value *value;
    } json89_value_member;

    /* Initialize the default allocation callbacks (malloc/realloc/free).
     * A NULL allocator selects the same defaults. */
    void json89_value_alloc_init(json89_value_alloc *alloc);

    /* Both operations accept NULL. Constructors retain supplied children on
     * success; callers retain ownership of their input references. */
    void json89_value_retain(json89_value *value);
    void json89_value_release(json89_value *value);

    /* Successful constructors write one owned value to *out. Failure leaves
     * *out unchanged. out must point to writable storage. Numbers must be
     * finite. Strings and keys are UTF-8 byte ranges and need not be
     * NUL-terminated. Empty arrays and objects accept NULL items/members with
     * count zero. Object keys must be distinct by byte content and length. */
    json89_status json89_value_null_new(const json89_value_alloc *al,
                                        json89_value **out);
    json89_status json89_value_boolean_new(const json89_value_alloc *al,
                                           int value, json89_value **out);
    json89_status json89_value_number_new(const json89_value_alloc *al,
                                          double value, json89_value **out);
    json89_status json89_value_string_new(const json89_value_alloc *al,
                                          const char *bytes, size_t len,
                                          json89_value **out);
    json89_status json89_value_array_new(const json89_value_alloc *al,
                                         json89_value *const *items,
                                         size_t count, json89_value **out);
    json89_status json89_value_object_new(const json89_value_alloc *al,
                                          const json89_value_member *members,
                                          size_t count, json89_value **out);

    /* Readers require a live value of the corresponding kind. Returned pointers
     * are borrowed. An out-of-range index returns NULL (zero for key length).
     * Object search compares the given byte range, not a NUL-terminated string.
     */
    json89_value_kind json89_value_kind_of(const json89_value *value);
    int json89_value_boolean_value(const json89_value *value);
    double json89_value_number_value(const json89_value *value);
    const char *json89_value_string_data(const json89_value *value);
    size_t json89_value_string_length(const json89_value *value);
    size_t json89_value_array_length(const json89_value *value);
    const json89_value *json89_value_array_get(const json89_value *value,
                                               size_t index);
    size_t json89_value_object_length(const json89_value *value);
    const char *json89_value_object_key(const json89_value *value,
                                        size_t index);
    size_t json89_value_object_key_length(const json89_value *value,
                                          size_t index);
    const json89_value *json89_value_object_value(const json89_value *value,
                                                  size_t index);
    const json89_value *json89_value_object_find(const json89_value *value,
                                                 const char *key,
                                                 size_t key_len);

    /* Convert or parse to one owned value, preserving member order and bytes.
     * Conversion does not transfer ownership of the source arena. */
    json89_status json89_value_from_node(json89_arena *arena, json89_len node,
                                         const json89_value_alloc *al,
                                         json89_value **out);
    json89_status json89_value_parse(const char *bytes, size_t len,
                                     const json89_value_alloc *al,
                                     json89_value **out);

#ifdef __cplusplus
}
#endif

#endif
