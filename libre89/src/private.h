#ifndef RE89_PRIVATE_H
#define RE89_PRIVATE_H
#include "re89.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#define NONE ((size_t)-1)
#define EPS 256
struct node { size_t head, id; int productive; };
struct edge { size_t dst, next; unsigned int lo, hi; };
struct re89_program {
    struct node *nodes;
    struct edge *edges;
    size_t n, nc, e, ec, start, count, limit, dlimit, depth;
    unsigned int cls[256], rep[256], classes;
};
struct re89_context {
    const re89_program *p;
    unsigned char *sets, *scratch, *temp, *labels, *live;
    size_t *trans, *queue, *index;
    size_t cap, used, current, slots, rebuilds;
    int fallback;
    re89_strategy strategy;
};

void *re89_private_array(size_t n, size_t width);
int re89_private_state_accepts(const re89_context *, size_t);
#endif
