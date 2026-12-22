#ifndef CAT89_H
#define CAT89_H

#include <stddef.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* cat89_allocator.h - injectable allocation for libcat89. */

    typedef struct cat89_allocator
    {
        void *ctx;

        void *(*alloc)(void *ctx, size_t size);

        void *(*realloc)(void *ctx, void *ptr, size_t size);

        void (*free)(void *ctx, void *ptr);
    } cat89_allocator;

    /* Return the process-default allocator (malloc/free based). */
    const cat89_allocator *cat89_allocator_default(void);

    /* cat89_status.h - single status domain for libcat89. */

    typedef enum cat89_status
    {
        CAT89_OK = 0,

        CAT89_NOT_FOUND = 1,

        CAT89_INVALID = -1,
        CAT89_DOMAIN = -2,
        CAT89_NOT_SUPPORTED = -3,
        CAT89_NOMEM = -4,
        CAT89_CALLBACK = -5
    } cat89_status;

    /* Return a stable, non-null textual name for a defined status value. */
    const char *cat89_status_name(cat89_status status);

    /* Return human-readable static text for a status; wording is not part of
     * the contract. Immutable static storage; allocation free; total. */
    const char *cat89_status_message(cat89_status status);

    /* cat89_core.h - the minimal category core.
     *
     * A category is represented by opaque handles (cat89_category, cat89_obj,
     * cat89_mor). A backend supplies the category_ops below and promises the
     * categorical laws (identity, associativity); the core enforces only the
     * mechanical typing captured by dom/cod/compose.
     *
     * Core.h must never include a higher-level header.
     */

    typedef struct cat89_category cat89_category;
    typedef struct cat89_obj cat89_obj;
    typedef struct cat89_mor cat89_mor;

    /* Category backend callbacks.
     *
     * dom/cod return a borrowed object handle.
     * identity returns one owned morphism (caller must release).
     * compose returns one owned morphism for g o f.
     * obj_same is structural object identity for typing; it must be an
     *   equivalence relation, must not allocate, and must not fail. It is NOT
     *   general categorical equality.
     * mor_retain/mor_release provide reference-style morphism lifetime.
     * owns_obj/owns_mor report whether a live handle presently belongs to this
     *   category (provenance, not semantic equality and not exclusive
     * ownership). Both must be safe on any live foreign handle: they must not
     * dereference or inspect the candidate, retain/release it, or call another
     *   representation-specific operation on it. Comparing the candidate
     * pointer against pointers already known to the backend is permitted. NULL
     * yields 0. category_destroy is optional; all others are required.
     */
    typedef struct cat89_category_ops
    {
        cat89_status (*dom)(void *ctx, const cat89_mor *mor,
                            const cat89_obj **out_obj);

        cat89_status (*cod)(void *ctx, const cat89_mor *mor,
                            const cat89_obj **out_obj);

        cat89_status (*identity)(void *ctx, const cat89_obj *obj,
                                 cat89_mor **out_mor);

        cat89_status (*compose)(void *ctx, const cat89_mor *g,
                                const cat89_mor *f, cat89_mor **out_mor);

        int (*obj_same)(void *ctx, const cat89_obj *a, const cat89_obj *b);

        cat89_status (*mor_retain)(void *ctx, cat89_mor *mor);

        void (*mor_release)(void *ctx, cat89_mor *mor);

        int (*owns_obj)(void *ctx, const cat89_obj *obj);

        int (*owns_mor)(void *ctx, const cat89_mor *mor);

        void (*category_destroy)(void *ctx);
    } cat89_category_ops;

    /* Construct a category. ops and its required callbacks must be non-null;
     * allocator == NULL selects the default allocator. On success *out != NULL.
     * The ops table and allocator are copied by value. */
    cat89_status cat89_category_new(const cat89_category_ops *ops, void *ctx,
                                    const cat89_allocator *allocator,
                                    cat89_category **out_category);

    /* Reference-counted category lifetime. Release no-ops on NULL. */
    cat89_status cat89_category_retain(cat89_category *category);

    void cat89_category_release(cat89_category *category);

    /* Domain/codomain of a morphism. Returned object handles are borrowed. */
    cat89_status cat89_dom(const cat89_category *category, const cat89_mor *mor,
                           const cat89_obj **out_obj);

    cat89_status cat89_cod(const cat89_category *category, const cat89_mor *mor,
                           const cat89_obj **out_obj);

    /* Identity on obj. Returns one owned morphism reference. */
    cat89_status cat89_identity(const cat89_category *category,
                                const cat89_obj *obj, cat89_mor **out_mor);

    /* Composition: out = g o f. Generic wrapper validates cod(f) vs dom(g) via
     * obj_same and returns CAT89_DOMAIN on mismatch without invoking backend
     * compose. Returns one owned morphism reference. */
    cat89_status cat89_compose(const cat89_category *category,
                               const cat89_mor *g, const cat89_mor *f,
                               cat89_mor **out_mor);

    /* Structural object identity (borrowed, backend-defined). Returns nonzero
     * iff structurally the same object for typing purposes. */
    int cat89_obj_same(const cat89_category *category, const cat89_obj *a,
                       const cat89_obj *b);

    /* Morphism reference lifetime. retain requires ownership of mor by
     * category; release is a no-op for NULL or foreign handles. */
    cat89_status cat89_mor_retain(const cat89_category *category,
                                  cat89_mor *mor);

    void cat89_mor_release(const cat89_category *category, cat89_mor *mor);

    /* Raw-handle provenance. Return exactly 0 or 1: 1 iff the handle is
     * presently valid for `category`. NULL category or handle yields 0. Safe on
     * live foreign handles (no dereference/inspect/retain/release of the
     * candidate). */
    int cat89_owns_obj(const cat89_category *category, const cat89_obj *obj);

    int cat89_owns_mor(const cat89_category *category, const cat89_mor *mor);

    /* cat89_eq.h - optional decidable-equality capability, bound to a category.
     *
     * Equality is orthogonal to the category core: no generic category
     * operation requires it. A checker that needs equality must be passed an
     * explicit cat89_eq. */

    typedef struct cat89_eq cat89_eq;

    typedef struct cat89_eq_ops
    {
        cat89_status (*obj_equal)(void *ctx, const cat89_obj *a,
                                  const cat89_obj *b, int *out_equal);

        cat89_status (*mor_equal)(void *ctx, const cat89_mor *f,
                                  const cat89_mor *g, int *out_equal);

        void (*destroy)(void *ctx);
    } cat89_eq_ops;

    /* Construct an equality capability over `category`. The capability retains
     * the category. ops must be non-null; obj_equal or mor_equal may be null
     * when that direction is unsupported. allocator == NULL selects the
     * default. */
    cat89_status cat89_eq_new(cat89_category *category, const cat89_eq_ops *ops,
                              void *ctx, const cat89_allocator *allocator,
                              cat89_eq **out_eq);

    /* Decide equality of objects/morphisms. out_equal receives exactly 0 or 1
     * and is initialized to 0 before the operation. */
    cat89_status cat89_obj_equal(const cat89_eq *eq, const cat89_obj *a,
                                 const cat89_obj *b, int *out_equal);

    cat89_status cat89_mor_equal(const cat89_eq *eq, const cat89_mor *f,
                                 const cat89_mor *g, int *out_equal);

    /* Borrowed category handle the capability is bound to. */
    cat89_category *cat89_eq_category(const cat89_eq *eq);

    /* Reference-counted lifetime. */
    cat89_status cat89_eq_retain(cat89_eq *eq);

    void cat89_eq_release(cat89_eq *eq);

    /* cat89_enum.h - optional enumeration capability, bound to a category.
     *
     * Enumeration is independent of equality and of the category core. A
     * backend may expose object, morphism, or hom enumeration, any subset
     * thereof; an absent operation yields CAT89_NOT_SUPPORTED. Object iterators
     * yield borrowed object handles; morphism iterators yield owned morphism
     * references the caller releases through the category. */

    typedef struct cat89_enum cat89_enum;

    typedef struct cat89_obj_iter cat89_obj_iter;
    typedef struct cat89_mor_iter cat89_mor_iter;

    typedef struct cat89_enum_ops
    {
        cat89_status (*obj_iter_open)(void *ctx, cat89_obj_iter **out_iter);

        cat89_status (*obj_iter_next)(void *ctx, cat89_obj_iter *iter,
                                      const cat89_obj **out_obj, int *out_done);

        void (*obj_iter_close)(void *ctx, cat89_obj_iter *iter);

        cat89_status (*mor_iter_open)(void *ctx, cat89_mor_iter **out_iter);

        cat89_status (*mor_iter_next)(void *ctx, cat89_mor_iter *iter,
                                      cat89_mor **out_mor, int *out_done);

        void (*mor_iter_close)(void *ctx, cat89_mor_iter *iter);

        cat89_status (*hom_iter_open)(void *ctx, const cat89_obj *dom,
                                      const cat89_obj *cod,
                                      cat89_mor_iter **out_iter);

        void (*destroy)(void *ctx);
    } cat89_enum_ops;

    /* Construct an enumeration capability over `category`; retains the
     * category. ops may be non-null with any subset of callbacks non-null. */
    cat89_status cat89_enum_new(cat89_category *category,
                                const cat89_enum_ops *ops, void *ctx,
                                const cat89_allocator *allocator,
                                cat89_enum **out_enum);

    /* Object enumeration (borrowed objects). Each next operation requires
     * both output pointers and initializes them before backend dispatch. */
    cat89_status cat89_obj_iter_open(const cat89_enum *enumeration,
                                     cat89_obj_iter **out_iter);

    cat89_status cat89_obj_iter_next(const cat89_enum *enumeration,
                                     cat89_obj_iter *iter,
                                     const cat89_obj **out_obj, int *out_done);

    void cat89_obj_iter_close(const cat89_enum *enumeration,
                              cat89_obj_iter *iter);

    /* Morphism enumeration (owned morphism per returned item). */
    cat89_status cat89_mor_iter_open(const cat89_enum *enumeration,
                                     cat89_mor_iter **out_iter);

    cat89_status cat89_mor_iter_next(const cat89_enum *enumeration,
                                     cat89_mor_iter *iter, cat89_mor **out_mor,
                                     int *out_done);

    void cat89_mor_iter_close(const cat89_enum *enumeration,
                              cat89_mor_iter *iter);

    /* Hom-set enumeration (owned morphism per returned item). */
    cat89_status cat89_hom_iter_open(const cat89_enum *enumeration,
                                     const cat89_obj *dom, const cat89_obj *cod,
                                     cat89_mor_iter **out_iter);

    cat89_status cat89_hom_iter_next(const cat89_enum *enumeration,
                                     cat89_mor_iter *iter, cat89_mor **out_mor,
                                     int *out_done);

    void cat89_hom_iter_close(const cat89_enum *enumeration,
                              cat89_mor_iter *iter);

    /* Borrowed category handle the capability is bound to. */
    cat89_category *cat89_enum_category(const cat89_enum *enumeration);

    cat89_status cat89_enum_retain(cat89_enum *enumeration);

    void cat89_enum_release(cat89_enum *enumeration);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_H */
