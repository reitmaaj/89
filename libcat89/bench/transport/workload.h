#ifndef TRANSPORT_WORKLOAD_H
#define TRANSPORT_WORKLOAD_H

#include <cat89.h>
#include <stddef.h>

#define UNREACHABLE ((size_t)-1)

struct network
{
    size_t width;
    size_t vertices;
    size_t edges;
    size_t agents;
    size_t destinations;
    size_t *source;
    size_t *target;
    size_t *goals;
    size_t *incoming;
    size_t *offset;
    unsigned long seed;
};

struct world
{
    size_t *position;
    size_t *assignment;
    size_t *open;
    size_t completed;
};

struct inference
{
    size_t *distance;
    size_t *move;
    size_t *visible;
    size_t iterations;
};

struct counters
{
    size_t live;
    size_t peak;
    size_t allocations;
};

struct categorical;

void *transport_alloc(size_t count, size_t width);
void transport_require(int condition, const char *message);
void transport_status(cat89_status status);
void network_init(struct network *n, size_t width, size_t agents,
                  size_t destinations, unsigned long seed);
void network_free(struct network *n);
void world_init(const struct network *n, struct world *w);
void world_free(struct world *w);
void world_prepare(const struct network *n, struct world *w, size_t epoch);
void world_commit(const struct network *n, struct world *w,
                  const struct inference *inference);
void inference_init(const struct network *n, struct inference *inference);
void inference_free(struct inference *inference);
unsigned long transport_checksum(const struct network *n, const struct world *w,
                                 const struct inference *inference,
                                 unsigned long previous);
void transport_compare(const struct network *n, const struct world *a,
                       const struct world *b, const struct inference *ia,
                       const struct inference *ib, size_t epoch);
void reference_infer(const struct network *n, const struct world *w,
                     struct inference *out);
struct categorical *categorical_new(const struct network *n, int indexed,
                                    int family);
void categorical_infer(struct categorical *c, const struct world *w,
                       struct inference *out);
struct counters categorical_free(struct categorical *c);

#endif
