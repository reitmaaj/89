#include "workload.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

struct preset
{
    const char *name;
    size_t width;
    size_t agents;
    size_t destinations;
};

static const struct preset presets[] = {{"small", 8, 16, 4},
                                        {"medium", 16, 64, 8},
                                        {"large", 32, 256, 16},
                                        {"stress", 64, 1024, 32}};

static unsigned long number(const char *text, unsigned long maximum)
{
    char *end;
    unsigned long value;
    errno = 0;
    value = strtoul(text, &end, 10);
    transport_require(text[0] >= '0' && text[0] <= '9' && *end == '\0' &&
                          errno == 0 && value <= maximum,
                      "invalid number");
    return value;
}

static const struct preset *preset(const char *name)
{
    size_t i;
    for (i = 0; i < sizeof(presets) / sizeof(presets[0]); ++i)
    {
        if (strcmp(name, presets[i].name) == 0)
        {
            return &presets[i];
        }
    }
    fprintf(stderr, "transport: unknown preset\n");
    exit(EXIT_FAILURE);
}

static double elapsed(clock_t start, clock_t finish)
{
    transport_require(start != (clock_t)-1 && finish != (clock_t)-1 &&
                          finish >= start,
                      "CPU timer failed or wrapped");
    return ((double)finish - (double)start) / (double)CLOCKS_PER_SEC;
}

int main(int argc, char **argv)
{
    struct network n;
    struct world a, b;
    struct inference ia, ib;
    struct counters counts = {0, 0, 0};
    struct categorical *c = NULL;
    const struct preset *p;
    size_t epochs, i, iterations = 0;
    unsigned long seed, checksum = 2166136261UL;
    clock_t start, ready, end;
    int verify, native, indexed, family;
    transport_require(argc == 5,
                      "usage: transport "
                      "categorical|indexed|family|reference|verify|verify-"
                      "indexed|verify-family SIZE EPOCHS SEED");
    verify = strcmp(argv[1], "verify") == 0 ||
             strcmp(argv[1], "verify-indexed") == 0 ||
             strcmp(argv[1], "verify-family") == 0;
    indexed = strcmp(argv[1], "indexed") == 0 ||
              strcmp(argv[1], "verify-indexed") == 0;
    family =
        strcmp(argv[1], "family") == 0 || strcmp(argv[1], "verify-family") == 0;
    native = strcmp(argv[1], "categorical") == 0 || indexed || family;
    transport_require(verify || native || strcmp(argv[1], "reference") == 0,
                      "unknown mode");
    p = preset(argv[2]);
    epochs = (size_t)number(argv[3], 10000UL);
    transport_require(epochs != 0, "epochs must be positive");
    seed = number(argv[4], 0xffffffffUL);

    start = clock();
    network_init(&n, p->width, p->agents, p->destinations, seed);
    world_init(&n, &a);
    inference_init(&n, &ia);
    if (native || verify)
    {
        c = categorical_new(&n, indexed, family);
    }
    if (verify)
    {
        world_init(&n, &b);
        inference_init(&n, &ib);
    }
    ready = clock();
    for (i = 0; i < epochs; ++i)
    {
        world_prepare(&n, &a, i);
        if (native || verify)
        {
            categorical_infer(c, &a, &ia);
        }
        else
        {
            reference_infer(&n, &a, &ia);
        }
        iterations += ia.iterations;
        world_commit(&n, &a, &ia);
        if (verify)
        {
            world_prepare(&n, &b, i);
            reference_infer(&n, &b, &ib);
            world_commit(&n, &b, &ib);
            transport_compare(&n, &a, &b, &ia, &ib, i);
        }
        checksum = transport_checksum(&n, &a, &ia, checksum);
    }
    end = clock();
    if (c != NULL)
    {
        counts = categorical_free(c);
    }
    printf("%s,%s,%lu,%lu,%lu,%lu,%lu,%lu,%.6f,%.6f,%lu,%lu,%lu,%lu,%08lx\n",
           argv[1], p->name, seed, (unsigned long)epochs,
           (unsigned long)n.vertices, (unsigned long)n.edges,
           (unsigned long)n.agents, (unsigned long)n.destinations,
           elapsed(start, ready), elapsed(ready, end),
           (unsigned long)counts.peak, (unsigned long)counts.allocations,
           (unsigned long)iterations, (unsigned long)a.completed, checksum);
    if (verify)
    {
        inference_free(&ib);
        world_free(&b);
    }
    inference_free(&ia);
    world_free(&a);
    network_free(&n);
    return EXIT_SUCCESS;
}
