#include <mcmc89/stdlib/state.h>
#include "mcmc89.h"
#include <stdlib.h>
#include <string.h>

struct mcmc89_buffer
{
    size_t size;
    void *current;
    void *candidate;
    int bound;
};

static const void *buffer_view(const void *context)
{
    const mcmc89_buffer *b = context;
    return b ? b->current : NULL;
}

static mcmc89_status buffer_begin(void *context, void **candidate)
{
    mcmc89_buffer *b = context;
    memcpy(b->candidate, b->current, b->size);
    *candidate = b->candidate;
    return MCMC89_OK;
}

static void buffer_commit(void *context)
{
    mcmc89_buffer *b = context;
    void *p = b->current;
    b->current = b->candidate;
    b->candidate = p;
}

static void buffer_abort(void *context)
{
    (void)context;
}

static const mcmc89_state_ops ops =
{
    buffer_view, buffer_begin, buffer_commit, buffer_abort
};

mcmc89_status mcmc89_buffer_new(size_t size, const void *initial,
    mcmc89_buffer **out)
{
    mcmc89_buffer *b;
    if (!out)
        return MCMC89_INVALID;
    *out = NULL;
    if (!size || !initial)
        return MCMC89_INVALID;
    b = malloc(sizeof(*b));
    if (!b)
        return MCMC89_NOMEM;
    b->size = size;
    b->bound = 0;
    b->current = malloc(size);
    b->candidate = malloc(size);
    if (!b->current || !b->candidate)
    {
        mcmc89_buffer_free(b);
        return MCMC89_NOMEM;
    }
    memcpy(b->current, initial, size);
    *out = b;
    return MCMC89_OK;
}

void mcmc89_buffer_free(mcmc89_buffer *buffer)
{
    if (buffer)
    {
        free(buffer->current);
        free(buffer->candidate);
        free(buffer);
    }
}

mcmc89_status mcmc89_buffer_bind(mcmc89_buffer *buffer,
    mcmc89_state *state)
{
    mcmc89_status s;
    if (!buffer || buffer->bound)
        return MCMC89_INVALID;
    s = mcmc89_state_init(state, &ops, buffer);
    if (s == MCMC89_OK)
        buffer->bound = 1;
    return s;
}
