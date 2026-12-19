#ifndef MCMC89_STDLIB_STATE_H
#define MCMC89_STDLIB_STATE_H
#include <mcmc89.h>

typedef struct mcmc89_buffer mcmc89_buffer;

/* The buffer owns two suitably aligned, disjoint object representations. */
mcmc89_status mcmc89_buffer_new(size_t size, const void *initial,
    mcmc89_buffer **out);
void mcmc89_buffer_free(mcmc89_buffer *buffer);
mcmc89_status mcmc89_buffer_bind(mcmc89_buffer *buffer,
    mcmc89_state *state);
#endif
