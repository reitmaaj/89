#include "cat89.h"
#include <cat89/extension.h>
#include <cat89/graph.h>
#include <float.h>
#include <string.h>

struct cat89_graph
{
    cat89_allocator allocator;
    size_t vertices;
    size_t *offset;
    cat89_graph_arc *arcs;
};

typedef struct indexed_edge
{
    size_t source;
    cat89_graph_arc arc;
} indexed_edge;

static int finite_cost(double cost)
{
    return cost >= -DBL_MAX && cost <= DBL_MAX;
}

static cat89_status array_new(const cat89_allocator *allocator, size_t n,
                              size_t elem, void **out)
{
    size_t bytes;
    *out = NULL;
    if (cat89_extension_size_mul(n, elem, &bytes) != CAT89_OK)
        return CAT89_NOMEM;
    if (bytes == 0)
        return CAT89_OK;
    *out = cat89_extension_alloc(allocator, bytes);
    if (*out == NULL)
        return CAT89_NOMEM;
    return CAT89_OK;
}

void cat89_graph_release(cat89_graph *graph)
{
    cat89_allocator allocator;
    if (graph == NULL)
        return;
    allocator = graph->allocator;
    cat89_extension_free(&allocator, graph->offset);
    cat89_extension_free(&allocator, graph->arcs);
    cat89_extension_free(&allocator, graph);
}

static cat89_status graph_index(size_t vertices, size_t edges,
                                const indexed_edge *arc,
                                const cat89_allocator *allocator,
                                cat89_graph **out)
{
    cat89_graph *graph;
    size_t n, i;
    size_t *cursor;
    void *ptr;
    cat89_status status;

    *out = NULL;
    if (cat89_extension_size_add(vertices, 1, &n) != CAT89_OK)
        return CAT89_NOMEM;
    for (i = 0; i < edges; ++i)
        if (arc[i].source >= vertices || arc[i].arc.target >= vertices ||
            !finite_cost(arc[i].arc.cost))
            return CAT89_DOMAIN;
    graph = cat89_extension_alloc(allocator, sizeof(*graph));
    if (graph == NULL)
        return CAT89_NOMEM;
    graph->allocator =
        *(allocator != NULL ? allocator : cat89_allocator_default());
    graph->vertices = vertices;
    graph->offset = NULL;
    graph->arcs = NULL;
    cursor = NULL;
    status = array_new(&graph->allocator, n, sizeof(size_t), &ptr);
    if (status != CAT89_OK)
        goto fail;
    graph->offset = ptr;
    if (graph->offset == NULL)
    {
        status = CAT89_NOMEM;
        goto fail;
    }
    status = array_new(&graph->allocator, edges, sizeof(cat89_graph_arc), &ptr);
    if (status != CAT89_OK)
        goto fail;
    graph->arcs = ptr;
    status = array_new(&graph->allocator, vertices, sizeof(size_t), &ptr);
    if (status != CAT89_OK)
        goto fail;
    cursor = ptr;
    if ((vertices != 0 && cursor == NULL) ||
        (edges != 0 && graph->arcs == NULL))
    {
        status = CAT89_NOMEM;
        goto fail;
    }
    for (i = 0; i < n; ++i)
        graph->offset[i] = 0;
    for (i = 0; i < edges; ++i)
        ++graph->offset[arc[i].source + 1];
    for (i = 0; i < vertices; ++i)
    {
        graph->offset[i + 1] += graph->offset[i];
        cursor[i] = graph->offset[i];
    }
    for (i = 0; i < edges; ++i)
        graph->arcs[cursor[arc[i].source]++] = arc[i].arc;
    cat89_extension_free(&graph->allocator, cursor);
    *out = graph;
    return CAT89_OK;
fail:
    cat89_extension_free(&graph->allocator, cursor);
    cat89_graph_release(graph);
    return status;
}

cat89_status cat89_graph_new(size_t vertices, size_t edges,
                             const cat89_graph_edge_spec *arc,
                             const cat89_allocator *allocator,
                             cat89_graph **out)
{
    indexed_edge *indexed;
    size_t i;
    void *ptr;
    cat89_status status;
    if (out == NULL)
        return CAT89_INVALID;
    *out = NULL;
    if (edges != 0 && arc == NULL)
        return CAT89_INVALID;
    status = array_new(allocator, edges, sizeof(*indexed), &ptr);
    if (status != CAT89_OK)
        return status;
    indexed = ptr;
    if (edges != 0 && indexed == NULL)
        return CAT89_NOMEM;
    for (i = 0; i < edges; ++i)
    {
        indexed[i].source = arc[i].source;
        indexed[i].arc.edge = i;
        indexed[i].arc.target = arc[i].target;
        indexed[i].arc.cost = arc[i].cost;
    }
    status = graph_index(vertices, edges, indexed, allocator, out);
    cat89_extension_free(allocator, indexed);
    return status;
}

static cat89_status graph_successors(void *ctx, size_t source,
                                     cat89_graph_emit emit, void *emit_ctx)
{
    const cat89_graph *graph = ctx;
    size_t i;
    cat89_status status;
    if (graph == NULL || emit == NULL || source >= graph->vertices)
        return CAT89_INVALID;
    for (i = graph->offset[source]; i < graph->offset[source + 1]; ++i)
    {
        status = emit(emit_ctx, &graph->arcs[i]);
        if (status != CAT89_OK)
            return status;
    }
    return CAT89_OK;
}

cat89_status cat89_graph_view_get(const cat89_graph *graph,
                                  cat89_graph_view *out)
{
    if (graph == NULL || out == NULL)
        return CAT89_INVALID;
    out->ctx = (void *)graph;
    out->successors = graph_successors;
    out->finite = 1;
    out->vertices = graph->vertices;
    return CAT89_OK;
}

typedef struct transform_ctx
{
    cat89_graph_transform *transform;
    size_t source;
    cat89_graph_emit emit;
    void *emit_ctx;
} transform_ctx;

static cat89_status transform_emit(void *ctx, const cat89_graph_arc *arc)
{
    transform_ctx *t = ctx;
    cat89_graph_arc modified;
    int keep;
    cat89_status status;
    if (arc == NULL)
        return CAT89_INVALID;
    modified = *arc;
    keep = 1;
    status = t->transform->apply(t->transform->ctx, t->source, arc, &keep,
                                 &modified.cost);
    if (status != CAT89_OK || !keep)
        return status;
    if (!finite_cost(modified.cost))
        return CAT89_DOMAIN;
    return t->emit(t->emit_ctx, &modified);
}

static cat89_status transform_successors(void *ctx, size_t source,
                                         cat89_graph_emit emit, void *emit_ctx)
{
    cat89_graph_transform *transform = ctx;
    transform_ctx t;
    t.transform = transform;
    t.source = source;
    t.emit = emit;
    t.emit_ctx = emit_ctx;
    return transform->base.successors(transform->base.ctx, source,
                                      transform_emit, &t);
}

cat89_status cat89_graph_transform_view(cat89_graph_transform *transform,
                                        cat89_graph_view *out)
{
    if (transform == NULL || out == NULL || transform->apply == NULL ||
        transform->base.successors == NULL)
        return CAT89_INVALID;
    *out = transform->base;
    out->ctx = transform;
    out->successors = transform_successors;
    return CAT89_OK;
}

typedef struct reverse_ctx
{
    size_t source;
    size_t vertices;
    const cat89_allocator *allocator;
    cat89_extension_vec edges;
} reverse_ctx;

static cat89_status reverse_emit(void *ctx, const cat89_graph_arc *arc)
{
    reverse_ctx *r = ctx;
    indexed_edge e;
    if (arc == NULL || arc->target >= r->vertices || !finite_cost(arc->cost))
        return CAT89_DOMAIN;
    e.source = arc->target;
    e.arc = *arc;
    e.arc.target = r->source;
    return cat89_extension_vec_push(&r->edges, r->allocator, &e);
}

cat89_status cat89_graph_reverse(const cat89_graph_view *view,
                                 const cat89_allocator *allocator,
                                 cat89_graph **out)
{
    reverse_ctx r;
    cat89_status status;
    if (out == NULL)
        return CAT89_INVALID;
    *out = NULL;
    if (view == NULL || view->successors == NULL)
        return CAT89_INVALID;
    if (!view->finite)
        return CAT89_NOT_SUPPORTED;
    r.vertices = view->vertices;
    r.allocator = allocator;
    cat89_extension_vec_init(&r.edges, sizeof(indexed_edge));
    status = CAT89_OK;
    for (r.source = 0; r.source < r.vertices; ++r.source)
    {
        status = view->successors(view->ctx, r.source, reverse_emit, &r);
        if (status != CAT89_OK)
            break;
    }
    if (status == CAT89_OK)
        status =
            graph_index(r.vertices, r.edges.len, r.edges.data, allocator, out);
    cat89_extension_vec_free(&r.edges, allocator);
    return status;
}

cat89_status cat89_graph_result_new(size_t records, size_t steps,
                                    const cat89_allocator *allocator,
                                    cat89_graph_result **out)
{
    cat89_graph_result *result;
    void *ptr;
    cat89_status status;
    if (out == NULL)
        return CAT89_INVALID;
    *out = NULL;
    result = cat89_extension_alloc(allocator, sizeof(*result));
    if (result == NULL)
        return CAT89_NOMEM;
    memset(result, 0, sizeof(*result));
    result->allocator =
        *(allocator != NULL ? allocator : cat89_allocator_default());
    status =
        array_new(&result->allocator, records, sizeof(*result->records), &ptr);
    if (status != CAT89_OK)
        goto fail;
    result->records = ptr;
    status = array_new(&result->allocator, steps, sizeof(*result->path), &ptr);
    if (status != CAT89_OK)
        goto fail;
    result->path = ptr;
    result->record_count = records;
    result->path_count = steps;
    *out = result;
    return CAT89_OK;
fail:
    cat89_graph_result_release(result);
    return status;
}

void cat89_graph_result_release(cat89_graph_result *result)
{
    cat89_allocator allocator;
    if (result == NULL)
        return;
    allocator = result->allocator;
    cat89_extension_free(&allocator, result->records);
    cat89_extension_free(&allocator, result->path);
    cat89_extension_free(&allocator, result);
}

cat89_status cat89_graph_analysis_result_new(size_t count,
                                             const cat89_allocator *allocator,
                                             cat89_graph_analysis_result **out)
{
    cat89_graph_analysis_result *result;
    void *ptr;
    cat89_status status;
    if (out == NULL)
        return CAT89_INVALID;
    *out = NULL;
    result = cat89_extension_alloc(allocator, sizeof(*result));
    if (result == NULL)
        return CAT89_NOMEM;
    memset(result, 0, sizeof(*result));
    result->allocator =
        *(allocator != NULL ? allocator : cat89_allocator_default());
    status = array_new(&result->allocator, count, sizeof(size_t), &ptr);
    if (status != CAT89_OK)
    {
        cat89_graph_analysis_result_release(result);
        return status;
    }
    result->values = ptr;
    result->count = count;
    *out = result;
    return CAT89_OK;
}

void cat89_graph_analysis_result_release(cat89_graph_analysis_result *result)
{
    cat89_allocator allocator;
    if (result == NULL)
        return;
    allocator = result->allocator;
    cat89_extension_free(&allocator, result->values);
    cat89_extension_free(&allocator, result);
}
