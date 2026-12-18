#include <mcmc89.h>
#include <stdio.h>
#include <stdlib.h>
#include <float.h>
#include <limits.h>

#define CHECK(e) do { if (!(e)) { fprintf(stderr, "%s:%d: %s\n", \
    __FILE__, __LINE__, #e); exit(1); } } while (0)

typedef struct
{
    int current, candidate, commits, aborts, fail_begin;
} storage;

static const void *view(const void *p)
{
    const storage *s = p;
    return &s->current;
}

static mcmc89_status begin(void *p, void **next)
{
    storage *s = p;
    if (s->fail_begin)
        return MCMC89_NOMEM;
    s->candidate = s->current;
    *next = &s->candidate;
    return MCMC89_OK;
}

static void commit(void *p)
{
    storage *s = p;
    s->current = s->candidate;
    ++s->commits;
}

static void abort_tx(void *p)
{
    storage *s = p;
    ++s->aborts;
}

static const mcmc89_state_ops ops = {view, begin, commit, abort_tx};

static mcmc89_status bits(void *p, unsigned long *word)
{
    const unsigned long *u = p;
    *word = *u;
    return MCMC89_OK;
}

static mcmc89_status logp(const void *p, const void *context, double *out)
{
    const int *x = p;
    (void)context;
    if (*x < 0)
        return MCMC89_ZERO;
    *out = (double)*x;
    return MCMC89_OK;
}

static mcmc89_status delta(const void *x, const void *y,
    const void *context, double *out)
{
    (void)context;
    *out = (double)*(const int *)y - (double)*(const int *)x;
    return MCMC89_OK;
}

static mcmc89_status transition(const void *config, void *instance,
    mcmc89_state *state, mcmc89_rng *rng, mcmc89_report *report)
{
    const int *mode = config;
    void *next;
    mcmc89_status s;
    (void)instance;
    (void)rng;
    s = mcmc89_state_begin(state, &next);
    if (s != MCMC89_OK)
        return s;
    ++*(int *)next;
    report->attempted = 1;
    if (*mode == 1)
        return MCMC89_NOMEM;
    if (*mode == 2)
        return MCMC89_OK;
    s = mcmc89_state_commit(state);
    report->accepted = report->completed = 1;
    return s;
}

int main(void)
{
    storage data = {7, 0, 0, 0, 0};
    mcmc89_state state;
    mcmc89_rng rng;
    mcmc89_target target;
    mcmc89_binding binding;
    mcmc89_report report, part;
    unsigned long word = 42, result;
    int mode = 0, a = 1, b = 4, impossible = -1;
    double d;
    void *next;

    CHECK(mcmc89_finite(DBL_MAX));
    CHECK(mcmc89_finite(-DBL_MAX));
    CHECK(mcmc89_state_init(NULL, &ops, &data) == MCMC89_INVALID);
    CHECK(mcmc89_state_init(&state, &ops, &data) == MCMC89_OK);
    CHECK(*(const int *)mcmc89_state_view(&state) == 7);
    CHECK(mcmc89_state_commit(&state) == MCMC89_INVALID);
    CHECK(mcmc89_state_begin(&state, &next) == MCMC89_OK);
    *(int *)next = 99;
    CHECK(*(const int *)mcmc89_state_view(&state) == 7);
    CHECK(mcmc89_state_begin(&state, &next) == MCMC89_INVALID);
    mcmc89_state_abort(&state);
    CHECK(data.current == 7 && data.aborts == 1 && !state.active);
    mcmc89_state_abort(&state);
    CHECK(data.aborts == 1);
    data.fail_begin = 1;
    CHECK(mcmc89_state_begin(&state, &next) == MCMC89_NOMEM);
    CHECK(!state.active);
    data.fail_begin = 0;

    rng.bits = bits; rng.context = &word;
    CHECK(mcmc89_bits(&rng, &result) == MCMC89_OK && result == 42);
    CHECK(mcmc89_bits(NULL, &result) == MCMC89_INVALID);
#if ULONG_MAX > 0xffffffffUL
    word = ULONG_MAX;
    CHECK(mcmc89_bits(&rng, &result) == MCMC89_NUMERIC);
    word = 42;
#endif

    target.logp = logp; target.delta = NULL; target.context = NULL;
    CHECK(mcmc89_logp(&target, &a, &d) == MCMC89_OK && d == 1.0);
    CHECK(mcmc89_delta(&target, &a, &b, &d) == MCMC89_OK && d == 3.0);
    CHECK(mcmc89_delta(&target, &a, &impossible, &d) == MCMC89_ZERO);
    CHECK(mcmc89_delta(&target, &impossible, &a, &d) == MCMC89_INVALID);
    target.logp = NULL; target.delta = delta;
    CHECK(mcmc89_delta(&target, &a, &b, &d) == MCMC89_OK && d == 3.0);

    binding.kernel.step = transition; binding.kernel.config = &mode;
    binding.instance = NULL;
    CHECK(mcmc89_step(&binding, &state, &rng, &report) == MCMC89_OK);
    CHECK(data.current == 8 && data.commits == 1 && report.completed == 1);
    mode = 1;
    CHECK(mcmc89_step(&binding, &state, &rng, &report) == MCMC89_NOMEM);
    CHECK(data.current == 8 && data.aborts == 2 && !state.active);
    mode = 2;
    CHECK(mcmc89_step(&binding, &state, &rng, &report) == MCMC89_ERROR);
    CHECK(data.current == 8 && data.aborts == 3 && !state.active);
    mcmc89_report_clear(&report);
    mcmc89_report_clear(&part);
    report.completed = ULONG_MAX;
    part.completed = 1;
    part.flags = MCMC89_REPORT_DIVERGENT | MCMC89_REPORT_ENERGY;
    mcmc89_report_add(&report, &part);
    CHECK(report.completed == ULONG_MAX);
    CHECK(report.flags == MCMC89_REPORT_DIVERGENT);
    puts("core: OK (custom backend, custom RNG, custom kernel; no stdlib)");
    return 0;
}
