#include <mcmc89/stdlib/rng.h>
#include "mcmc89.h"
#include <float.h>
#include <math.h>
#include <stddef.h>

#if FLT_RADIX != 2 || DBL_MANT_DIG < 53
#error libmcmc89 stdlib needs binary double with at least 53 significand bits
#endif

#define MASK 0xffffffffUL
#define RETRY_LIMIT 1048576UL

static unsigned long rotl(unsigned long x, unsigned int k)
{
    return ((x << k) | (x >> (32U - k))) & MASK;
}

static int valid(const mcmc89_xoshiro128 *s)
{
    return s && s->word[0] <= MASK && s->word[1] <= MASK &&
        s->word[2] <= MASK && s->word[3] <= MASK &&
        (s->word[0] | s->word[1] | s->word[2] | s->word[3]) != 0;
}

static mcmc89_status next(void *context, unsigned long *value)
{
    mcmc89_xoshiro128 *s = context;
    unsigned long t;
    if (!valid(s) || !value)
        return MCMC89_INVALID;
    *value = (rotl((s->word[1] * 5UL) & MASK, 7U) * 9UL) & MASK;
    t = (s->word[1] << 9) & MASK;
    s->word[2] ^= s->word[0];
    s->word[3] ^= s->word[1];
    s->word[1] ^= s->word[2];
    s->word[0] ^= s->word[3];
    s->word[2] ^= t;
    s->word[3] = rotl(s->word[3], 11U);
    return MCMC89_OK;
}

mcmc89_status mcmc89_xoshiro_seed(mcmc89_xoshiro128 *state,
    const unsigned long seed[4])
{
    mcmc89_xoshiro128 tmp;
    size_t i;
    if (!state || !seed)
        return MCMC89_INVALID;
    for (i = 0; i < 4; ++i)
        tmp.word[i] = seed[i];
    if (!valid(&tmp))
        return MCMC89_INVALID;
    *state = tmp;
    return MCMC89_OK;
}

mcmc89_status mcmc89_xoshiro_bind(mcmc89_xoshiro128 *state,
    mcmc89_rng *rng)
{
    if (!valid(state) || !rng)
        return MCMC89_INVALID;
    rng->bits = next;
    rng->context = state;
    return MCMC89_OK;
}

mcmc89_status mcmc89_xoshiro_jump(mcmc89_xoshiro128 *state)
{
    static const unsigned long jump[4] =
    {
        0x8764000bUL, 0xf542d2d3UL, 0x6fa035c3UL, 0x77f2db5bUL
    };
    mcmc89_xoshiro128 acc = {{0, 0, 0, 0}};
    size_t i, k;
    unsigned int b;
    unsigned long ignored;
    if (!valid(state))
        return MCMC89_INVALID;
    for (i = 0; i < 4; ++i)
        for (b = 0; b < 32; ++b)
        {
            if (jump[i] & (1UL << b))
                for (k = 0; k < 4; ++k)
                    acc.word[k] ^= state->word[k];
            (void)next(state, &ignored);
        }
    *state = acc;
    return MCMC89_OK;
}

mcmc89_status mcmc89_uniform(mcmc89_rng *rng, double *value)
{
    unsigned long a, b;
    mcmc89_status s;
    if (!value)
        return MCMC89_INVALID;
    s = mcmc89_bits(rng, &a);
    if (s != MCMC89_OK)
        return s;
    s = mcmc89_bits(rng, &b);
    if (s != MCMC89_OK)
        return s;
    *value = ((double)(a >> 6) * 67108864.0 +
        (double)(b >> 6) + 0.5) / 4503599627370496.0;
    return MCMC89_OK;
}

mcmc89_status mcmc89_bounded(mcmc89_rng *rng, unsigned long bound,
    unsigned long *value)
{
    unsigned long i, word, threshold;
    mcmc89_status s;
    if (!value || !bound || bound > MASK)
        return MCMC89_INVALID;
    threshold = (MASK - bound + 1UL) % bound;
    for (i = 0; i < RETRY_LIMIT; ++i)
    {
        s = mcmc89_bits(rng, &word);
        if (s != MCMC89_OK)
            return s;
        if (word >= threshold)
        {
            *value = word % bound;
            return MCMC89_OK;
        }
    }
    return MCMC89_LIMIT;
}

mcmc89_status mcmc89_normal(mcmc89_rng *rng, double *value)
{
    double u, v, r;
    unsigned long i;
    mcmc89_status s;
    if (!value)
        return MCMC89_INVALID;
    for (i = 0; i < RETRY_LIMIT; ++i)
    {
        s = mcmc89_uniform(rng, &u);
        if (s != MCMC89_OK)
            return s;
        s = mcmc89_uniform(rng, &v);
        if (s != MCMC89_OK)
            return s;
        u = 2.0 * u - 1.0;
        v = 2.0 * v - 1.0;
        r = u * u + v * v;
        if (r > 0.0 && r < 1.0)
        {
            *value = u * sqrt(-2.0 * log(r) / r);
            return mcmc89_finite(*value) ? MCMC89_OK : MCMC89_NUMERIC;
        }
    }
    return MCMC89_LIMIT;
}
