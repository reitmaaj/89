#include "workload.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void transport_require(int condition, const char *message)
{
    if (!condition)
    {
        fprintf(stderr, "transport: %s\n", message);
        exit(EXIT_FAILURE);
    }
}

void transport_status(cat89_status status)
{
    transport_require(status == CAT89_OK, cat89_status_name(status));
}

void *transport_alloc(size_t count, size_t width)
{
    void *p;
    transport_require(width != 0 && count <= (size_t)-1 / width,
                      "allocation overflow");
    p = calloc(count == 0 ? 1 : count, width);
    transport_require(p != NULL, "allocation failed");
    return p;
}

static unsigned long mix(unsigned long x)
{
    x &= 0xffffffffUL;
    x = ((x ^ (x >> 16)) * 0x7feb352dUL) & 0xffffffffUL;
    x = ((x ^ (x >> 15)) * 0x846ca68bUL) & 0xffffffffUL;
    return (x ^ (x >> 16)) & 0xffffffffUL;
}

static void add_edges(struct network *n)
{
    static const int dq[] = {1, 0, -1, -1, 0, 1};
    static const int dr[] = {0, 1, 1, 0, -1, -1};
    int q, r, k, x, y, width = (int)n->width;
    size_t edge = 0;
    for (r = 0; r < width; ++r)
    {
        for (q = 0; q < width; ++q)
        {
            for (k = 0; k < 6; ++k)
            {
                x = q + dq[k];
                y = r + dr[k];
                if (x >= 0 && x < width && y >= 0 && y < width)
                {
                    n->source[edge] = (size_t)(r * width + q);
                    n->target[edge++] = (size_t)(y * width + x);
                }
            }
        }
    }
    n->edges = edge;
}

static void index_incoming(struct network *n)
{
    size_t e, v;
    size_t *cursor = transport_alloc(n->vertices, sizeof(*cursor));
    for (e = 0; e < n->edges; ++e)
    {
        ++n->offset[n->target[e] + 1];
    }
    for (v = 0; v < n->vertices; ++v)
    {
        n->offset[v + 1] += n->offset[v];
        cursor[v] = n->offset[v];
    }
    for (e = 0; e < n->edges; ++e)
    {
        n->incoming[cursor[n->target[e]]++] = e;
    }
    free(cursor);
}

void network_init(struct network *n, size_t width, size_t agents,
                  size_t destinations, unsigned long seed)
{
    size_t d;
    n->width = width;
    n->vertices = width * width;
    n->agents = agents;
    n->destinations = destinations;
    n->seed = seed;
    n->source = transport_alloc(n->vertices * 6, sizeof(size_t));
    n->target = transport_alloc(n->vertices * 6, sizeof(size_t));
    n->goals = transport_alloc(destinations, sizeof(size_t));
    n->offset = transport_alloc(n->vertices + 1, sizeof(size_t));
    add_edges(n);
    n->incoming = transport_alloc(n->edges, sizeof(size_t));
    index_incoming(n);
    for (d = 0; d < destinations; ++d)
    {
        n->goals[d] = (d * n->vertices / destinations +
                       (d % 2 == 0 ? width / 4 : width * 3 / 4)) %
                      n->vertices;
    }
}

void network_free(struct network *n)
{
    free(n->source);
    free(n->target);
    free(n->goals);
    free(n->offset);
    free(n->incoming);
}

void world_init(const struct network *n, struct world *w)
{
    size_t a;
    w->position = transport_alloc(n->agents, sizeof(size_t));
    w->assignment = transport_alloc(n->agents, sizeof(size_t));
    w->open = transport_alloc(n->edges, sizeof(size_t));
    w->completed = 0;
    for (a = 0; a < n->agents; ++a)
    {
        w->position[a] =
            (a * 5 + (size_t)(n->seed % (unsigned long)n->vertices)) %
            n->vertices;
        w->assignment[a] = (size_t)(mix(n->seed + (unsigned long)a) %
                                    (unsigned long)n->destinations);
    }
}

void world_free(struct world *w)
{
    free(w->position);
    free(w->assignment);
    free(w->open);
}

static size_t connection_open(const struct network *n, size_t e, size_t epoch)
{
    size_t x = n->source[e], y = n->target[e];
    size_t a = x < y ? x : y, b = x < y ? y : x;
    size_t phase = epoch % 12;
    int left = x % n->width < n->width / 2;
    int right = y % n->width < n->width / 2;
    if (phase >= 4 && phase <= 6 && left != right)
    {
        return 0;
    }
    if (epoch < 3)
    {
        return 1;
    }
    return mix(n->seed + (unsigned long)(a * n->vertices + b) +
               0x9e3779b9UL * (unsigned long)(epoch / 3)) %
                       32UL !=
                   0
               ? 1U
               : 0U;
}

void world_prepare(const struct network *n, struct world *w, size_t epoch)
{
    size_t a, e;
    for (e = 0; e < n->edges; ++e)
    {
        w->open[e] = connection_open(n, e, epoch);
    }
    for (a = 0; a < n->agents; ++a)
    {
        if (w->position[a] == n->goals[w->assignment[a]])
        {
            w->assignment[a] = (w->assignment[a] + 1) % n->destinations;
        }
    }
}

void inference_init(const struct network *n, struct inference *inference)
{
    inference->distance =
        transport_alloc(n->destinations * n->vertices, sizeof(size_t));
    inference->move = transport_alloc(n->edges, sizeof(size_t));
    inference->visible = transport_alloc(n->edges, sizeof(size_t));
    inference->iterations = 0;
}

void inference_free(struct inference *inference)
{
    free(inference->distance);
    free(inference->move);
    free(inference->visible);
}

/* Both engines supply complete edge-indexed proposals. The common
 * resolver chooses the first edge per agent, then lowest agent per
 * destination. Initially occupied cells cannot be entered. */
void world_commit(const struct network *n, struct world *w,
                  const struct inference *inference)
{
    size_t a, e, v;
    size_t *choice = transport_alloc(n->agents, sizeof(size_t));
    size_t *winner = transport_alloc(n->vertices, sizeof(size_t));
    for (a = 0; a < n->agents; ++a)
    {
        choice[a] = UNREACHABLE;
    }
    for (v = 0; v < n->vertices; ++v)
    {
        winner[v] = UNREACHABLE;
    }
    for (e = 0; e < n->edges; ++e)
    {
        if (inference->move[e] != 0)
        {
            a = inference->move[e] - 1;
            if (choice[a] == UNREACHABLE)
            {
                choice[a] = e;
                v = n->target[e];
                if (a < winner[v])
                {
                    winner[v] = a;
                }
            }
        }
    }
    for (a = 0; a < n->agents; ++a)
    {
        e = choice[a];
        if (e != UNREACHABLE && winner[n->target[e]] == a)
        {
            w->position[a] = n->target[e];
            if (w->position[a] == n->goals[w->assignment[a]])
            {
                ++w->completed;
            }
        }
    }
    free(choice);
    free(winner);
}

static unsigned long hash_values(unsigned long hash, const size_t *data,
                                 size_t count)
{
    size_t i;
    for (i = 0; i < count; ++i)
    {
        unsigned long value =
            data[i] == UNREACHABLE ? 0xffffffffUL : (unsigned long)data[i];
        hash = ((hash ^ value) * 16777619UL) & 0xffffffffUL;
    }
    return hash;
}

unsigned long transport_checksum(const struct network *n, const struct world *w,
                                 const struct inference *inference,
                                 unsigned long previous)
{
    unsigned long h = hash_values(previous, inference->distance,
                                  n->destinations * n->vertices);
    h = hash_values(h, inference->move, n->edges);
    h = hash_values(h, inference->visible, n->edges);
    h = hash_values(h, w->position, n->agents);
    h = hash_values(h, w->assignment, n->agents);
    return hash_values(h, &w->completed, 1);
}

static void compare(const size_t *a, const size_t *b, size_t n,
                    const char *label, size_t epoch)
{
    size_t i;
    for (i = 0; i < n; ++i)
    {
        if (a[i] != b[i])
        {
            fprintf(stderr, "epoch %lu: %s[%lu] differs (%lu vs %lu)\n",
                    (unsigned long)epoch, label, (unsigned long)i,
                    (unsigned long)a[i], (unsigned long)b[i]);
            exit(EXIT_FAILURE);
        }
    }
}

void transport_compare(const struct network *n, const struct world *a,
                       const struct world *b, const struct inference *ia,
                       const struct inference *ib, size_t epoch)
{
    compare(ia->distance, ib->distance, n->destinations * n->vertices,
            "distance", epoch);
    compare(ia->move, ib->move, n->edges, "moves", epoch);
    compare(ia->visible, ib->visible, n->edges, "observations", epoch);
    compare(a->position, b->position, n->agents, "positions", epoch);
    compare(a->assignment, b->assignment, n->agents, "assignments", epoch);
    compare(&a->completed, &b->completed, 1, "completed", epoch);
}
