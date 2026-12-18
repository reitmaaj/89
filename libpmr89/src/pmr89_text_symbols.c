#include "pmr89_priv.h"
#include <pmr89.h>
#include <pmr89/text.h>
#include <string89.h>

#include <stdlib.h>
#include <string.h>

pmr89_status pmr89_priv_reserve(void *old, size_t count, size_t width,
                                size_t *capacity, void **out)
{
    size_t cap;
    size_t max;
    void *p;

    if (count < *capacity)
    {
        *out = old;
        return PMR89_OK;
    }
    max = PMR89_PRIV_SIZE_MAX / width;
    if (count >= max)
    {
        return PMR89_EOVERFLOW;
    }
    cap = *capacity == 0 ? 1 : *capacity;
    cap = cap > max / 2 ? max : cap * 2;
    p = realloc(old, cap * width);
    if (p == NULL)
    {
        return PMR89_ENOMEM;
    }
    *capacity = cap;
    *out = p;
    return PMR89_OK;
}

pmr89_status pmr89_priv_string_status(int status)
{
    if (status == STRING89_OK)
    {
        return PMR89_OK;
    }
    if (status == STRING89_ENOMEM)
    {
        return PMR89_ENOMEM;
    }
    if (status == STRING89_EUTF8)
    {
        return PMR89_EUTF8;
    }
    if (status == STRING89_ERANGE)
    {
        return PMR89_EOVERFLOW;
    }
    return PMR89_EINVAL;
}

pmr89_status pmr89_priv_append_ascii(string89_buf *buf, const char *s)
{
    string89_view v;

    v.data = (const unsigned char *)s;
    v.len = strlen(s);
    return pmr89_priv_string_status(string89_buf_append(buf, NULL, v));
}

void pmr89_priv_table_truncate(pmr89_priv_table *table, size_t count)
{
    while (table->count > count)
    {
        --table->count;
        string89_free(&table->items[table->count].spelling, NULL);
    }
}

void pmr89_priv_table_free(pmr89_priv_table *table)
{
    pmr89_priv_table_truncate(table, 0);
    free(table->items);
    table->items = NULL;
    table->capacity = 0;
}

pmr89_status pmr89_priv_intern(pmr89_priv_table *table, pmr89_priv_kind kind,
                               size_t arity, string89_view name,
                               unsigned long limit, size_t *index)
{
    size_t i;
    pmr89_priv_symbol *item;
    pmr89_status st;
    void *p;

    for (i = 0; i < table->count; ++i)
    {
        item = &table->items[i];
        if (item->kind == kind && item->arity == arity &&
            string89_view_equal(string89_view_of(&item->spelling), name))
        {
            *index = i;
            return PMR89_OK;
        }
    }
    if (i > limit)
    {
        return PMR89_EOVERFLOW;
    }
    st = pmr89_priv_reserve(table->items, i, sizeof(*item), &table->capacity,
                            &p);
    if (st != PMR89_OK)
    {
        return st;
    }
    table->items = p;
    item = &table->items[i];
    string89_init(&item->spelling);
    st = pmr89_priv_string_status(
        string89_from_view(&item->spelling, NULL, name));
    if (st != PMR89_OK)
    {
        return st;
    }
    item->kind = kind;
    item->arity = arity;
    ++table->count;
    *index = i;
    return PMR89_OK;
}

pmr89_status pmr89_text_symbols_new(pmr89_text_symbols **out)
{
    pmr89_text_symbols *symbols;

    if (out == NULL)
    {
        return PMR89_EINVAL;
    }
    symbols = malloc(sizeof(*symbols));
    if (symbols == NULL)
    {
        return PMR89_ENOMEM;
    }
    symbols->predicates.items = NULL;
    symbols->predicates.count = 0;
    symbols->predicates.capacity = 0;
    symbols->constants = symbols->predicates;
    *out = symbols;
    return PMR89_OK;
}

void pmr89_text_symbols_free(pmr89_text_symbols *symbols)
{
    if (symbols != NULL)
    {
        pmr89_priv_table_free(&symbols->predicates);
        pmr89_priv_table_free(&symbols->constants);
        free(symbols);
    }
}

void pmr89_priv_atoms_free(pmr89_atom *atoms, size_t count)
{
    size_t i;

    for (i = 0; i < count; ++i)
    {
        free((void *)atoms[i].terms);
    }
    free(atoms);
}

void pmr89_text_document_free(pmr89_text_document *document)
{
    size_t i;

    if (document == NULL)
    {
        return;
    }
    pmr89_state_free(document->state);
    for (i = 0; i < document->count; ++i)
    {
        pmr89_priv_atoms_free((pmr89_atom *)document->rules[i].lhs,
                              document->rules[i].nlhs);
        pmr89_priv_atoms_free((pmr89_atom *)document->rules[i].rhs,
                              document->rules[i].nrhs);
    }
    free(document->rules);
    free(document);
}

const pmr89_state *
pmr89_text_document_state(const pmr89_text_document *document)
{
    return document->state;
}

const pmr89_rule *pmr89_text_document_rules(const pmr89_text_document *document,
                                            size_t *count)
{
    *count = document->count;
    return document->rules;
}
