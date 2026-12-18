#ifndef CAT89_FINSET_CONSTRUCT_H
#define CAT89_FINSET_CONSTRUCT_H

#include <cat89.h>
#include <cat89/construct.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* General finite diagram constructions in FinSet. Limit construction
     * enumerates the product of the diagram's object cardinalities and
     * keeps compatible tuples. Colimit construction uses a disjoint union
     * and union-find. Empty diagram: singleton limit, empty colimit.
     *
     * The diagram must be lawful and stable; its shape enumeration must be
     * finite, exhaustive and free of duplicate objects. No enumeration of
     * the ambient FinSet category is needed.
     */
    const cat89_construct_ops *cat89_finset_construct_provider(void);

#ifdef __cplusplus
}
#endif

#endif
