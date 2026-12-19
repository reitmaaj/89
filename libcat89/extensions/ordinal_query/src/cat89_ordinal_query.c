#include "cat89.h"
#include <cat89/extension.h>
#include <cat89/ordinal_query.h>

#include <string.h>

struct cat89_query_index
{
    cat89_allocator allocator;
    size_t rows;
    size_t width;
    size_t capacity;
    size_t *keys;
    size_t *slots;
    size_t *next;
};

static cat89_status array_bytes(size_t rows, size_t width, size_t *bytes)
{
    size_t cells;
    cat89_status st;

    st = cat89_extension_size_mul(rows, width, &cells);
    if (st == CAT89_OK)
    {
        st = cat89_extension_size_mul(cells, sizeof(size_t), bytes);
    }
    return st;
}

static int flags_valid(const size_t *flags, size_t n)
{
    size_t i;

    if (flags != NULL)
    {
        for (i = 0; i < n; ++i)
        {
            if (flags[i] > 1)
            {
                return 0;
            }
        }
    }
    return 1;
}

cat89_status cat89_query_rows(const size_t *domains, size_t width,
                              const size_t *fixed_mask, const size_t *fixed,
                              size_t limit, size_t *out, size_t capacity,
                              size_t *count)
{
    size_t i;
    size_t r;
    size_t n = 1;
    size_t v;
    size_t cells;
    size_t bytes;
    int empty = 0;
    cat89_status st;

    if (count == NULL || (width != 0 && domains == NULL) ||
        (fixed_mask != NULL && width != 0 && fixed == NULL) ||
        !flags_valid(fixed_mask, width) || (out == NULL && capacity != 0))
    {
        return CAT89_INVALID;
    }
    for (i = 0; i < width; ++i)
    {
        if (domains[i] == 0)
        {
            empty = 1;
        }
        else if (fixed_mask != NULL && fixed_mask[i] != 0 &&
                 fixed[i] >= domains[i])
        {
            return CAT89_DOMAIN;
        }
    }
    if (empty)
    {
        *count = 0;
        return CAT89_OK;
    }
    for (i = 0; i < width; ++i)
    {
        if (fixed_mask == NULL || fixed_mask[i] == 0)
        {
            if (n > limit / domains[i])
            {
                return CAT89_NOT_FOUND;
            }
            n *= domains[i];
        }
    }
    if (n > limit)
    {
        return CAT89_NOT_FOUND;
    }
    if (out != NULL)
    {
        st = cat89_extension_size_mul(n, width, &cells);
        if (st != CAT89_OK)
        {
            return st;
        }
        st = array_bytes(n, width, &bytes);
        if (st != CAT89_OK)
        {
            return st;
        }
        if (capacity < cells)
        {
            return CAT89_INVALID;
        }
        for (r = 0; r < n; ++r)
        {
            v = r;
            i = width;
            while (i != 0)
            {
                --i;
                if (fixed_mask != NULL && fixed_mask[i] != 0)
                {
                    out[r * width + i] = fixed[i];
                }
                else
                {
                    out[r * width + i] = v % domains[i];
                    v /= domains[i];
                }
            }
        }
    }
    *count = n;
    return CAT89_OK;
}

cat89_status cat89_query_choose(const size_t *domains, size_t width,
                                const size_t *masks, size_t terms,
                                const size_t *remaining, const size_t *bound,
                                size_t *choice)
{
    size_t i;
    size_t j;
    size_t cost;
    size_t best = 0;
    size_t selected = terms;
    size_t cells;
    cat89_status st;

    if (choice == NULL || (width != 0 && (domains == NULL || bound == NULL)) ||
        (terms != 0 && remaining == NULL))
    {
        return CAT89_INVALID;
    }
    st = cat89_extension_size_mul(terms, width, &cells);
    if (st != CAT89_OK)
    {
        return st;
    }
    if ((cells != 0 && masks == NULL) || !flags_valid(masks, cells) ||
        !flags_valid(bound, width) || !flags_valid(remaining, terms))
    {
        return CAT89_INVALID;
    }
    for (i = 0; i < terms; ++i)
    {
        if (remaining[i] == 0)
        {
            continue;
        }
        cost = 1;
        for (j = 0; j < width; ++j)
        {
            if (masks[i * width + j] != 0 && bound[j] == 0)
            {
                if (cat89_extension_size_mul(cost, domains[j], &cost) !=
                    CAT89_OK)
                {
                    cost = (size_t)-1;
                }
            }
        }
        if (selected == terms || cost < best)
        {
            best = cost;
            selected = i;
        }
    }
    if (selected == terms)
    {
        return CAT89_NOT_FOUND;
    }
    *choice = selected;
    return CAT89_OK;
}

static size_t hash_key(const size_t *key, size_t width)
{
    size_t h = 5381U;
    size_t i;

    for (i = 0; i < width; ++i)
    {
        h = (h * 33U) ^ key[i];
    }
    return h;
}

static const size_t *key_at(const size_t *keys, size_t width, size_t row)
{
    return width == 0 ? NULL : keys + width * row;
}

static size_t slot_for(const cat89_query_index *index, const size_t *key)
{
    size_t slot = hash_key(key, index->width) & (index->capacity - 1);
    size_t row;

    for (;;)
    {
        row = index->slots[slot];
        if (row == index->rows || index->width == 0 ||
            memcmp(key, key_at(index->keys, index->width, row),
                   index->width * sizeof(size_t)) == 0)
        {
            return slot;
        }
        slot = (slot + 1) & (index->capacity - 1);
    }
}

void cat89_query_index_release(cat89_query_index *index)
{
    cat89_allocator allocator;

    if (index != NULL)
    {
        allocator = index->allocator;
        cat89_extension_free(&allocator, index->keys);
        cat89_extension_free(&allocator, index->slots);
        cat89_extension_free(&allocator, index->next);
        cat89_extension_free(&allocator, index);
    }
}

cat89_status cat89_query_index_new(const size_t *keys, size_t rows,
                                   size_t width, const size_t *enabled,
                                   const cat89_allocator *allocator,
                                   cat89_query_index **out)
{
    cat89_query_index *index;
    size_t bytes;
    size_t key_bytes;
    size_t capacity = 1;
    size_t i;
    size_t slot;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    st = array_bytes(rows, width, &key_bytes);
    if (st != CAT89_OK)
    {
        return st;
    }
    if ((key_bytes != 0 && keys == NULL) || !flags_valid(enabled, rows))
    {
        return CAT89_INVALID;
    }
    while (capacity / 2 < rows)
    {
        if (capacity > (size_t)-1 / 2)
        {
            return CAT89_DOMAIN;
        }
        capacity *= 2;
    }
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    index = cat89_extension_alloc(allocator, sizeof(*index));
    if (index == NULL)
    {
        return CAT89_NOMEM;
    }
    index->allocator = *allocator;
    index->rows = rows;
    index->width = width;
    index->capacity = capacity;
    index->keys = NULL;
    index->slots = NULL;
    index->next = NULL;
    st = array_bytes(capacity, 1, &bytes);
    if (st == CAT89_OK)
    {
        index->slots = cat89_extension_alloc(allocator, bytes);
        if (index->slots == NULL)
        {
            st = CAT89_NOMEM;
        }
    }
    if (st == CAT89_OK)
    {
        st = array_bytes(rows, 1, &bytes);
    }
    if (st == CAT89_OK)
    {
        index->next = cat89_extension_alloc(allocator, bytes);
        if (index->next == NULL)
        {
            st = CAT89_NOMEM;
        }
    }
    if (st == CAT89_OK && key_bytes != 0)
    {
        index->keys = cat89_extension_alloc(allocator, key_bytes);
        if (index->keys == NULL)
        {
            st = CAT89_NOMEM;
        }
        else
        {
            memcpy(index->keys, keys, key_bytes);
        }
    }
    if (st != CAT89_OK)
    {
        cat89_query_index_release(index);
        return st;
    }
    for (i = 0; i < capacity; ++i)
    {
        index->slots[i] = rows;
    }
    i = rows;
    while (i != 0)
    {
        --i;
        index->next[i] = rows;
        if (enabled == NULL || enabled[i] != 0)
        {
            slot = slot_for(index, key_at(index->keys, width, i));
            index->next[i] = index->slots[slot];
            index->slots[slot] = i;
        }
    }
    *out = index;
    return CAT89_OK;
}

cat89_status cat89_query_probe(const cat89_query_index *index,
                               const size_t *keys, size_t rows,
                               const size_t *enabled, size_t *heads)
{
    size_t bytes;
    size_t i;
    cat89_status st;

    if (index == NULL || (rows != 0 && heads == NULL))
    {
        return CAT89_INVALID;
    }
    st = array_bytes(rows, index->width, &bytes);
    if (st != CAT89_OK)
    {
        return st;
    }
    if ((bytes != 0 && keys == NULL) || !flags_valid(enabled, rows))
    {
        return CAT89_INVALID;
    }
    for (i = 0; i < rows; ++i)
    {
        heads[i] = index->rows;
        if (enabled == NULL || enabled[i] != 0)
        {
            heads[i] =
                index->slots[slot_for(index, key_at(keys, index->width, i))];
        }
    }
    return CAT89_OK;
}

cat89_status cat89_query_distinct(const size_t *keys, size_t rows, size_t width,
                                  const cat89_allocator *allocator,
                                  size_t *representatives, size_t *owners,
                                  size_t *unique_count)
{
    cat89_query_index *index = NULL;
    size_t i;
    size_t head;
    size_t n = 0;
    cat89_status st;

    if (unique_count == NULL ||
        (rows != 0 && (representatives == NULL || owners == NULL)))
    {
        return CAT89_INVALID;
    }
    st = cat89_query_index_new(keys, rows, width, NULL, allocator, &index);
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; i < rows; ++i)
    {
        head = index->slots[slot_for(index, key_at(keys, width, i))];
        if (head == i)
        {
            representatives[n] = i;
            owners[i] = n;
            ++n;
        }
        else
        {
            owners[i] = owners[head];
        }
    }
    *unique_count = n;
    cat89_query_index_release(index);
    return CAT89_OK;
}

cat89_status cat89_query_pairs(const cat89_query_index *index,
                               const size_t *heads, size_t rows, size_t *row,
                               size_t *next, size_t limit, size_t *owners,
                               size_t *witnesses, size_t *count)
{
    size_t r;
    size_t w;
    size_t n = 0;

    if (index == NULL || row == NULL || next == NULL || count == NULL ||
        limit == 0 || owners == NULL || witnesses == NULL ||
        (rows != 0 && heads == NULL) || *row > rows || *next > index->rows ||
        (*row == rows && *next != 0))
    {
        return CAT89_INVALID;
    }
    r = *row;
    w = *next == 0 ? (r == rows ? index->rows : heads[r]) : *next - 1;
    while (r < rows && n < limit)
    {
        if (w > index->rows)
        {
            return CAT89_DOMAIN;
        }
        if (w == index->rows)
        {
            ++r;
            w = r == rows ? index->rows : heads[r];
        }
        else
        {
            owners[n] = r;
            witnesses[n] = w;
            ++n;
            w = index->next[w];
        }
    }
    /* Normalize an exhausted fibre, including an exhausted final row. */
    while (r < rows && w == index->rows)
    {
        ++r;
        w = r == rows ? index->rows : heads[r];
    }
    *row = r;
    *next = w == index->rows ? 0 : w + 1;
    *count = n;
    return CAT89_OK;
}
