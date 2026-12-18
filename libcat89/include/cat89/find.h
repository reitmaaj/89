#ifndef CAT89_FIND_H
#define CAT89_FIND_H

/* cat89/find.h - finite universal-object finders.
 *
 * This named extension is part of the extended categorical API.
 * It includes <cat89.h> and only the extension headers its exposed
 * declarations require. */

#include <cat89.h>
#include <cat89/colimit.h>
#include <cat89/limit.h>

#ifdef __cplusplus
extern "C" {
#endif

cat89_status cat89_find_terminal(cat89_category *category,
                                 cat89_enum *enumeration,
                                 const cat89_obj **out_terminal);

cat89_status cat89_find_initial(cat89_category *category,
                                cat89_enum *enumeration,
                                const cat89_obj **out_initial);

/* The unique morphism x -> terminal (terminal is terminal). One owned result;
 * caller releases via cat89_mor_release(category, mor). */
cat89_status cat89_find_terminal_arrow(cat89_category *category,
                                       cat89_enum *enumeration,
                                       const cat89_obj *terminal,
                                       const cat89_obj *x, cat89_mor **out_mor);

/* The unique morphism initial -> x. One owned result. */
cat89_status cat89_find_initial_arrow(cat89_category *category,
                                      cat89_enum *enumeration,
                                      const cat89_obj *initial,
                                      const cat89_obj *x, cat89_mor **out_mor);

/* Find the binary product a x b in `category` (enumerated by `enumeration`)
 * and return a limit of the DISCRETE2 diagram mapping point a -> a and
 * point b -> b. One owned limit result; caller releases via
 * cat89_limit_release. */
cat89_status cat89_find_binary_product(cat89_category *category,
                                       cat89_enum *enumeration, cat89_eq *eq,
                                       const cat89_obj *a, const cat89_obj *b,
                                       const cat89_allocator *allocator,
                                       cat89_limit **out_limit,
                                       const cat89_obj **out_point_a,
                                       const cat89_obj **out_point_b);

/* Dual: find the binary coproduct a + b and return a colimit of the DISCRETE2
 * diagram mapping point a -> a and point b -> b. One owned colimit result;
 * caller releases via cat89_colimit_release. */
cat89_status cat89_find_binary_coproduct(cat89_category *category,
                                         cat89_enum *enumeration, cat89_eq *eq,
                                         const cat89_obj *a, const cat89_obj *b,
                                         const cat89_allocator *allocator,
                                         cat89_colimit **out_colimit,
                                         const cat89_obj **out_point_a,
                                         const cat89_obj **out_point_b);

/* Find the equalizer of parallel arrows f, g : X -> Y and return a limit of
 * the PARALLEL diagram. One owned limit result; caller releases via
 * cat89_limit_release. */
cat89_status cat89_find_equalizer(cat89_category *category,
                                  cat89_enum *enumeration, cat89_eq *eq,
                                  cat89_mor *f, cat89_mor *g,
                                  const cat89_allocator *allocator,
                                  cat89_limit **out_limit,
                                  const cat89_obj **out_point_a,
                                  const cat89_obj **out_point_b);

/* Dual: find the coequalizer of parallel arrows f, g : X -> Y and return a
 * colimit of the PARALLEL diagram. One owned colimit result; caller releases
 * via cat89_colimit_release. */
cat89_status cat89_find_coequalizer(cat89_category *category,
                                    cat89_enum *enumeration, cat89_eq *eq,
                                    cat89_mor *f, cat89_mor *g,
                                    const cat89_allocator *allocator,
                                    cat89_colimit **out_colimit,
                                    const cat89_obj **out_point_a,
                                    const cat89_obj **out_point_b);

/* Find the pullback of arrows f : X -> Z and g : Y -> Z (shared codomain) and
 * return a limit of the SPAN diagram. The three diagram shape points are
 * handed back through the optional out_pt0/out_pt1/out_pt2 parameters
 * (mapped to X, Y, Z). One owned limit result; caller releases via
 * cat89_limit_release. */
cat89_status
cat89_find_pullback(cat89_category *category, cat89_enum *enumeration,
                    cat89_eq *eq, cat89_mor *f, cat89_mor *g,
                    const cat89_allocator *allocator, cat89_limit **out_limit,
                    const cat89_obj **out_pt0, const cat89_obj **out_pt1,
                    const cat89_obj **out_pt2);

/* Dual: find the pushout of arrows f : X -> Y and g : X -> Z (shared domain)
 * and return a colimit of the COSPAN diagram. The three diagram shape points
 * are handed back through the optional out_pt0/out_pt1/out_pt2 parameters.
 * One owned colimit result; caller releases via cat89_colimit_release. */
cat89_status
cat89_find_pushout(cat89_category *category, cat89_enum *enumeration,
                   cat89_eq *eq, cat89_mor *f, cat89_mor *g,
                   const cat89_allocator *allocator,
                   cat89_colimit **out_colimit, const cat89_obj **out_pt0,
                   const cat89_obj **out_pt1, const cat89_obj **out_pt2);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_FIND_H */
