#ifndef CAT89_GRAPH_BOOST_H
#define CAT89_GRAPH_BOOST_H

#include <cat89.h>
#include <cat89/graph.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Optional Boost.Graph providers. ctx must be NULL.
     * No Boost or C++ types enter the public API.
     * Hard byte budgets are not supported; vertex/edge/expansion limits are. */
    cat89_status cat89_graph_boost_search(void *ctx,
                                          const cat89_graph_view *view,
                                          const cat89_graph_query *query,
                                          const cat89_graph_options *options,
                                          const cat89_allocator *allocator,
                                          cat89_graph_result **out);

    cat89_status cat89_graph_boost_analyze(void *ctx,
                                           const cat89_graph_view *view,
                                           cat89_graph_analysis analysis,
                                           const cat89_graph_options *options,
                                           const cat89_allocator *allocator,
                                           cat89_graph_analysis_result **out);

#ifdef __cplusplus
}
#endif

#endif
