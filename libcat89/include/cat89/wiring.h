#ifndef CAT89_WIRING_H
#define CAT89_WIRING_H

#include <cat89.h>
#include <cat89/operad.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Directed acyclic typed wiring diagrams. Colours are ordered input/output
     * interfaces, each port carrying a size_t type. External inputs occupy
     * the first source slots; each box appends its output slots in order.
     * Box inputs refer only to earlier slots. Fan-out and unused outputs
     * are permitted. Diagram outputs refer to any available slot.
     *
     * Boxes are anonymous operadic input slots, not labelled operations.
     * Constructor copies the entire diagram; accessor views are borrowed.
     */
    typedef struct cat89_wiring cat89_wiring;

    typedef struct cat89_wiring_interface
    {
        size_t inputs;
        const size_t *input_types;
        size_t outputs;
        const size_t *output_types;
    } cat89_wiring_interface;

    typedef struct cat89_wiring_box
    {
        cat89_wiring_interface interface;
        const size_t *sources;
    } cat89_wiring_box;

    cat89_status cat89_wiring_new(const cat89_wiring_interface *boundary,
                                  const cat89_wiring_box *boxes, size_t count,
                                  const size_t *outputs,
                                  const cat89_allocator *allocator,
                                  cat89_wiring **out);
    void cat89_wiring_release(cat89_wiring *diagram);
    const cat89_wiring_interface *cat89_wiring_boundary(const cat89_wiring *d);
    size_t cat89_wiring_box_count(const cat89_wiring *d);
    cat89_status cat89_wiring_box_at(const cat89_wiring *d, size_t index,
                                     cat89_wiring_box *out);
    const size_t *cat89_wiring_outputs(const cat89_wiring *d);
    cat89_status cat89_wiring_identity(const cat89_wiring_interface *interface,
                                       const cat89_allocator *allocator,
                                       cat89_wiring **out);
    cat89_status cat89_wiring_insert(const cat89_wiring *outer, size_t slot,
                                     const cat89_wiring *inner,
                                     const cat89_allocator *allocator,
                                     cat89_wiring **out);
    int cat89_wiring_equal(const cat89_wiring *a, const cat89_wiring *b);

    /* Adapter for the generic operad interface. The provider context is a
     * borrowed const cat89_allocator * (NULL selects the default).
     * Operations are cat89_wiring pointers, colours are interface pointers.
     */
    const cat89_operad_ops *cat89_wiring_operad_provider(void);

#ifdef __cplusplus
}
#endif

#endif
