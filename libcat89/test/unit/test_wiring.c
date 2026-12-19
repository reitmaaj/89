#include "cat89.h"
#include "cat89/operad.h"
#include <cat89/wiring.h>
#include <stddef.h>
#include <test.h>

int cat89_test_failures = 0;

static const size_t type[] = {7};
static const size_t other[] = {8};
static const size_t zero[] = {0};
static const size_t one[] = {1};
static const size_t two[] = {2};
static const cat89_wiring_interface i = {1, type, 1, type};
static const cat89_wiring_box serial[] = {{{1, type, 1, type}, zero},
                                          {{1, type, 1, type}, one}};
static const cat89_wiring_box bad_type[] = {{{1, other, 1, type}, zero}};
static const cat89_wiring_box feedback[] = {{{1, type, 1, type}, one}};

int main(void)
{
    cat89_wiring *d = NULL;
    cat89_wiring *id = NULL;
    cat89_wiring *wire = NULL;
    cat89_wiring *x = NULL;
    cat89_wiring *y = NULL;
    cat89_wiring *z = NULL;
    cat89_operad_operation *op = NULL;
    const cat89_operad_ops *ops = cat89_wiring_operad_provider();
    cat89_wiring_box b;

    T_START();
    T_STATUS(cat89_wiring_new(&i, serial, 2, two, NULL, &d), CAT89_OK);
    T_STATUS(cat89_wiring_identity(&i, NULL, &id), CAT89_OK);
    T_STATUS(cat89_wiring_insert(id, 0, d, NULL, &x), CAT89_OK);
    T_ASSERT(cat89_wiring_equal(d, x));
    cat89_wiring_release(x);
    T_STATUS(cat89_wiring_insert(d, 1, id, NULL, &x), CAT89_OK);
    T_ASSERT(cat89_wiring_equal(d, x));
    cat89_wiring_release(x);
    T_STATUS(cat89_wiring_new(&i, NULL, 0, zero, NULL, &wire), CAT89_OK);
    T_STATUS(cat89_wiring_insert(d, 0, wire, NULL, &x), CAT89_OK);
    T_ASSERT(cat89_wiring_equal(id, x));
    cat89_wiring_release(x);

    T_STATUS(cat89_wiring_insert(d, 0, d, NULL, &x), CAT89_OK);
    T_STATUS(cat89_wiring_insert(x, 1, d, NULL, &y), CAT89_OK);
    cat89_wiring_release(x);
    T_STATUS(cat89_wiring_insert(d, 1, d, NULL, &x), CAT89_OK);
    T_STATUS(cat89_wiring_insert(d, 0, x, NULL, &z), CAT89_OK);
    T_ASSERT(cat89_wiring_equal(y, z));
    T_EQ_UL(cat89_wiring_box_count(y), 4);
    T_STATUS(cat89_wiring_box_at(y, 3, &b), CAT89_OK);
    T_EQ_UL(b.sources[0], 3);
    T_EQ_UL(cat89_wiring_outputs(y)[0], 4);
    cat89_wiring_release(x);
    cat89_wiring_release(y);
    cat89_wiring_release(z);

    T_STATUS(cat89_operad_identity(ops, NULL, &i, &op), CAT89_OK);
    T_ASSERT(cat89_wiring_equal(id, (const cat89_wiring *)(const void *)op));
    cat89_operad_release(ops, NULL, op);
    T_STATUS(cat89_operad_insert(
                 ops, NULL, (const cat89_operad_operation *)(const void *)id, 0,
                 (const cat89_operad_operation *)(const void *)d, &op),
             CAT89_OK);
    T_ASSERT(cat89_wiring_equal(d, (const cat89_wiring *)(const void *)op));
    cat89_operad_release(ops, NULL, op);

    T_STATUS(cat89_wiring_new(&i, bad_type, 1, one, NULL, &x), CAT89_DOMAIN);
    T_ASSERT(x == NULL);
    T_STATUS(cat89_wiring_new(&i, feedback, 1, one, NULL, &x), CAT89_DOMAIN);
    T_ASSERT(x == NULL);
    cat89_wiring_release(wire);
    cat89_wiring_release(id);
    cat89_wiring_release(d);
    return T_END() ? 0 : 1;
}
