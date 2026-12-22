#ifndef CAT89_PREDICATE_H
#define CAT89_PREDICATE_H

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Representable Boolean doctrine. A predicate on X is an ordinary
     * morphism X -> truth. Boolean laws, quantification adjunctions and
     * compatibility with pullbacks are provider contracts. */
    typedef struct cat89_predicate_doctrine cat89_predicate_doctrine;

    typedef struct cat89_predicate_ops
    {
        cat89_status (*top)(void *ctx, const cat89_obj *domain,
                            cat89_mor **out);
        cat89_status (*negate)(void *ctx, cat89_mor *p, cat89_mor **out);
        cat89_status (*meet)(void *ctx, cat89_mor *p, cat89_mor *q,
                             cat89_mor **out);
        cat89_status (*exists)(void *ctx, cat89_mor *f, cat89_mor *p,
                               cat89_mor **out);
        void (*destroy)(void *ctx);
    } cat89_predicate_ops;

    cat89_status cat89_predicate_new(cat89_category *category,
                                     const cat89_obj *truth,
                                     const cat89_predicate_ops *ops, void *ctx,
                                     const cat89_allocator *allocator,
                                     cat89_predicate_doctrine **out);
    /* Optional optimized join provider, selected at construction time.
     * NULL join preserves the derived De Morgan implementation. */
    cat89_status cat89_predicate_new_with_join(
        cat89_category *category, const cat89_obj *truth,
        const cat89_predicate_ops *ops,
        cat89_status (*join)(void *, cat89_mor *, cat89_mor *, cat89_mor **),
        void *ctx, const cat89_allocator *allocator,
        cat89_predicate_doctrine **out);
    cat89_status cat89_predicate_retain(cat89_predicate_doctrine *doctrine);
    void cat89_predicate_release(cat89_predicate_doctrine *doctrine);
    cat89_category *cat89_predicate_category(const cat89_predicate_doctrine *d);
    const cat89_obj *cat89_predicate_truth(const cat89_predicate_doctrine *d);

    cat89_status cat89_predicate_top(const cat89_predicate_doctrine *d,
                                     const cat89_obj *domain, cat89_mor **out);
    cat89_status cat89_predicate_bottom(const cat89_predicate_doctrine *d,
                                        const cat89_obj *domain,
                                        cat89_mor **out);
    cat89_status cat89_predicate_not(const cat89_predicate_doctrine *d,
                                     cat89_mor *p, cat89_mor **out);
    cat89_status cat89_predicate_meet(const cat89_predicate_doctrine *d,
                                      cat89_mor *p, cat89_mor *q,
                                      cat89_mor **out);
    cat89_status cat89_predicate_join(const cat89_predicate_doctrine *d,
                                      cat89_mor *p, cat89_mor *q,
                                      cat89_mor **out);
    cat89_status cat89_predicate_leq(const cat89_predicate_doctrine *d,
                                     const cat89_eq *eq, cat89_mor *p,
                                     cat89_mor *q, int *out);

    /* f : X -> Y. Reindex a predicate on Y to X; quantify one on X to Y. */
    cat89_status cat89_predicate_reindex(const cat89_predicate_doctrine *d,
                                         cat89_mor *f, cat89_mor *p,
                                         cat89_mor **out);
    cat89_status cat89_predicate_exists(const cat89_predicate_doctrine *d,
                                        cat89_mor *f, cat89_mor *p,
                                        cat89_mor **out);
    cat89_status cat89_predicate_forall(const cat89_predicate_doctrine *d,
                                        cat89_mor *f, cat89_mor *p,
                                        cat89_mor **out);

    /* Check the two quantifier adjunctions on p over dom(f) and q over cod(f).
     */
    cat89_status cat89_predicate_check_adjunctions(
        const cat89_predicate_doctrine *d, const cat89_eq *eq, cat89_mor *f,
        cat89_mor *p, cat89_mor *q, int *out_valid);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_PREDICATE_H */
