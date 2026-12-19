#include "cat89.h"
#include "cat89/cocone.h"
#include "cat89/colimit.h"
#include "cat89/cone.h"
#include "cat89/diagram.h"
#include "cat89/limit.h"
#include <cat89/construct.h>
#include <stddef.h>

static int valid(cat89_diagram *diagram, cat89_enum *shape)
{
    return diagram != NULL && shape != NULL &&
           cat89_enum_category(shape) == cat89_diagram_source(diagram);
}

cat89_status cat89_construct_limit(const cat89_construct_ops *ops, void *ctx,
                                   cat89_diagram *diagram, cat89_enum *shape,
                                   const cat89_allocator *allocator,
                                   cat89_limit **out)
{
    cat89_limit *witness = NULL;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (ops == NULL || !valid(diagram, shape))
    {
        return CAT89_INVALID;
    }
    if (ops->limit == NULL)
    {
        return CAT89_NOT_SUPPORTED;
    }
    st = ops->limit(ctx, diagram, shape, allocator, &witness);
    if (st == CAT89_OK &&
        (witness == NULL ||
         cat89_cone_diagram(cat89_limit_cone(witness)) != diagram))
    {
        st = CAT89_CALLBACK;
    }
    if (st != CAT89_OK)
    {
        cat89_limit_release(witness);
        return st;
    }
    *out = witness;
    return CAT89_OK;
}

cat89_status cat89_construct_colimit(const cat89_construct_ops *ops, void *ctx,
                                     cat89_diagram *diagram, cat89_enum *shape,
                                     const cat89_allocator *allocator,
                                     cat89_colimit **out)
{
    cat89_colimit *witness = NULL;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (ops == NULL || !valid(diagram, shape))
    {
        return CAT89_INVALID;
    }
    if (ops->colimit == NULL)
    {
        return CAT89_NOT_SUPPORTED;
    }
    st = ops->colimit(ctx, diagram, shape, allocator, &witness);
    if (st == CAT89_OK &&
        (witness == NULL ||
         cat89_cocone_diagram(cat89_colimit_cocone(witness)) != diagram))
    {
        st = CAT89_CALLBACK;
    }
    if (st != CAT89_OK)
    {
        cat89_colimit_release(witness);
        return st;
    }
    *out = witness;
    return CAT89_OK;
}
