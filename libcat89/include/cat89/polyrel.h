#ifndef CAT89_POLYREL_H
#define CAT89_POLYREL_H

#include <cat89.h>
#include <cat89/openopt.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* A polyhedral relation is an open continuous feasibility model; hidden
     * variables are existential. The constructor rejects nonzero objectives,
     * integer variables and quadratic terms. It returns an ordinary openopt
     * object, usable with openopt composition and tensor. */
    cat89_status cat89_polyrel_new(const cat89_opt_problem *model,
                                   size_t inputs, const size_t *input,
                                   size_t outputs, const size_t *output,
                                   const cat89_allocator *allocator,
                                   cat89_openopt **out);

    /* One sparse row per output coordinate of y = Ax + b. Strictly increasing
     * input indices; finite nonzero coefficients; offset may be zero.
     * A linear map is the special case b=0 in every row. */
    typedef struct cat89_polyrel_affine_row
    {
        size_t count;
        const size_t *columns;
        const double *values;
        double offset;
    } cat89_polyrel_affine_row;

    cat89_status cat89_polyrel_affine(size_t inputs, size_t outputs,
                                      const cat89_polyrel_affine_row *rows,
                                      const cat89_allocator *allocator,
                                      cat89_openopt **out);

    /* Produce a closed feasibility problem with boundary fixed to x and y.
     * Repeated ports generate separate equalities (incompatible values make
     * the model infeasible). Caller owns the resulting problem. */
    cat89_status cat89_polyrel_membership(const cat89_openopt *relation,
                                          const double *x, size_t nx,
                                          const double *y, size_t ny,
                                          const cat89_allocator *allocator,
                                          cat89_opt_problem **out);

    /* Categories of finite-dimensional real spaces. LINEAR and AFFINE admit
     * only graphs of total maps; RELATION also admits arbitrary polyhedra.
     * Coefficients denote the exact real values of their double literals.
     * Composition retains equations, so no rounded matrix products enter
     * categorical semantics. Numerical membership solves remain approximate.
     * No general decidable morphism equality capability is advertised. */
    typedef enum cat89_polyrel_kind
    {
        CAT89_POLYREL_LINEAR = 0,
        CAT89_POLYREL_AFFINE,
        CAT89_POLYREL_RELATION
    } cat89_polyrel_kind;

    cat89_status cat89_polyrel_category_new(cat89_polyrel_kind kind,
                                            const cat89_allocator *allocator,
                                            cat89_category **out);
    cat89_status cat89_polyrel_obj(cat89_category *category, size_t dimension,
                                   const cat89_obj **out);
    cat89_status cat89_polyrel_dimension(const cat89_category *category,
                                         const cat89_obj *obj, size_t *out);
    cat89_status cat89_polyrel_map(cat89_category *category,
                                   const cat89_obj *source,
                                   const cat89_obj *target,
                                   const cat89_polyrel_affine_row *rows,
                                   size_t count, cat89_mor **out);
    /* Only the RELATION category accepts arbitrary feasibility models. */
    cat89_status cat89_polyrel_mor(cat89_category *category,
                                   const cat89_openopt *relation,
                                   cat89_mor **out);
    /* Borrowed graph, valid while the morphism and category remain live. */
    const cat89_openopt *cat89_polyrel_graph(const cat89_category *category,
                                             const cat89_mor *mor);
    cat89_status cat89_polyrel_direct_sum(cat89_category *category,
                                          const cat89_mor *a,
                                          const cat89_mor *b, cat89_mor **out);

#ifdef __cplusplus
}
#endif

#endif
