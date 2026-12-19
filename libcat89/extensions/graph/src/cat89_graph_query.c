#include "cat89.h"
#include <cat89/graph.h>
#include <float.h>
#include <string.h>

static int finite_cost(double value)
{
    return value >= -DBL_MAX && value <= DBL_MAX;
}

static int found(const cat89_graph_result *r)
{
    return r->outcome == CAT89_GRAPH_OPTIMAL ||
           r->outcome == CAT89_GRAPH_FEASIBLE;
}

static int valid_query(const cat89_graph_view *view,
                       const cat89_graph_query *query)
{
    size_t i;
    if (view == NULL || view->successors == NULL || query == NULL ||
        query->sources == NULL || query->source_count == 0 ||
        query->algorithm < CAT89_GRAPH_BFS ||
        query->algorithm > CAT89_GRAPH_MULTI_SOURCE)
        return 0;
    if (query->algorithm != CAT89_GRAPH_MULTI_SOURCE &&
        query->source_count != 1)
        return 0;
    if (query->algorithm == CAT89_GRAPH_ASTAR && query->goal == NULL)
        return 0;
    if (query->algorithm != CAT89_GRAPH_ASTAR && query->heuristic != NULL)
        return 0;
    if (view->finite)
        for (i = 0; i < query->source_count; ++i)
            if (query->sources[i] >= view->vertices)
                return 0;
    return 1;
}

static int path_shape(const cat89_graph_query *query,
                      const cat89_graph_result *r)
{
    size_t i, current;
    double sum, weight;
    int root;
    if (!found(r))
        return r->path_count == 0;
    if (query->goal == NULL || (r->path_count != 0 && r->path == NULL))
        return 0;
    root = 0;
    for (i = 0; i < query->source_count; ++i)
        if (query->sources[i] == r->start)
            root = 1;
    if (!root)
        return 0;
    current = r->start;
    sum = 0.0;
    for (i = 0; i < r->path_count; ++i)
    {
        if (r->path[i].source != current || !finite_cost(r->path[i].arc.cost))
            return 0;
        weight = query->algorithm == CAT89_GRAPH_BFS ||
                         query->algorithm == CAT89_GRAPH_DFS
                     ? 1.0
                     : r->path[i].arc.cost;
        if (weight < 0.0 || sum > DBL_MAX - weight)
            return 0;
        sum += weight;
        current = r->path[i].arc.target;
    }
    return current == r->goal && sum == r->cost;
}

cat89_status
cat89_graph_search(const cat89_graph_view *view, const cat89_graph_query *query,
                   const cat89_graph_options *options,
                   cat89_graph_search_provider provider, void *provider_ctx,
                   const cat89_allocator *allocator, cat89_graph_result **out)
{
    cat89_graph_options defaults;
    cat89_graph_result *r;
    cat89_status status;
    if (out == NULL)
        return CAT89_INVALID;
    *out = NULL;
    if (provider == NULL || !valid_query(view, query))
        return CAT89_INVALID;
    memset(&defaults, 0, sizeof(defaults));
    if (options == NULL)
        options = &defaults;
    r = NULL;
    status = provider(provider_ctx, view, query, options, allocator, &r);
    if (status != CAT89_OK)
    {
        cat89_graph_result_release(r);
        return status;
    }
    if (r == NULL || r->outcome < CAT89_GRAPH_COMPLETE ||
        r->outcome > CAT89_GRAPH_CANCELLED ||
        (r->record_count != 0 && r->records == NULL) ||
        r->record_count > r->discovered || !path_shape(query, r))
    {
        cat89_graph_result_release(r);
        return CAT89_CALLBACK;
    }
    *out = r;
    return CAT89_OK;
}

typedef struct replay_ctx
{
    const cat89_graph_step *step;
    int matched;
} replay_ctx;

static cat89_status replay_emit(void *ctx, const cat89_graph_arc *arc)
{
    replay_ctx *r = ctx;
    if (arc == NULL)
        return CAT89_INVALID;
    if (arc->edge == r->step->arc.edge && arc->target == r->step->arc.target &&
        arc->cost == r->step->arc.cost)
        r->matched = 1;
    return CAT89_OK;
}

cat89_status cat89_graph_path_validate(const cat89_graph_view *view,
                                       const cat89_graph_query *query,
                                       const cat89_graph_result *result,
                                       int *valid)
{
    size_t i;
    replay_ctx r;
    cat89_status status;
    int goal;
    if (valid == NULL)
        return CAT89_INVALID;
    *valid = 0;
    if (!valid_query(view, query) || result == NULL)
        return CAT89_INVALID;
    if (!found(result) || !path_shape(query, result))
        return CAT89_OK;
    for (i = 0; i < result->path_count; ++i)
    {
        r.step = &result->path[i];
        r.matched = 0;
        if (view->finite && (r.step->source >= view->vertices ||
                             r.step->arc.target >= view->vertices))
            return CAT89_OK;
        status = view->successors(view->ctx, r.step->source, replay_emit, &r);
        if (status != CAT89_OK)
            return status;
        if (!r.matched)
            return CAT89_OK;
    }
    goal = 0;
    status = query->goal(query->ctx, result->goal, &goal);
    if (status == CAT89_OK)
        *valid = goal != 0;
    return status;
}

cat89_status cat89_graph_path_morphism(const cat89_category *category,
                                       const cat89_graph_result *result,
                                       cat89_graph_object_fn object_at,
                                       cat89_graph_morphism_fn morphism_at,
                                       void *ctx, cat89_mor **out)
{
    const cat89_obj *start, *expected, *actual;
    cat89_mor *path, *edge, *next;
    cat89_status status;
    size_t i, current;
    if (out == NULL)
        return CAT89_INVALID;
    *out = NULL;
    if (category == NULL || result == NULL || object_at == NULL ||
        morphism_at == NULL || !found(result) ||
        (result->path_count != 0 && result->path == NULL))
        return CAT89_INVALID;
    status = object_at(ctx, result->start, &start);
    if (status != CAT89_OK)
        return status;
    status = cat89_identity(category, start, &path);
    if (status != CAT89_OK)
        return status;
    current = result->start;
    for (i = 0; i < result->path_count; ++i)
    {
        if (result->path[i].source != current)
        {
            status = CAT89_DOMAIN;
            break;
        }
        edge = NULL;
        status = morphism_at(ctx, result->path[i].arc.edge, &edge);
        if (status == CAT89_OK)
            status = object_at(ctx, result->path[i].arc.target, &expected);
        if (status == CAT89_OK)
            status = cat89_cod(category, edge, &actual);
        if (status == CAT89_OK && (!cat89_owns_obj(category, expected) ||
                                   !cat89_obj_same(category, expected, actual)))
            status = CAT89_DOMAIN;
        if (status == CAT89_OK)
            status = cat89_compose(category, edge, path, &next);
        cat89_mor_release(category, edge);
        if (status != CAT89_OK)
            break;
        cat89_mor_release(category, path);
        path = next;
        current = result->path[i].arc.target;
    }
    if (status == CAT89_OK && current != result->goal)
        status = CAT89_DOMAIN;
    if (status != CAT89_OK)
    {
        cat89_mor_release(category, path);
        return status;
    }
    *out = path;
    return CAT89_OK;
}

cat89_status cat89_graph_analyze(const cat89_graph_view *view,
                                 cat89_graph_analysis analysis,
                                 const cat89_graph_options *options,
                                 cat89_graph_analysis_provider provider,
                                 void *provider_ctx,
                                 const cat89_allocator *allocator,
                                 cat89_graph_analysis_result **out)
{
    cat89_graph_options defaults;
    cat89_graph_analysis_result *r;
    cat89_status status;
    if (out == NULL)
        return CAT89_INVALID;
    *out = NULL;
    if (view == NULL || view->successors == NULL || provider == NULL ||
        analysis < CAT89_GRAPH_TOPOLOGICAL || analysis > CAT89_GRAPH_SCC)
        return CAT89_INVALID;
    if (!view->finite)
        return CAT89_NOT_SUPPORTED;
    memset(&defaults, 0, sizeof(defaults));
    if (options == NULL)
        options = &defaults;
    r = NULL;
    status = provider(provider_ctx, view, analysis, options, allocator, &r);
    if (status != CAT89_OK)
    {
        cat89_graph_analysis_result_release(r);
        return status;
    }
    if (r == NULL ||
        (r->outcome != CAT89_GRAPH_COMPLETE &&
         r->outcome != CAT89_GRAPH_LIMIT &&
         r->outcome != CAT89_GRAPH_CANCELLED) ||
        (r->count != 0 && r->values == NULL) ||
        (r->outcome == CAT89_GRAPH_COMPLETE && !r->cyclic &&
         r->count != view->vertices))
    {
        cat89_graph_analysis_result_release(r);
        return CAT89_CALLBACK;
    }
    *out = r;
    return CAT89_OK;
}
