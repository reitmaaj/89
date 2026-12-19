#include "cat89.h"
#include "cat89/operad.h"
#include <cat89/extension.h>
#include <cat89/wiring.h>
#include <string.h>

struct cat89_wiring
{
    cat89_allocator allocator;
    cat89_wiring_interface boundary;
    cat89_extension_vec boxes;
    cat89_extension_vec types;
    const size_t *outputs;
    const void **colors;
};

static void drop(const cat89_allocator *a, const void *p)
{
    if (p != NULL)
    {
        cat89_extension_free(a, (void *)p);
    }
}

static cat89_status copy(const cat89_allocator *a, const size_t *p, size_t n,
                         const size_t **out)
{
    size_t bytes;
    size_t *v;
    cat89_status st;

    *out = NULL;
    if (n == 0)
    {
        return CAT89_OK;
    }
    if (p == NULL)
    {
        return CAT89_INVALID;
    }
    st = cat89_extension_size_mul(n, sizeof(size_t), &bytes);
    if (st != CAT89_OK)
    {
        return st;
    }
    v = cat89_extension_alloc(a, bytes);
    if (v == NULL)
    {
        return CAT89_NOMEM;
    }
    memcpy(v, p, bytes);
    *out = v;
    return CAT89_OK;
}

static void clear_interface(const cat89_allocator *a, cat89_wiring_interface *i)
{
    drop(a, i->input_types);
    drop(a, i->output_types);
    i->input_types = NULL;
    i->output_types = NULL;
}

static cat89_status copy_interface(const cat89_allocator *a,
                                   const cat89_wiring_interface *source,
                                   cat89_wiring_interface *out)
{
    cat89_status st;

    out->inputs = source->inputs;
    out->outputs = source->outputs;
    out->input_types = NULL;
    out->output_types = NULL;
    st = copy(a, source->input_types, source->inputs, &out->input_types);
    if (st == CAT89_OK)
    {
        st = copy(a, source->output_types, source->outputs, &out->output_types);
    }
    if (st != CAT89_OK)
    {
        clear_interface(a, out);
    }
    return st;
}

static int same_array(const size_t *a, const size_t *b, size_t n)
{
    size_t i;

    if (n != 0 && (a == NULL || b == NULL))
    {
        return 0;
    }
    for (i = 0; i < n; ++i)
    {
        if (a[i] != b[i])
        {
            return 0;
        }
    }
    return 1;
}

static int same_interface(const cat89_wiring_interface *a,
                          const cat89_wiring_interface *b)
{
    return a != NULL && b != NULL && a->inputs == b->inputs &&
           a->outputs == b->outputs &&
           same_array(a->input_types, b->input_types, a->inputs) &&
           same_array(a->output_types, b->output_types, a->outputs);
}

static cat89_wiring_box *box_at(const cat89_wiring *d, size_t index)
{
    return cat89_extension_vec_at(&d->boxes, index);
}

void cat89_wiring_release(cat89_wiring *d)
{
    cat89_wiring_box *b;
    size_t i;
    cat89_allocator a;

    if (d == NULL)
    {
        return;
    }
    a = d->allocator;
    for (i = 0; i < d->boxes.len; ++i)
    {
        b = box_at(d, i);
        clear_interface(&a, &b->interface);
        drop(&a, b->sources);
    }
    clear_interface(&a, &d->boundary);
    drop(&a, d->outputs);
    drop(&a, d->colors);
    cat89_extension_vec_free(&d->boxes, &a);
    cat89_extension_vec_free(&d->types, &a);
    cat89_extension_free(&a, d);
}

static cat89_status add_types(cat89_wiring *d, const size_t *types, size_t n)
{
    size_t i;
    cat89_status st = CAT89_OK;

    if (n != 0 && types == NULL)
    {
        return CAT89_INVALID;
    }
    for (i = 0; i < n && st == CAT89_OK; ++i)
    {
        st = cat89_extension_vec_push(&d->types, &d->allocator, &types[i]);
    }
    return st;
}

static cat89_status start(const cat89_wiring_interface *boundary,
                          const cat89_allocator *allocator, cat89_wiring **out)
{
    cat89_wiring *d;
    cat89_status st;

    *out = NULL;
    if (boundary == NULL)
    {
        return CAT89_INVALID;
    }
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    if (allocator->alloc == NULL || allocator->free == NULL)
    {
        return CAT89_INVALID;
    }
    d = cat89_extension_alloc(allocator, sizeof(*d));
    if (d == NULL)
    {
        return CAT89_NOMEM;
    }
    d->allocator = *allocator;
    d->outputs = NULL;
    d->colors = NULL;
    cat89_extension_vec_init(&d->boxes, sizeof(cat89_wiring_box));
    cat89_extension_vec_init(&d->types, sizeof(size_t));
    st = copy_interface(allocator, boundary, &d->boundary);
    if (st == CAT89_OK)
    {
        st = add_types(d, boundary->input_types, boundary->inputs);
    }
    if (st != CAT89_OK)
    {
        cat89_wiring_release(d);
        return st;
    }
    *out = d;
    return CAT89_OK;
}

static cat89_status check_sources(const cat89_wiring *d, const size_t *types,
                                  const size_t *sources, size_t n)
{
    size_t i;
    const size_t *actual;

    if (n != 0 && (types == NULL || sources == NULL))
    {
        return CAT89_INVALID;
    }
    for (i = 0; i < n; ++i)
    {
        actual = cat89_extension_vec_at(&d->types, sources[i]);
        if (actual == NULL || *actual != types[i])
        {
            return CAT89_DOMAIN;
        }
    }
    return CAT89_OK;
}

static cat89_status append(cat89_wiring *d, const cat89_wiring_interface *i,
                           const size_t *sources)
{
    cat89_wiring_box b;
    size_t previous = d->types.len;
    cat89_status st;

    st = check_sources(d, i->input_types, sources, i->inputs);
    if (st != CAT89_OK)
    {
        return st;
    }
    b.sources = NULL;
    st = copy_interface(&d->allocator, i, &b.interface);
    if (st == CAT89_OK)
    {
        st = copy(&d->allocator, sources, i->inputs, &b.sources);
    }
    if (st == CAT89_OK)
    {
        st = add_types(d, i->output_types, i->outputs);
    }
    if (st == CAT89_OK)
    {
        st = cat89_extension_vec_push(&d->boxes, &d->allocator, &b);
    }
    if (st != CAT89_OK)
    {
        clear_interface(&d->allocator, &b.interface);
        drop(&d->allocator, b.sources);
        d->types.len = previous;
    }
    return st;
}

static cat89_status finish(cat89_wiring *d, const size_t *outputs)
{
    size_t bytes;
    size_t i;
    cat89_status st;

    st = check_sources(d, d->boundary.output_types, outputs,
                       d->boundary.outputs);
    if (st == CAT89_OK)
    {
        st = copy(&d->allocator, outputs, d->boundary.outputs, &d->outputs);
    }
    if (st == CAT89_OK)
    {
        st = cat89_extension_size_mul(d->boxes.len, sizeof(void *), &bytes);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    if (bytes != 0)
    {
        d->colors = cat89_extension_alloc(&d->allocator, bytes);
        if (d->colors == NULL)
        {
            return CAT89_NOMEM;
        }
    }
    for (i = 0; i < d->boxes.len; ++i)
    {
        d->colors[i] = &box_at(d, i)->interface;
    }
    return CAT89_OK;
}

cat89_status cat89_wiring_new(const cat89_wiring_interface *boundary,
                              const cat89_wiring_box *boxes, size_t count,
                              const size_t *outputs,
                              const cat89_allocator *allocator,
                              cat89_wiring **out)
{
    cat89_wiring *d = NULL;
    size_t i;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (count != 0 && boxes == NULL)
    {
        return CAT89_INVALID;
    }
    st = start(boundary, allocator, &d);
    for (i = 0; i < count && st == CAT89_OK; ++i)
    {
        st = append(d, &boxes[i].interface, boxes[i].sources);
    }
    if (st == CAT89_OK)
    {
        st = finish(d, outputs);
    }
    if (st != CAT89_OK)
    {
        cat89_wiring_release(d);
        return st;
    }
    *out = d;
    return CAT89_OK;
}

const cat89_wiring_interface *cat89_wiring_boundary(const cat89_wiring *d)
{
    return d == NULL ? NULL : &d->boundary;
}

size_t cat89_wiring_box_count(const cat89_wiring *d)
{
    return d == NULL ? 0 : d->boxes.len;
}

cat89_status cat89_wiring_box_at(const cat89_wiring *d, size_t index,
                                 cat89_wiring_box *out)
{
    static const cat89_wiring_box empty = {0};

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = empty;
    if (d == NULL || index >= d->boxes.len)
    {
        return CAT89_INVALID;
    }
    *out = *box_at(d, index);
    return CAT89_OK;
}

const size_t *cat89_wiring_outputs(const cat89_wiring *d)
{
    return d == NULL ? NULL : d->outputs;
}

static cat89_status array(const cat89_allocator *a, size_t n, size_t **out)
{
    size_t bytes;
    cat89_status st;

    *out = NULL;
    if (n == 0)
    {
        return CAT89_OK;
    }
    st = cat89_extension_size_mul(n, sizeof(size_t), &bytes);
    if (st != CAT89_OK)
    {
        return st;
    }
    *out = cat89_extension_alloc(a, bytes);
    return *out == NULL ? CAT89_NOMEM : CAT89_OK;
}

cat89_status cat89_wiring_identity(const cat89_wiring_interface *interface,
                                   const cat89_allocator *allocator,
                                   cat89_wiring **out)
{
    cat89_wiring *d = NULL;
    size_t *inputs = NULL;
    size_t *outputs = NULL;
    size_t i;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    st = start(interface, allocator, &d);
    if (st == CAT89_OK)
    {
        st = array(&d->allocator, interface->inputs, &inputs);
    }
    if (st == CAT89_OK)
    {
        st = array(&d->allocator, interface->outputs, &outputs);
    }
    if (st == CAT89_OK)
    {
        for (i = 0; i < interface->inputs; ++i)
        {
            inputs[i] = i;
        }
        st = append(d, interface, inputs);
    }
    if (st == CAT89_OK)
    {
        for (i = 0; i < interface->outputs; ++i)
        {
            outputs[i] = interface->inputs + i;
        }
        st = finish(d, outputs);
    }
    drop(allocator, inputs);
    drop(allocator, outputs);
    if (st != CAT89_OK)
    {
        cat89_wiring_release(d);
        return st;
    }
    *out = d;
    return CAT89_OK;
}

static cat89_status mapped_box(cat89_wiring *d, const cat89_wiring_box *b,
                               size_t *map, size_t offset)
{
    size_t i;
    size_t *sources = NULL;
    size_t first = d->types.len;
    cat89_status st;

    st = array(&d->allocator, b->interface.inputs, &sources);
    if (st == CAT89_OK)
    {
        for (i = 0; i < b->interface.inputs; ++i)
        {
            sources[i] = map[b->sources[i]];
        }
        st = append(d, &b->interface, sources);
    }
    if (st == CAT89_OK)
    {
        for (i = 0; i < b->interface.outputs; ++i)
        {
            map[offset + i] = first + i;
        }
    }
    drop(&d->allocator, sources);
    return st;
}

static cat89_status insert_boxes(cat89_wiring *d, const cat89_wiring_box *slot,
                                 const cat89_wiring *inner, size_t *outer_map,
                                 size_t outer_offset)
{
    size_t *map = NULL;
    size_t i;
    size_t offset = inner->boundary.inputs;
    const cat89_wiring_box *b;
    cat89_status st;

    st = array(&d->allocator, inner->types.len, &map);
    if (st == CAT89_OK)
    {
        for (i = 0; i < inner->boundary.inputs; ++i)
        {
            map[i] = outer_map[slot->sources[i]];
        }
    }
    for (i = 0; i < inner->boxes.len && st == CAT89_OK; ++i)
    {
        b = box_at(inner, i);
        st = mapped_box(d, b, map, offset);
        offset += b->interface.outputs;
    }
    if (st == CAT89_OK)
    {
        for (i = 0; i < inner->boundary.outputs; ++i)
        {
            outer_map[outer_offset + i] = map[inner->outputs[i]];
        }
    }
    drop(&d->allocator, map);
    return st;
}

static cat89_status substitute(cat89_wiring *d, const cat89_wiring *outer,
                               size_t slot, const cat89_wiring *inner)
{
    size_t *map = NULL;
    size_t *outputs = NULL;
    size_t i;
    size_t offset = outer->boundary.inputs;
    const cat89_wiring_box *b;
    cat89_status st;

    st = array(&d->allocator, outer->types.len, &map);
    if (st == CAT89_OK)
    {
        for (i = 0; i < outer->boundary.inputs; ++i)
        {
            map[i] = i;
        }
    }
    for (i = 0; i < outer->boxes.len && st == CAT89_OK; ++i)
    {
        b = box_at(outer, i);
        st = i == slot ? insert_boxes(d, b, inner, map, offset)
                       : mapped_box(d, b, map, offset);
        offset += b->interface.outputs;
    }
    if (st == CAT89_OK)
    {
        st = array(&d->allocator, outer->boundary.outputs, &outputs);
    }
    if (st == CAT89_OK)
    {
        for (i = 0; i < outer->boundary.outputs; ++i)
        {
            outputs[i] = map[outer->outputs[i]];
        }
        st = finish(d, outputs);
    }
    drop(&d->allocator, map);
    drop(&d->allocator, outputs);
    return st;
}

cat89_status cat89_wiring_insert(const cat89_wiring *outer, size_t slot,
                                 const cat89_wiring *inner,
                                 const cat89_allocator *allocator,
                                 cat89_wiring **out)
{
    cat89_wiring *d = NULL;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (outer == NULL || inner == NULL || slot >= outer->boxes.len)
    {
        return CAT89_INVALID;
    }
    if (!same_interface(&box_at(outer, slot)->interface, &inner->boundary))
    {
        return CAT89_DOMAIN;
    }
    st = start(&outer->boundary, allocator, &d);
    if (st == CAT89_OK)
    {
        st = substitute(d, outer, slot, inner);
    }
    if (st != CAT89_OK)
    {
        cat89_wiring_release(d);
        return st;
    }
    *out = d;
    return CAT89_OK;
}

int cat89_wiring_equal(const cat89_wiring *a, const cat89_wiring *b)
{
    size_t i;
    const cat89_wiring_box *x;
    const cat89_wiring_box *y;

    if (a == NULL || b == NULL || a->boxes.len != b->boxes.len ||
        !same_interface(&a->boundary, &b->boundary) ||
        !same_array(a->outputs, b->outputs, a->boundary.outputs))
    {
        return 0;
    }
    for (i = 0; i < a->boxes.len; ++i)
    {
        x = box_at(a, i);
        y = box_at(b, i);
        if (!same_interface(&x->interface, &y->interface) ||
            !same_array(x->sources, y->sources, x->interface.inputs))
        {
            return 0;
        }
    }
    return 1;
}

static int color(void *ctx, const void *a, const void *b)
{
    (void)ctx;
    return same_interface(a, b);
}

static cat89_status profile(void *ctx, const cat89_operad_operation *op,
                            cat89_operad_profile *out)
{
    const cat89_wiring *d = (const cat89_wiring *)(const void *)op;

    (void)ctx;
    out->count = d->boxes.len;
    out->inputs = d->colors;
    out->output = &d->boundary;
    return CAT89_OK;
}

static cat89_status identity(void *ctx, const void *i,
                             cat89_operad_operation **out)
{
    cat89_wiring *d = NULL;
    cat89_status st;

    st = cat89_wiring_identity(i, ctx, &d);
    *out = (cat89_operad_operation *)(void *)d;
    return st;
}

static cat89_status insert(void *ctx, const cat89_operad_operation *outer,
                           size_t slot, const cat89_operad_operation *inner,
                           cat89_operad_operation **out)
{
    cat89_wiring *d = NULL;
    cat89_status st;

    st =
        cat89_wiring_insert((const cat89_wiring *)(const void *)outer, slot,
                            (const cat89_wiring *)(const void *)inner, ctx, &d);
    *out = (cat89_operad_operation *)(void *)d;
    return st;
}

static void release(void *ctx, cat89_operad_operation *op)
{
    (void)ctx;
    cat89_wiring_release((cat89_wiring *)(void *)op);
}

const cat89_operad_ops *cat89_wiring_operad_provider(void)
{
    static const cat89_operad_ops ops = {color, profile, identity, insert,
                                         release};

    return &ops;
}
