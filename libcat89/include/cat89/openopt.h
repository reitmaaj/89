#ifndef CAT89_OPENOPT_H
#define CAT89_OPENOPT_H

#include <cat89.h>
#include <cat89/optimization.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Compose two optimization problems by equating corresponding boundary
     * variables. Output variable order is left then right; internal variables
     * remain available for witness reconstruction. Offsets and objectives add.
     * Equal objective senses are required. Repeated ports are permitted.
     * Zero ports gives the independent monoidal product. This is an extended
     * formulation of variable identification, not a canonical quotient. */
    cat89_status cat89_openopt_glue(const cat89_opt_problem *left,
                                    const cat89_opt_problem *right,
                                    size_t ports, const size_t *left_ports,
                                    const size_t *right_ports,
                                    const cat89_allocator *allocator,
                                    cat89_opt_problem **out);

    /* Owned model with ordered input/output ports. Construction copies the
     * source model and both port arrays. Composition identifies matching
     * middle ports by equalities. Tensor is disjoint union. These operations
     * obey the open-model laws denotationally, not by structural equality
     * of the resulting extended formulations. */
    typedef struct cat89_openopt cat89_openopt;

    cat89_status cat89_openopt_new(const cat89_opt_problem *model,
                                   size_t inputs, const size_t *input,
                                   size_t outputs, const size_t *output,
                                   const cat89_allocator *allocator,
                                   cat89_openopt **out);
    void cat89_openopt_release(cat89_openopt *model);
    const cat89_opt_problem *cat89_openopt_problem(const cat89_openopt *model);
    size_t cat89_openopt_input_count(const cat89_openopt *model);
    size_t cat89_openopt_output_count(const cat89_openopt *model);
    const size_t *cat89_openopt_inputs(const cat89_openopt *model);
    const size_t *cat89_openopt_outputs(const cat89_openopt *model);
    cat89_status cat89_openopt_identity(size_t dimension, cat89_opt_sense sense,
                                        const cat89_allocator *allocator,
                                        cat89_openopt **out);
    cat89_status cat89_openopt_compose(const cat89_openopt *g,
                                       const cat89_openopt *f,
                                       const cat89_allocator *allocator,
                                       cat89_openopt **out);
    cat89_status cat89_openopt_tensor(const cat89_openopt *a,
                                      const cat89_openopt *b,
                                      const cat89_allocator *allocator,
                                      cat89_openopt **out);

#ifdef __cplusplus
}
#endif

#endif
