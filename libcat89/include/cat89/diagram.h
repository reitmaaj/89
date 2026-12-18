#ifndef CAT89_DIAGRAM_H
#define CAT89_DIAGRAM_H

/* cat89/diagram.h - diagrams as functors.
 *
 * This named extension is part of the extended categorical API.
 * It includes <cat89.h> and only the extension headers its exposed
 * declarations require. */

#include <cat89.h>
#include <cat89/functor.h>

#ifdef __cplusplus
extern "C"
{
#endif

    typedef cat89_functor cat89_diagram;

#define cat89_diagram_source cat89_functor_source
#define cat89_diagram_target cat89_functor_target
#define cat89_diagram_map_obj cat89_functor_map_obj
#define cat89_diagram_map_mor cat89_functor_map_mor
#define cat89_diagram_retain cat89_functor_retain
#define cat89_diagram_release cat89_functor_release

#ifdef __cplusplus
}
#endif

#endif /* CAT89_DIAGRAM_H */
