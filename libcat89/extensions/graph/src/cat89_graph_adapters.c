#include "cat89.h"
#include "cat89/presentation.h"
#include <cat89/acset.h>
#include <cat89/extension.h>
#include <cat89/finset.h>
#include <cat89/graph.h>
#include <stddef.h>

static cat89_status specs_new(size_t edges, const double *costs, size_t count,
                              const cat89_allocator *allocator,
                              cat89_graph_edge_spec **out)
{
    size_t bytes, i;
    cat89_graph_edge_spec *spec;
    *out = NULL;
    if ((costs == NULL && count != 0) || (costs != NULL && count != edges))
        return CAT89_INVALID;
    if (cat89_extension_size_mul(edges, sizeof(*spec), &bytes) != CAT89_OK)
        return CAT89_NOMEM;
    if (edges == 0)
        return CAT89_OK;
    spec = cat89_extension_alloc(allocator, bytes);
    if (spec == NULL)
        return CAT89_NOMEM;
    for (i = 0; i < edges; ++i)
        spec[i].cost = costs == NULL ? 1.0 : costs[i];
    *out = spec;
    return CAT89_OK;
}

cat89_status cat89_graph_from_span(const cat89_category *category,
                                   const cat89_mor *source,
                                   const cat89_mor *target, const double *costs,
                                   size_t cost_count,
                                   const cat89_allocator *allocator,
                                   cat89_graph **out)
{
    const cat89_obj *se, *te, *sv, *tv;
    size_t vertices, edges, i;
    cat89_graph_edge_spec *spec;
    cat89_status status;
    if (out == NULL)
        return CAT89_INVALID;
    *out = NULL;
    if (category == NULL || source == NULL || target == NULL)
        return CAT89_INVALID;
    if (!cat89_finset_is_category(category))
        return CAT89_DOMAIN;
    status = cat89_dom(category, source, &se);
    if (status != CAT89_OK)
        return status;
    status = cat89_dom(category, target, &te);
    if (status != CAT89_OK)
        return status;
    status = cat89_cod(category, source, &sv);
    if (status != CAT89_OK)
        return status;
    status = cat89_cod(category, target, &tv);
    if (status != CAT89_OK)
        return status;
    if (!cat89_obj_same(category, se, te) || !cat89_obj_same(category, sv, tv))
        return CAT89_DOMAIN;
    status = cat89_finset_cardinality(category, sv, &vertices);
    if (status != CAT89_OK)
        return status;
    status = cat89_finset_cardinality(category, se, &edges);
    if (status != CAT89_OK)
        return status;
    status = specs_new(edges, costs, cost_count, allocator, &spec);
    if (status != CAT89_OK)
        return status;
    for (i = 0; i < edges; ++i)
    {
        status = cat89_finset_apply(category, source, i, &spec[i].source);
        if (status != CAT89_OK)
            break;
        status = cat89_finset_apply(category, target, i, &spec[i].target);
        if (status != CAT89_OK)
            break;
    }
    if (status == CAT89_OK)
        status = cat89_graph_new(vertices, edges, spec, allocator, out);
    cat89_extension_free(allocator, spec);
    return status;
}

cat89_status cat89_graph_from_acset(const cat89_category *category,
                                    const cat89_obj *instance,
                                    size_t source_column, size_t target_column,
                                    const double *costs, size_t cost_count,
                                    const cat89_allocator *allocator,
                                    cat89_graph **out)
{
    const cat89_presentation *schema;
    cat89_presentation_edge se, te;
    size_t vertices, edges, i;
    cat89_graph_edge_spec *spec;
    cat89_status status;
    if (out == NULL)
        return CAT89_INVALID;
    *out = NULL;
    if (category == NULL || instance == NULL)
        return CAT89_INVALID;
    schema = cat89_acset_schema(category);
    if (schema == NULL || !cat89_owns_obj(category, instance))
        return CAT89_DOMAIN;
    status = cat89_presentation_edge_at(schema, source_column, &se);
    if (status != CAT89_OK)
        return status;
    status = cat89_presentation_edge_at(schema, target_column, &te);
    if (status != CAT89_OK)
        return status;
    if (se.source != te.source || se.target != te.target)
        return CAT89_DOMAIN;
    status = cat89_acset_size(category, instance, se.target, &vertices);
    if (status != CAT89_OK)
        return status;
    status = cat89_acset_size(category, instance, se.source, &edges);
    if (status != CAT89_OK)
        return status;
    status = specs_new(edges, costs, cost_count, allocator, &spec);
    if (status != CAT89_OK)
        return status;
    for (i = 0; i < edges; ++i)
    {
        status = cat89_acset_apply(category, instance, source_column, i,
                                   &spec[i].source);
        if (status != CAT89_OK)
            break;
        status = cat89_acset_apply(category, instance, target_column, i,
                                   &spec[i].target);
        if (status != CAT89_OK)
            break;
    }
    if (status == CAT89_OK)
        status = cat89_graph_new(vertices, edges, spec, allocator, out);
    cat89_extension_free(allocator, spec);
    return status;
}
