#ifndef CAT89_GRAPH_H
#define CAT89_GRAPH_H

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* A query observes a stable directed multigraph. Finite views have dense
     * vertices [0, vertices); implicit views use arbitrary stable size_t IDs.
     * Edge IDs identify individual arcs, including parallel arcs. Providers
     * must emit each outgoing edge once, in deterministic order, and propagate
     * emitter errors immediately. Contexts are borrowed for the query lifetime.
     * Successor callbacks and view transforms must not mutate graph semantics.
     */
    typedef struct cat89_graph_arc
    {
        size_t edge;
        size_t target;
        double cost;
    } cat89_graph_arc;

    typedef cat89_status (*cat89_graph_emit)(void *, const cat89_graph_arc *);
    typedef cat89_status (*cat89_graph_successors)(void *, size_t,
                                                   cat89_graph_emit, void *);

    typedef struct cat89_graph_view
    {
        void *ctx;
        cat89_graph_successors successors;
        int finite;
        size_t vertices;
    } cat89_graph_view;

    typedef struct cat89_graph_edge_spec
    {
        size_t source;
        size_t target;
        double cost;
    } cat89_graph_edge_spec;

    typedef struct cat89_graph cat89_graph;

    /* Immutable CSR topology. Input order defines edge IDs. Signed finite
     * weights are permitted in storage; weighted V1 search requires nonnegative
     * weights throughout the queried graph. The allocator is copied. */
    cat89_status cat89_graph_new(size_t vertices, size_t edges,
                                 const cat89_graph_edge_spec *arc,
                                 const cat89_allocator *allocator,
                                 cat89_graph **out);
    void cat89_graph_release(cat89_graph *graph);
    cat89_status cat89_graph_view_get(const cat89_graph *graph,
                                      cat89_graph_view *out);

    /* Snapshot adapters. NULL costs selects unit weights; otherwise exactly
     * one cost per edge, in FinSet/ACSet carrier order. */
    cat89_status cat89_graph_from_span(const cat89_category *category,
                                       const cat89_mor *source,
                                       const cat89_mor *target,
                                       const double *costs, size_t cost_count,
                                       const cat89_allocator *allocator,
                                       cat89_graph **out);
    cat89_status cat89_graph_from_acset(
        const cat89_category *category, const cat89_obj *instance,
        size_t source_column, size_t target_column, const double *costs,
        size_t cost_count, const cat89_allocator *allocator, cat89_graph **out);

    /* Borrowed filtered/reweighted view. The transform may change only cost
     * and keep. Store the transform object at a stable address for view use. */
    typedef cat89_status (*cat89_graph_transform_fn)(void *, size_t,
                                                     const cat89_graph_arc *,
                                                     int *keep, double *cost);
    typedef struct cat89_graph_transform
    {
        cat89_graph_view base;
        void *ctx;
        cat89_graph_transform_fn apply;
    } cat89_graph_transform;

    cat89_status cat89_graph_transform_view(cat89_graph_transform *transform,
                                            cat89_graph_view *out);

    /* Reverse a finite graph, preserving original edge IDs and costs. */
    cat89_status cat89_graph_reverse(const cat89_graph_view *view,
                                     const cat89_allocator *allocator,
                                     cat89_graph **out);

    typedef enum cat89_graph_algorithm
    {
        CAT89_GRAPH_BFS = 0,
        CAT89_GRAPH_DFS,
        CAT89_GRAPH_DIJKSTRA,
        CAT89_GRAPH_ASTAR,
        CAT89_GRAPH_MULTI_SOURCE
    } cat89_graph_algorithm;

    typedef enum cat89_graph_outcome
    {
        CAT89_GRAPH_COMPLETE = 0,
        CAT89_GRAPH_OPTIMAL,
        CAT89_GRAPH_FEASIBLE,
        CAT89_GRAPH_UNREACHABLE,
        CAT89_GRAPH_LIMIT,
        CAT89_GRAPH_CANCELLED
    } cat89_graph_outcome;

    typedef cat89_status (*cat89_graph_goal_fn)(void *, size_t, int *);
    typedef cat89_status (*cat89_graph_heuristic_fn)(void *, size_t, double *);

    /* Zero means unlimited. max_discovered bounds interned vertices;
     * max_expanded bounds expansion events, including reopenings;
     * max_examined_edges bounds both edge generation and examination.
     * max_memory is reserved for providers supporting a hard byte limit.
     * Providers without such support reject a nonzero value.
     * Cancellation callbacks return nonzero to stop. */
    typedef struct cat89_graph_options
    {
        size_t max_discovered;
        size_t max_expanded;
        size_t max_examined_edges;
        size_t max_memory;
        int (*cancelled)(void *);
        void *cancel_ctx;
    } cat89_graph_options;

    typedef struct cat89_graph_query
    {
        cat89_graph_algorithm algorithm;
        const size_t *sources;
        size_t source_count;
        cat89_graph_goal_fn goal;
        cat89_graph_heuristic_fn heuristic;
        void *ctx;
        /* Caller promises admissibility (including h(goal)=0). Without this
         * promise, a nonzero heuristic yields FEASIBLE, never OPTIMAL. */
        int heuristic_admissible;
    } cat89_graph_query;

    typedef struct cat89_graph_step
    {
        size_t source;
        cat89_graph_arc arc;
    } cat89_graph_step;

    typedef struct cat89_graph_record
    {
        size_t vertex;
        int has_predecessor;
        cat89_graph_step predecessor;
        double distance;
    } cat89_graph_record;

    /* Records are in first-discovery order. BFS/DFS distances count edges;
     * weighted searches sum costs. DFS distances are tree depths, not shortest
     * distances. Records may be tentative except after COMPLETE. A path is
     * present only on OPTIMAL/FEASIBLE (possibly zero steps).
     * Treat all fields as read-only after publication. */
    typedef struct cat89_graph_result
    {
        cat89_graph_outcome outcome;
        size_t discovered;
        size_t expanded;
        size_t generated_edges;
        size_t examined_edges;
        size_t record_count;
        cat89_graph_record *records;
        size_t start;
        size_t goal;
        double cost;
        size_t path_count;
        cat89_graph_step *path;
        cat89_allocator allocator;
    } cat89_graph_result;

    /* Provider construction helper; arrays and object use the same allocator.
     */
    cat89_status cat89_graph_result_new(size_t records, size_t steps,
                                        const cat89_allocator *allocator,
                                        cat89_graph_result **out);
    void cat89_graph_result_release(cat89_graph_result *result);

    typedef cat89_status (*cat89_graph_search_provider)(
        void *, const cat89_graph_view *, const cat89_graph_query *,
        const cat89_graph_options *, const cat89_allocator *,
        cat89_graph_result **);

    /* NULL options selects unlimited budgets. On errors *out is NULL.
     * Checks provider result shape, path continuity and cost before
     * publication. Does not re-enumerate the graph, so budgets cover all search
     * callbacks. Call path_validate independently for an additional
     * admissibility check. */
    cat89_status cat89_graph_search(const cat89_graph_view *view,
                                    const cat89_graph_query *query,
                                    const cat89_graph_options *options,
                                    cat89_graph_search_provider provider,
                                    void *provider_ctx,
                                    const cat89_allocator *allocator,
                                    cat89_graph_result **out);

    /* Independent replay against the same snapshot. No search budgets apply.
     * Returns OK with valid=0 for a nonmatching witness. */
    cat89_status cat89_graph_path_validate(const cat89_graph_view *view,
                                           const cat89_graph_query *query,
                                           const cat89_graph_result *result,
                                           int *valid);

    /* Map path vertices to borrowed objects and edges to owned morphisms.
     * Checks endpoint typing at each step; composes in traversal order.
     * Empty paths materialize the identity at start. */
    typedef cat89_status (*cat89_graph_object_fn)(void *, size_t,
                                                  const cat89_obj **);
    typedef cat89_status (*cat89_graph_morphism_fn)(void *, size_t,
                                                    cat89_mor **);
    cat89_status cat89_graph_path_morphism(const cat89_category *category,
                                           const cat89_graph_result *result,
                                           cat89_graph_object_fn object_at,
                                           cat89_graph_morphism_fn morphism_at,
                                           void *ctx, cat89_mor **out);

    typedef enum cat89_graph_analysis
    {
        CAT89_GRAPH_TOPOLOGICAL = 0,
        CAT89_GRAPH_COMPONENTS, /* weak components of a directed graph */
        CAT89_GRAPH_SCC
    } cat89_graph_analysis;

    typedef struct cat89_graph_analysis_result
    {
        cat89_graph_outcome outcome;
        int cyclic;        /* topological query only */
        size_t components; /* component queries only */
        size_t count;
        size_t *values; /* order, or component ID per vertex */
        cat89_allocator allocator;
    } cat89_graph_analysis_result;

    cat89_status
    cat89_graph_analysis_result_new(size_t count,
                                    const cat89_allocator *allocator,
                                    cat89_graph_analysis_result **out);
    void
    cat89_graph_analysis_result_release(cat89_graph_analysis_result *result);

    typedef cat89_status (*cat89_graph_analysis_provider)(
        void *, const cat89_graph_view *, cat89_graph_analysis,
        const cat89_graph_options *, const cat89_allocator *,
        cat89_graph_analysis_result **);

    cat89_status cat89_graph_analyze(const cat89_graph_view *view,
                                     cat89_graph_analysis analysis,
                                     const cat89_graph_options *options,
                                     cat89_graph_analysis_provider provider,
                                     void *provider_ctx,
                                     const cat89_allocator *allocator,
                                     cat89_graph_analysis_result **out);

#ifdef __cplusplus
}
#endif

#endif
