#include <pmr89.h>

#include <assert.h>
#include <limits.h>
#include <stdio.h>

#define N(a) (sizeof(a) / sizeof((a)[0]))

static const pmr89_term x[] = { -1 };
static const pmr89_term y[] = { -2 };
static const pmr89_term xx[] = { -1, -1 };
static const pmr89_term a[] = { 0 };
static const pmr89_term b[] = { 1 };
static const pmr89_term aa[] = { 0, 0 };
static const pmr89_term ab[] = { 0, 1 };
static const pmr89_atom lhs[] = { { 1, 1, x }, { 1, 1, x } };
static const pmr89_atom rhs[] = { { 2, 1, x } };
static const pmr89_rule pair = { 1, lhs, N(lhs), rhs, N(rhs) };

struct visits
{
    size_t count;
    unsigned int mask;
    pmr89_status status;
};

static pmr89_status visit(void *context, const pmr89_instance *instance)
{
    struct visits *v;

    v = context;
    ++v->count;
    if (instance->rule->nvars != 0)
    {
        assert(instance->binding[0] == 0 || instance->binding[0] == 1);
        v->mask |= 1U << (unsigned int)instance->binding[0];
    }
    return v->status;
}

static size_t count_fact(const pmr89_state *state, unsigned long pred,
                         pmr89_term term)
{
    const pmr89_fact *facts;
    size_t n;
    size_t i;

    facts = pmr89_state_facts(state, &n);
    for (i = 0; i < n; ++i)
    {
        if (facts[i].atom.predicate == pred && facts[i].atom.arity == 1 &&
            facts[i].atom.terms[0] == term)
        {
            return facts[i].count;
        }
    }
    return 0;
}

static void test_multiplicity(void)
{
    static const pmr89_fact facts[] = {
        { { 1, 1, a }, 1 }, { { 1, 1, a }, 1 }, { { 1, 1, b }, 1 }
    };
    static const pmr89_instance instance = { &pair, a };
    pmr89_state *state;
    pmr89_state *next;
    pmr89_state *untouched;
    struct visits v = { 0, 0, PMR89_OK };

    assert(pmr89_state_new(facts, N(facts), &state) == PMR89_OK);
    assert(count_fact(state, 1, 0) == 2);
    assert(pmr89_match(state, &pair, visit, &v) == PMR89_OK);
    assert(v.count == 1 && v.mask == 1);
    assert(pmr89_apply(state, &instance, 1, &next) == PMR89_OK);
    assert(count_fact(next, 1, 0) == 0 && count_fact(next, 1, 1) == 1);
    assert(count_fact(next, 2, 0) == 1 && count_fact(state, 1, 0) == 2);
    untouched = state;
    assert(pmr89_apply(next, &instance, 1, &untouched) == PMR89_CONFLICT);
    assert(untouched == state);
    pmr89_state_free(next);
    pmr89_state_free(state);
}

static void test_unification(void)
{
    static const pmr89_fact facts[] = {
        { { 3, 2, ab }, 1 }, { { 3, 2, aa }, 1 }, { { 4, 1, b }, 1 }
    };
    static const pmr89_atom pattern[] = { { 3, 2, xx } };
    static const pmr89_atom mixed[] = { { 3, 2, xx }, { 4, 1, x } };
    static const pmr89_rule repeat = { 1, pattern, 1, NULL, 0 };
    static const pmr89_rule join = { 1, mixed, N(mixed), NULL, 0 };
    pmr89_state *state;
    struct visits v = { 0, 0, PMR89_OK };

    assert(pmr89_state_new(facts, N(facts), &state) == PMR89_OK);
    assert(pmr89_match(state, &repeat, visit, &v) == PMR89_OK);
    assert(v.count == 1 && v.mask == 1);
    v.count = 0;
    assert(pmr89_match(state, &join, visit, &v) == PMR89_OK);
    assert(v.count == 0);
    pmr89_state_free(state);
}

static void test_parallel(void)
{
    static const pmr89_atom consume[] = { { 1, 1, x } };
    static const pmr89_atom produce[] = { { 2, 1, x } };
    static const pmr89_rule forward = { 1, consume, 1, produce, 1 };
    static const pmr89_rule reverse = { 1, produce, 1, consume, 1 };
    static const pmr89_fact facts[] = {
        { { 1, 1, a }, 1 }, { { 1, 1, b }, 1 }
    };
    static const pmr89_instance compatible[] = {
        { &forward, a }, { &forward, b }
    };
    static const pmr89_instance competing[] = {
        { &forward, a }, { &forward, a }
    };
    static const pmr89_instance chained[] = {
        { &forward, a }, { &reverse, a }
    };
    pmr89_state *state;
    pmr89_state *next;

    assert(pmr89_state_new(facts, N(facts), &state) == PMR89_OK);
    next = state;
    assert(pmr89_apply(state, competing, N(competing), &next) == PMR89_CONFLICT);
    assert(next == state);
    assert(pmr89_apply(state, chained, N(chained), &next) == PMR89_CONFLICT);
    assert(next == state);
    assert(pmr89_apply(state, compatible, N(compatible), &next) == PMR89_OK);
    assert(count_fact(next, 2, 0) == 1 && count_fact(next, 2, 1) == 1);
    assert(count_fact(next, 1, 0) == 0);
    pmr89_state_free(next);
    pmr89_state_free(state);
}

static void test_outcomes(void)
{
    static const pmr89_atom out[] = { { 1, 1, y } };
    static const pmr89_rule invalid = { 2, lhs, N(lhs), out, 1 };
    static const pmr89_atom nullary[] = { { 5, 0, NULL } };
    static const pmr89_rule create = { 0, NULL, 0, nullary, 1 };
    static const pmr89_instance instance = { &create, NULL };
    static const pmr89_fact full[] = { { { 5, 0, NULL }, (size_t)-1 } };
    static const pmr89_fact bad[] = { { { 5, 1, x }, 1 } };
    static const pmr89_term min[] = { LONG_MIN };
    static const pmr89_atom invalid_min[] = { { 1, 1, min } };
    static const pmr89_rule min_rule = { 1, invalid_min, 1, NULL, 0 };
    pmr89_state *state;
    pmr89_state *next;
    struct visits v = { 0, 0, PMR89_END };
    size_t n;
    const pmr89_fact *view;

    assert(pmr89_state_new(NULL, 0, &state) == PMR89_OK);
    assert(pmr89_match(state, &create, visit, &v) == PMR89_END);
    assert(v.count == 1);
    v.status = PMR89_ENOMEM;
    assert(pmr89_match(state, &create, visit, &v) == PMR89_ENOMEM);
    assert(pmr89_match(state, &invalid, visit, &v) == PMR89_EINVAL);
    assert(pmr89_match(state, &min_rule, visit, &v) == PMR89_EINVAL);
    next = state;
    assert(pmr89_state_new(bad, N(bad), &next) == PMR89_EINVAL);
    assert(next == state);
    assert(pmr89_apply(state, &instance, 1, &next) == PMR89_OK);
    view = pmr89_state_facts(next, &n);
    assert(n == 1 && view[0].atom.arity == 0 && view[0].count == 1);
    pmr89_state_free(next);
    pmr89_state_free(state);
    assert(pmr89_state_new(full, N(full), &state) == PMR89_OK);
    next = state;
    assert(pmr89_apply(state, &instance, 1, &next) == PMR89_EOVERFLOW);
    assert(next == state);
    pmr89_state_free(state);
}

struct model_visits
{
    unsigned int mask;
};

static pmr89_status model_visit(void *context, const pmr89_instance *instance)
{
    struct model_visits *m;
    unsigned int bit;

    m = context;
    assert(instance->binding[0] >= 0 && instance->binding[0] < 2);
    assert(instance->binding[1] >= 0 && instance->binding[1] < 2);
    bit = 1U << (unsigned int)(2 * instance->binding[0] + instance->binding[1]);
    assert((m->mask & bit) == 0);
    m->mask |= bit;
    return PMR89_OK;
}

/* Compare enumeration and direct application with all four substitutions
 * over two symbols, for every pair of multiplicities in [0,3]. */
static void test_model(void)
{
    static const pmr89_atom demand[] = { { 1, 1, x }, { 1, 1, y } };
    static const pmr89_rule rule = { 2, demand, 2, NULL, 0 };
    pmr89_fact facts[] = { { { 1, 1, a }, 0 }, { { 1, 1, b }, 0 } };
    pmr89_term binding[2];
    pmr89_instance instance;
    pmr89_state *state;
    pmr89_state *next;
    struct model_visits m;
    size_t i;
    size_t j;
    size_t u;
    size_t v;
    unsigned int expected;
    int enabled;

    instance.rule = &rule;
    instance.binding = binding;
    for (i = 0; i < 4; ++i)
    {
        for (j = 0; j < 4; ++j)
        {
            facts[0].count = i;
            facts[1].count = j;
            assert(pmr89_state_new(facts, 2, &state) == PMR89_OK);
            expected = 0;
            for (u = 0; u < 2; ++u)
            {
                for (v = 0; v < 2; ++v)
                {
                    enabled = facts[u].count >= (size_t)(1 + (u == v)) &&
                              facts[v].count >= 1;
                    binding[0] = (pmr89_term)u;
                    binding[1] = (pmr89_term)v;
                    next = state;
                    if (enabled)
                    {
                        expected |= 1U << (unsigned int)(2 * u + v);
                        assert(pmr89_apply(state, &instance, 1, &next) == PMR89_OK);
                        assert(count_fact(next, 1, 0) == i - (u == 0) - (v == 0));
                        assert(count_fact(next, 1, 1) == j - (u == 1) - (v == 1));
                        pmr89_state_free(next);
                    }
                    else
                    {
                        assert(pmr89_apply(state, &instance, 1, &next) == PMR89_CONFLICT);
                        assert(next == state);
                    }
                }
            }
            m.mask = 0;
            assert(pmr89_match(state, &rule, model_visit, &m) == PMR89_OK);
            assert(m.mask == expected);
            pmr89_state_free(state);
        }
    }
}

int main(void)
{
    test_multiplicity();
    test_unification();
    test_parallel();
    test_outcomes();
    test_model();
    puts("pmr89 tests passed");
    return 0;
}
