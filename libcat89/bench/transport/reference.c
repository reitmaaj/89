#include "workload.h"

#include <stdlib.h>

static void bfs(const struct network *n, const struct world *w, size_t d,
                size_t *distance, size_t *queue)
{
    size_t head = 0, tail = 0, v, k, e, u;
    for (v = 0; v < n->vertices; ++v)
    {
        distance[v] = UNREACHABLE;
    }
    distance[n->goals[d]] = 0;
    queue[tail++] = n->goals[d];
    while (head < tail)
    {
        v = queue[head++];
        for (k = n->offset[v]; k < n->offset[v + 1]; ++k)
        {
            e = n->incoming[k];
            u = n->source[e];
            if (w->open[e] != 0 && distance[u] == UNREACHABLE)
            {
                distance[u] = distance[v] + 1;
                queue[tail++] = u;
            }
        }
    }
}

void reference_infer(const struct network *n, const struct world *w,
                     struct inference *out)
{
    size_t d, a, e, x, y;
    const size_t *distance;
    size_t *queue = transport_alloc(n->vertices, sizeof(size_t));
    size_t *occupant = transport_alloc(n->vertices, sizeof(size_t));
    for (d = 0; d < n->destinations; ++d)
    {
        bfs(n, w, d, out->distance + d * n->vertices, queue);
    }
    for (a = 0; a < n->agents; ++a)
    {
        occupant[w->position[a]] = a + 1;
    }
    for (e = 0; e < n->edges; ++e)
    {
        out->move[e] = 0;
        out->visible[e] = 0;
        x = n->source[e];
        y = n->target[e];
        if (w->open[e] != 0 && occupant[x] != 0)
        {
            a = occupant[x] - 1;
            distance = out->distance + w->assignment[a] * n->vertices;
            if (occupant[y] != 0)
            {
                out->visible[e] = occupant[y];
            }
            else if (distance[x] != UNREACHABLE && distance[y] < distance[x])
            {
                out->move[e] = a + 1;
            }
        }
    }
    out->iterations = 0;
    free(queue);
    free(occupant);
}
