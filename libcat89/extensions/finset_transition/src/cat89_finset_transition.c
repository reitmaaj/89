#include "cat89.h"
#include "cat89/finset.h"
#include <cat89/extension.h>
#include <cat89/finset_transition.h>

#include <stdlib.h>
#include <string.h>

static int compare_writes(const void *left, const void *right)
{
    const cat89_finset_write *a = left;
    const cat89_finset_write *b = right;

    if (a->field != b->field)
    {
        return a->field < b->field ? -1 : 1;
    }
    if (a->cell != b->cell)
    {
        return a->cell < b->cell ? -1 : 1;
    }
    return 0;
}

static cat89_status replace_map(cat89_category *category, cat89_mor *before,
                                const cat89_finset_write *writes, size_t count,
                                const cat89_allocator *allocator,
                                cat89_mor **out)
{
    const cat89_obj *dom = NULL;
    const cat89_obj *cod = NULL;
    size_t n = 0;
    size_t m = 0;
    size_t bytes = 0;
    size_t i;
    size_t *mapping;
    cat89_status st;

    st = cat89_dom(category, before, &dom);
    if (st == CAT89_OK)
    {
        st = cat89_cod(category, before, &cod);
    }
    if (st == CAT89_OK)
    {
        st = cat89_finset_cardinality(category, dom, &n);
    }
    if (st == CAT89_OK)
    {
        st = cat89_finset_cardinality(category, cod, &m);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; i < count; ++i)
    {
        if (writes[i].cell >= n || writes[i].value >= m)
        {
            return CAT89_DOMAIN;
        }
    }
    st = cat89_extension_size_mul(n, sizeof(*mapping), &bytes);
    if (st != CAT89_OK)
    {
        return st;
    }
    mapping = cat89_extension_alloc(allocator, bytes);
    if (mapping == NULL)
    {
        return CAT89_NOMEM;
    }
    st = cat89_finset_copy(category, before, mapping, n);
    if (st == CAT89_OK)
    {
        for (i = 0; i < count; ++i)
        {
            mapping[writes[i].cell] = writes[i].value;
        }
        st = cat89_finset_mor(category, dom, cod, mapping, n, out);
    }
    cat89_extension_free(allocator, mapping);
    return st;
}

cat89_status cat89_finset_transition_apply(
    cat89_category *category, cat89_mor *const *before, size_t field_count,
    const cat89_finset_write *writes, size_t write_count,
    const cat89_allocator *allocator, cat89_mor **after)
{
    cat89_finset_write *ordered = NULL;
    size_t bytes = 0;
    size_t i;
    size_t first = 0;
    size_t last = 0;
    cat89_status st = CAT89_OK;

    if (field_count != 0 && after == NULL)
    {
        return CAT89_INVALID;
    }
    for (i = 0; i < field_count; ++i)
    {
        after[i] = NULL;
    }
    if (!cat89_finset_is_category(category) ||
        (field_count != 0 && before == NULL) ||
        (write_count != 0 && writes == NULL))
    {
        return CAT89_INVALID;
    }
    for (i = 0; i < field_count; ++i)
    {
        if (!cat89_owns_mor(category, before[i]))
        {
            return CAT89_INVALID;
        }
    }
    if (write_count != 0)
    {
        st = cat89_extension_size_mul(write_count, sizeof(*ordered), &bytes);
        if (st != CAT89_OK)
        {
            return st;
        }
        ordered = cat89_extension_alloc(allocator, bytes);
        if (ordered == NULL)
        {
            return CAT89_NOMEM;
        }
        memcpy(ordered, writes, bytes);
        qsort(ordered, write_count, sizeof(*ordered), compare_writes);
        for (i = 0; i < write_count; ++i)
        {
            if (ordered[i].field >= field_count)
            {
                st = CAT89_DOMAIN;
                break;
            }
            if (i != 0 && compare_writes(&ordered[i - 1], &ordered[i]) == 0)
            {
                st = CAT89_NOT_FOUND;
                break;
            }
        }
    }
    for (i = 0; st == CAT89_OK && i < field_count; ++i)
    {
        first = last;
        while (last < write_count && ordered[last].field == i)
        {
            ++last;
        }
        if (first == last)
        {
            st = cat89_mor_retain(category, before[i]);
            if (st == CAT89_OK)
            {
                after[i] = before[i];
            }
        }
        else
        {
            st = replace_map(category, before[i], ordered + first, last - first,
                             allocator, &after[i]);
        }
    }
    cat89_extension_free(allocator, ordered);
    if (st != CAT89_OK)
    {
        for (i = 0; i < field_count; ++i)
        {
            cat89_mor_release(category, after[i]);
            after[i] = NULL;
        }
    }
    return st;
}
