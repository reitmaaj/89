#include <mcmc89/stdlib.h>
#include <stdlib.h>
#include "mcmc89.h"
#include "mcmc89/stdlib/adapt.h"
#include "mcmc89/stdlib/compose.h"
#include "mcmc89/stdlib/gibbs.h"
#include "mcmc89/stdlib/hmc.h"
#include "mcmc89/stdlib/metropolis.h"
#include "mcmc89/stdlib/rng.h"
#include "mcmc89/stdlib/slice.h"
#include "mcmc89/stdlib/state.h"
#include "mcmc89/stdlib/statistics.h"
#include "mcmc89/stdlib/transform.h"
#include "mcmc89/stdlib/vector.h"
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>

#define CHECK(e) do { if (!(e)) { fprintf(stderr, "%s:%d: %s\n", \
    __FILE__, __LINE__, #e); exit(1); } } while (0)
#define OK(e) CHECK((e) == MCMC89_OK)
#define NEAR(a,b,t) CHECK(fabs((a)-(b)) < (t))

static const unsigned long seed[4] = {1, 2, 3, 4};

static void seed_rng(mcmc89_xoshiro128 *s, mcmc89_rng *r)
{
    OK(mcmc89_xoshiro_seed(s, seed));
    OK(mcmc89_xoshiro_bind(s, r));
}

static mcmc89_status constant_bits(void *ctx, unsigned long *out)
{
    *out = *(const unsigned long *)ctx;
    return MCMC89_OK;
}

static void test_rng(void)
{
    static const unsigned long expected[] =
    {
        11520UL, 0UL, 5927040UL, 70819200UL, 2031721883UL,
        1637235492UL, 1287239034UL, 3734860849UL, 3729100597UL,
        4258142804UL
    };
    static const unsigned long jumped[] =
    {
        2843103750UL, 2038079848UL, 1533207345UL, 44816753UL
    };
    static const unsigned long zero[4] = {0, 0, 0, 0};
    mcmc89_xoshiro128 state;
    mcmc89_rng rng;
    unsigned long word, fixed, counts[7];
    size_t i;
    double u, z, v;
    mcmc89_moments moments;
    CHECK(mcmc89_xoshiro_seed(&state, zero) == MCMC89_INVALID);
    seed_rng(&state, &rng);
    for (i = 0; i < sizeof(expected)/sizeof(*expected); ++i)
    {
        OK(mcmc89_bits(&rng, &word));
        CHECK(word == expected[i]);
    }
    seed_rng(&state, &rng);
    OK(mcmc89_xoshiro_jump(&state));
    for (i = 0; i < 4; ++i)
        CHECK(state.word[i] == jumped[i]);
    rng.bits = constant_bits; rng.context = &fixed;
    fixed = 0;
    OK(mcmc89_uniform(&rng, &u)); CHECK(u > 0.0 && u < 1e-14);
    fixed = 0xffffffffUL;
    OK(mcmc89_uniform(&rng, &u)); CHECK(u < 1.0 && u > 1.0-1e-14);
    CHECK(mcmc89_bounded(&rng, 0, &word) == MCMC89_INVALID);
    OK(mcmc89_bounded(&rng, 1, &word)); CHECK(word == 0);
    fixed = 0;
    CHECK(mcmc89_bounded(&rng, 3, &word) == MCMC89_LIMIT);
    seed_rng(&state, &rng);
    for (i = 0; i < 7; ++i)
        counts[i] = 0;
    mcmc89_moments_init(&moments);
    for (i = 0; i < 21000; ++i)
    {
        OK(mcmc89_bounded(&rng, 7, &word));
        CHECK(word < 7);
        ++counts[word];
        OK(mcmc89_normal(&rng, &z));
        OK(mcmc89_moments_push(&moments, z));
    }
    for (i = 0; i < 7; ++i)
        CHECK(counts[i] > 2750 && counts[i] < 3250);
    OK(mcmc89_moments_variance(&moments, &v));
    NEAR(moments.mean, 0.0, 0.04);
    NEAR(v, 1.0, 0.05);
}

static mcmc89_status discrete(const void *x, const void *ctx, double *lp)
{
    int k = *(const int *)x;
    (void)ctx;
    if (k == 0) *lp = 0.0;
    else if (k == 1) *lp = log(3.0);
    else if (k == 2) *lp = log(6.0);
    else return MCMC89_ZERO;
    return MCMC89_OK;
}

static mcmc89_status asymmetric(const void *config, void *instance,
    const void *current, void *candidate, mcmc89_rng *rng, double *ratio)
{
    int x = *(const int *)current;
    unsigned long u;
    mcmc89_status s;
    (void)config; (void)instance;
    if (x == 0)
    {
        *(int *)candidate = 1;
        *ratio = -log(2.0);
    }
    else
    {
        s = mcmc89_bounded(rng, 2, &u);
        if (s != MCMC89_OK)
            return s;
        *(int *)candidate = u == 0 ? 0 : 1;
        *ratio = u == 0 ? log(2.0) : 0.0;
    }
    return MCMC89_OK;
}

static mcmc89_status forced(const void *config, void *instance,
    const void *current, void *candidate, mcmc89_rng *rng, double *ratio)
{
    const int *mode = config;
    (void)instance; (void)current; (void)rng;
    *(int *)candidate = 2;
    *ratio = 0.0;
    if (*mode == 1)
        return MCMC89_ZERO;
    if (*mode == 2)
        return MCMC89_NOMEM;
    if (*mode == 3)
        *(int *)candidate = 99;
    return MCMC89_OK;
}

static mcmc89_status choice(const void *cfg, const void *current,
    void *candidate, size_t index)
{
    (void)cfg; (void)current;
    *(int *)candidate = (int)index;
    return MCMC89_OK;
}

static mcmc89_status exact(const void *cfg, void *instance,
    const void *current, void *candidate, mcmc89_rng *rng)
{
    (void)instance; (void)current; (void)rng;
    *(int *)candidate = *(const int *)cfg;
    return MCMC89_OK;
}

static void test_discrete(void)
{
    mcmc89_buffer *b;
    mcmc89_state state;
    mcmc89_xoshiro128 prng;
    mcmc89_rng rng;
    mcmc89_mh_config c;
    mcmc89_categorical_config cat;
    mcmc89_binding binding;
    mcmc89_report report;
    unsigned long i, count, hist[3];
    int initial = 0, mode, accepted;
    double p;
    seed_rng(&prng, &rng);
    OK(mcmc89_buffer_new(sizeof(initial), &initial, &b));
    OK(mcmc89_buffer_bind(b, &state));
    CHECK(mcmc89_buffer_bind(b, &state) == MCMC89_INVALID);
    c.target.logp = discrete; c.target.delta = NULL; c.target.context = NULL;
    c.proposal.propose = forced; c.proposal.config = &mode;
    binding.kernel.step = mcmc89_mh_step; binding.kernel.config = &c;
    binding.instance = NULL;
    for (mode = 1; mode <= 3; ++mode)
    {
        if (mode == 2)
            CHECK(mcmc89_step(&binding, &state, &rng, &report) == MCMC89_NOMEM);
        else
        {
            OK(mcmc89_step(&binding, &state, &rng, &report));
            CHECK(report.completed == 1 && report.accepted == 0);
            CHECK(report.acceptance == 0.0);
        }
        CHECK(*(const int *)mcmc89_state_view(&state) == 0);
        CHECK(!state.active);
    }
    OK(mcmc89_accept(DBL_MAX, DBL_MAX, &rng, &accepted, &p));
    CHECK(accepted && p == 1.0);
    OK(mcmc89_accept(-DBL_MAX, -DBL_MAX, &rng, &accepted, &p));
    CHECK(!accepted && p == 0.0);
    c.proposal.propose = asymmetric; c.proposal.config = NULL;
    count = 0;
    for (i = 0; i < 40000; ++i)
    {
        OK(mcmc89_step(&binding, &state, &rng, &report));
        CHECK(report.completed == 1 && report.attempted == 1);
        count += *(const int *)mcmc89_state_view(&state) == 1;
    }
    NEAR((double)count/40000.0, 0.75, 0.015);
    cat.target = c.target; cat.choice = choice; cat.config = NULL; cat.count = 3;
    binding.kernel.step = mcmc89_categorical_step;
    binding.kernel.config = &cat;
    hist[0] = hist[1] = hist[2] = 0;
    for (i = 0; i < 20000; ++i)
    {
        OK(mcmc89_step(&binding, &state, &rng, &report));
        ++hist[*(const int *)mcmc89_state_view(&state)];
    }
    NEAR((double)hist[0]/20000.0, 0.1, 0.015);
    NEAR((double)hist[1]/20000.0, 0.3, 0.015);
    NEAR((double)hist[2]/20000.0, 0.6, 0.015);
    mcmc89_buffer_free(b);
}

struct pair { int a, b; };

static mcmc89_status fail_step(const void *config, void *instance,
    mcmc89_state *state, mcmc89_rng *rng, mcmc89_report *report)
{
    (void)config; (void)instance; (void)state; (void)rng; (void)report;
    return MCMC89_LIMIT;
}

static void test_compose(void)
{
    struct pair initial = {1, 2};
    const struct pair *x;
    mcmc89_buffer *b;
    mcmc89_state state;
    mcmc89_xoshiro128 prng;
    mcmc89_rng rng;
    mcmc89_gibbs_config g;
    mcmc89_block_config block;
    mcmc89_kernel children[2];
    mcmc89_sequence_config seq;
    mcmc89_mixture_config mix;
    mcmc89_repeat_config repeat;
    mcmc89_binding binding;
    mcmc89_report report;
    double weights[2] = {1.0, 0.0};
    int replacement = 9;
    seed_rng(&prng, &rng);
    OK(mcmc89_buffer_new(sizeof(initial), &initial, &b));
    OK(mcmc89_buffer_bind(b, &state));
    g.draw = exact; g.config = &replacement;
    block.child.step = mcmc89_gibbs_step; block.child.config = &g;
    block.offset = offsetof(struct pair, b); block.block_size = sizeof(int);
    block.object_size = sizeof(initial);
    children[0].step = mcmc89_block_step; children[0].config = &block;
    children[1].step = fail_step; children[1].config = NULL;
    seq.children = children; seq.count = 2;
    binding.kernel.step = mcmc89_sequence_step; binding.kernel.config = &seq;
    binding.instance = NULL;
    CHECK(mcmc89_step(&binding, &state, &rng, &report) == MCMC89_LIMIT);
    CHECK(report.completed == 1 && report.accepted == 1);
    x = mcmc89_state_view(&state);
    CHECK(x->a == 1 && x->b == 9);
    replacement = 10;
    mix.children = children; mix.weights = weights; mix.count = 2;
    binding.kernel.step = mcmc89_mixture_step; binding.kernel.config = &mix;
    OK(mcmc89_step(&binding, &state, &rng, &report));
    x = mcmc89_state_view(&state); CHECK(x->b == 10);
    weights[0] = 0.0;
    CHECK(mcmc89_step(&binding, &state, &rng, &report) == MCMC89_INVALID);
    repeat.child = children[0]; repeat.count = 4;
    binding.kernel.step = mcmc89_repeat_step; binding.kernel.config = &repeat;
    OK(mcmc89_step(&binding, &state, &rng, &report));
    CHECK(report.completed == 4 && report.accepted == 4);
    mcmc89_buffer_free(b);
}

static mcmc89_status gaussian(const double *x, size_t n,
    const void *cfg, double *lp, double *g)
{
    const double r = 0.65;
    (void)cfg;
    if (n != 2)
        return MCMC89_INVALID;
    *lp = -0.5*(x[0]*x[0] - 2.0*r*x[0]*x[1] + x[1]*x[1])/(1.0-r*r);
    g[0] = -(x[0]-r*x[1])/(1.0-r*r);
    g[1] = -(x[1]-r*x[0])/(1.0-r*r);
    return MCMC89_OK;
}

static mcmc89_status gaussian_logp(const void *x, const void *cfg, double *lp)
{
    double g[2];
    return gaussian(x, 2, cfg, lp, g);
}

static void gaussian_run(const mcmc89_binding *binding, double tolerance)
{
    double initial[2] = {0.0, 0.0}, v0, v1, cv;
    double sum = 0.0;
    const double *x;
    mcmc89_buffer *b;
    mcmc89_state state;
    mcmc89_xoshiro128 prng;
    mcmc89_rng rng;
    mcmc89_report report;
    mcmc89_moments m0, m1;
    unsigned long i;
    seed_rng(&prng, &rng);
    OK(mcmc89_buffer_new(sizeof(initial), initial, &b));
    OK(mcmc89_buffer_bind(b, &state));
    mcmc89_moments_init(&m0); mcmc89_moments_init(&m1);
    for (i = 0; i < 22000; ++i)
    {
        OK(mcmc89_step(binding, &state, &rng, &report));
        CHECK(report.completed == 1);
        if (i < 2000)
            continue;
        x = mcmc89_state_view(&state);
        OK(mcmc89_moments_push(&m0, x[0]));
        OK(mcmc89_moments_push(&m1, x[1]));
        sum += x[0]*x[1];
    }
    OK(mcmc89_moments_variance(&m0, &v0));
    OK(mcmc89_moments_variance(&m1, &v1));
    cv = sum/20000.0 - m0.mean*m1.mean;
    NEAR(m0.mean, 0.0, tolerance);
    NEAR(m1.mean, 0.0, tolerance);
    NEAR(v0, 1.0, tolerance);
    NEAR(v1, 1.0, tolerance);
    NEAR(cv, 0.65, tolerance);
    mcmc89_buffer_free(b);
}

static void test_continuous(void)
{
    mcmc89_mh_config mh;
    mcmc89_gaussian_config rw;
    mcmc89_mala_config mala;
    mcmc89_mala_workspace mw;
    mcmc89_slice_config slice;
    mcmc89_slice_workspace sw;
    mcmc89_hmc_config hmc;
    mcmc89_hmc_workspace hw;
    mcmc89_random_length length;
    mcmc89_binding binding;
    mcmc89_diagonal_metric diag;
    mcmc89_dense_metric dense;
    double direction[2], p[2], g[2], scratch[2], g2[2];
    double mass[2] = {1.0, 2.0};
    double lower[4] = {1.2, 0.0, 0.3, 0.9};
    mh.target.logp = gaussian_logp; mh.target.delta = NULL;
    mh.target.context = NULL;
    rw.dimension = 2; rw.scale = 1.0; rw.coordinate_scale = NULL;
    mh.proposal.propose = mcmc89_gaussian_propose; mh.proposal.config = &rw;
    binding.kernel.step = mcmc89_mh_step; binding.kernel.config = &mh;
    binding.instance = NULL;
    gaussian_run(&binding, 0.13);
    mala.target.dimension = 2; mala.target.evaluate = gaussian;
    mala.target.context = NULL; mala.step_size = 0.65;
    mw.current_gradient = g; mw.candidate_gradient = g2; mw.dimension = 2;
    mh.proposal.propose = mcmc89_mala_propose; mh.proposal.config = &mala;
    binding.instance = &mw;
    gaussian_run(&binding, 0.12);
    slice.target = mh.target; slice.dimension = 2; slice.width = 1.0;
    slice.direction.draw = mcmc89_coordinate_direction;
    slice.direction.config = NULL; slice.stepping_out = 16;
    slice.shrink_limit = 100;
    sw.direction = direction; sw.dimension = 2;
    binding.kernel.step = mcmc89_slice_step; binding.kernel.config = &slice;
    binding.instance = &sw;
    gaussian_run(&binding, 0.13);
    slice.direction.draw = mcmc89_random_direction;
    gaussian_run(&binding, 0.13);
    hmc.target = mala.target; hmc.metric.momentum = mcmc89_unit_momentum;
    hmc.metric.velocity = mcmc89_unit_velocity; hmc.metric.config = NULL;
    hmc.integrator.step = mcmc89_leapfrog; hmc.integrator.config = NULL;
    length.minimum = 3; length.maximum = 12;
    hmc.trajectory.draw = mcmc89_random_trajectory;
    hmc.trajectory.config = &length; hmc.step_size = 0.2;
    hmc.divergence_threshold = 1000.0; hmc.max_steps = 12;
    hw.momentum = p; hw.gradient = g; hw.scratch = scratch; hw.dimension = 2;
    binding.kernel.step = mcmc89_hmc_step; binding.kernel.config = &hmc;
    binding.instance = &hw;
    gaussian_run(&binding, 0.10);
    diag.mass = mass; diag.dimension = 2;
    hmc.metric.momentum = mcmc89_diagonal_momentum;
    hmc.metric.velocity = mcmc89_diagonal_velocity; hmc.metric.config = &diag;
    gaussian_run(&binding, 0.13);
    dense.lower = lower; dense.dimension = 2;
    hmc.metric.momentum = mcmc89_dense_momentum;
    hmc.metric.velocity = mcmc89_dense_velocity; hmc.metric.config = &dense;
    gaussian_run(&binding, 0.13);
}

static void test_math(void)
{
    mcmc89_moments m;
    mcmc89_dual a;
    mcmc89_dual_config cfg = {0.8, 0.05, 10.0, 0.75};
    mcmc89_interval interval = {-2.0, 3.0};
    mcmc89_affine affine = {1.0, -2.0};
    mcmc89_transform t;
    mcmc89_transform_result r, plus, minus;
    mcmc89_dense_metric dense;
    mcmc89_metric metric;
    mcmc89_gradient_target target;
    double x, z, v, step, p[2] = {2.0, 3.0}, scratch[2];
    double matrix[4] = {4.0, 2.0, 2.0, 5.0}, lower[4], energy;
    double q[2] = {0.4, -0.7}, momentum[2] = {0.2, 0.3}, g[2], lp;
    size_t i;
    mcmc89_moments_init(&m);
    CHECK(mcmc89_moments_variance(&m, &v) == MCMC89_INVALID);
    for (i = 1; i <= 4; ++i)
        OK(mcmc89_moments_push(&m, (double)i));
    NEAR(m.mean, 2.5, 1e-14);
    OK(mcmc89_moments_variance(&m, &v));
    NEAR(v, 5.0/3.0, 1e-14);
    OK(mcmc89_cholesky(2, matrix, lower));
    NEAR(lower[0], 2.0, 1e-14); NEAR(lower[2], 1.0, 1e-14);
    NEAR(lower[3], 2.0, 1e-14);
    dense.lower = lower; dense.dimension = 2;
    metric.momentum = mcmc89_dense_momentum;
    metric.velocity = mcmc89_dense_velocity; metric.config = &dense;
    OK(mcmc89_kinetic(&metric, 2, p, scratch, &energy));
    NEAR(scratch[0], 0.25, 1e-14); NEAR(scratch[1], 0.5, 1e-14);
    NEAR(energy, 1.0, 1e-14);

    target.dimension = 2; target.evaluate = gaussian; target.context = NULL;
    OK(mcmc89_gradient(&target, q, &lp, g));
    for (i = 0; i < 10; ++i)
        OK(mcmc89_leapfrog(NULL, &target, &metric, 0.12, q, momentum, g, scratch, &lp));
    for (i = 0; i < 10; ++i)
        OK(mcmc89_leapfrog(NULL, &target, &metric, -0.12, q, momentum, g, scratch, &lp));
    NEAR(q[0], 0.4, 1e-12); NEAR(q[1], -0.7, 1e-12);
    NEAR(momentum[0], 0.2, 1e-12); NEAR(momentum[1], 0.3, 1e-12);

    t.forward = mcmc89_interval_forward; t.inverse = mcmc89_interval_inverse;
    t.config = &interval;
    for (i = 0; i <= 30; ++i)
    {
        z = ((double)i-15.0)/3.0;
        OK(mcmc89_transform_forward(&t, z, &r));
        OK(mcmc89_transform_inverse(&t, r.value, &x));
        NEAR(x, z, 1e-12);
        OK(mcmc89_transform_forward(&t, z+1e-5, &plus));
        OK(mcmc89_transform_forward(&t, z-1e-5, &minus));
        NEAR(r.derivative, (plus.value-minus.value)/2e-5, 1e-9);
        NEAR(r.log_jacobian_derivative, (plus.log_jacobian-minus.log_jacobian)/2e-5, 1e-9);
        NEAR(log(fabs(r.derivative)), r.log_jacobian, 1e-12);
    }
    CHECK(mcmc89_transform_inverse(&t, interval.lower, &x) == MCMC89_INVALID);
    t.forward = mcmc89_affine_forward; t.inverse = mcmc89_affine_inverse;
    t.config = &affine;
    OK(mcmc89_transform_forward(&t, 3.0, &r)); NEAR(r.value, -5.0, 1e-14);
    OK(mcmc89_transform_inverse(&t, r.value, &x)); NEAR(x, 3.0, 1e-14);
    t.forward = mcmc89_positive_forward; t.inverse = mcmc89_positive_inverse;
    t.config = NULL;
    OK(mcmc89_transform_forward(&t, 2.0, &r));
    OK(mcmc89_transform_inverse(&t, r.value, &x)); NEAR(x, 2.0, 1e-14);
    OK(mcmc89_dual_init(&a, &cfg, 0.1));
    for (i = 0; i < 100; ++i)
        OK(mcmc89_dual_update(&a, 0.8, &step));
    OK(mcmc89_dual_finish(&a, &step)); NEAR(step, 1.0, 1e-12);
    CHECK(mcmc89_dual_update(&a, -1.0, &step) == MCMC89_INVALID);
}

int main(void)
{
    test_rng();
    test_discrete();
    test_compose();
    test_continuous();
    test_math();
    puts("stdlib: OK (RNG vectors, MH, Gibbs, composition, 7 Gaussian samplers, numerical primitives)");
    return 0;
}
