#ifndef CAT89_CONSTRUCT_H
#define CAT89_CONSTRUCT_H

#include <cat89.h>
#include <cat89/colimit.h>
#include <cat89/diagram.h>
#include <cat89/limit.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* A construction provider, independent of exhaustive ambient search.
     * Shape enumeration is explicit, and the caller promises it enumerates
     * the entire finite diagram shape. Providers may decline unsupported
     * diagrams. The input diagram and enumeration are borrowed for the call.
     */
    typedef struct cat89_construct_ops
    {
        cat89_status (*limit)(void *ctx, cat89_diagram *diagram,
                              cat89_enum *shape,
                              const cat89_allocator *allocator,
                              cat89_limit **out);
        cat89_status (*colimit)(void *ctx, cat89_diagram *diagram,
                                cat89_enum *shape,
                                const cat89_allocator *allocator,
                                cat89_colimit **out);
    } cat89_construct_ops;

    cat89_status cat89_construct_limit(const cat89_construct_ops *ops,
                                       void *ctx, cat89_diagram *diagram,
                                       cat89_enum *shape,
                                       const cat89_allocator *allocator,
                                       cat89_limit **out);
    cat89_status cat89_construct_colimit(const cat89_construct_ops *ops,
                                         void *ctx, cat89_diagram *diagram,
                                         cat89_enum *shape,
                                         const cat89_allocator *allocator,
                                         cat89_colimit **out);

#ifdef __cplusplus
}
#endif

#endif
