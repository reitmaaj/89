#ifndef PMR89_PRIV_H
#define PMR89_PRIV_H

#include <pmr89/text.h>

#define PMR89_PRIV_SIZE_MAX ((size_t)-1)

/* Separate predicate and constant tables. A variable table is parser-local. */
typedef enum pmr89_priv_kind
{
    PMR89_PRIV_NAME,
    PMR89_PRIV_STRING,
    PMR89_PRIV_INTEGER
} pmr89_priv_kind;

typedef struct pmr89_priv_symbol
{
    string89 spelling;
    pmr89_priv_kind kind;
    size_t arity;
} pmr89_priv_symbol;

typedef struct pmr89_priv_table
{
    pmr89_priv_symbol *items;
    size_t count;
    size_t capacity;
} pmr89_priv_table;

struct pmr89_text_symbols
{
    pmr89_priv_table predicates;
    pmr89_priv_table constants;
};

struct pmr89_text_document
{
    pmr89_state *state;
    pmr89_rule *rules;
    size_t count;
    size_t capacity;
};

pmr89_status pmr89_priv_reserve(void *old, size_t count, size_t width,
                                size_t *capacity, void **out);
pmr89_status pmr89_priv_string_status(int status);
pmr89_status pmr89_priv_append_ascii(string89_buf *buf, const char *s);
void pmr89_priv_table_truncate(pmr89_priv_table *table, size_t count);
void pmr89_priv_table_free(pmr89_priv_table *table);
pmr89_status pmr89_priv_intern(pmr89_priv_table *table, pmr89_priv_kind kind,
                               size_t arity, string89_view name,
                               unsigned long limit, size_t *index);
void pmr89_priv_atoms_free(pmr89_atom *atoms, size_t count);

#endif
