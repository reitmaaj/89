#include "cat89.h"
#include <cat89/gat.h>
#include <stddef.h>
#include <test.h>

int cat89_test_failures = 0;

static const cat89_gat_term v0 = {CAT89_GAT_VARIABLE, 0, 0, NULL};
static const cat89_gat_term v1 = {CAT89_GAT_VARIABLE, 1, 0, NULL};
static const cat89_gat_term v2 = {CAT89_GAT_VARIABLE, 2, 0, NULL};
static const cat89_gat_term v3 = {CAT89_GAT_VARIABLE, 3, 0, NULL};
static const cat89_gat_term v4 = {CAT89_GAT_VARIABLE, 4, 0, NULL};
static const cat89_gat_term *const aa[] = {&v0, &v0};
static const cat89_gat_term *const ab[] = {&v0, &v1};
static const cat89_gat_term *const bc[] = {&v1, &v2};
static const cat89_gat_term *const ac[] = {&v0, &v2};
static const cat89_gat_term *const ba[] = {&v1, &v0};
static const cat89_gat_term *const a[] = {&v0};
static const cat89_gat_term identity = {CAT89_GAT_APPLICATION, 2, 1, a};
static const cat89_gat_term *const args[] = {&v0, &v1, &v2, &v3, &v4};
static const cat89_gat_term composed = {CAT89_GAT_APPLICATION, 3, 5, args};
static const cat89_gat_term *const wrong_args[] = {&v0, &v1, &v2, &v4, &v3};
static const cat89_gat_term wrong = {CAT89_GAT_APPLICATION, 3, 5, wrong_args};
static const cat89_gat_type objects[] = {{0, 0, NULL}, {0, 0, NULL}};
static const cat89_gat_type composition[] = {
    {0, 0, NULL}, {0, 0, NULL}, {0, 0, NULL}, {1, 2, ab}, {1, 2, bc}};

/* Ob; Hom(A,B); id(A):Hom(A,A);
 * compose(A,B,C,f:Hom(A,B),g:Hom(B,C)):Hom(A,C).
 */
static const cat89_gat_decl declarations[] = {
    {CAT89_GAT_SORT, {0, NULL}, {0, 0, NULL}},
    {CAT89_GAT_SORT, {2, objects}, {0, 0, NULL}},
    {CAT89_GAT_OPERATION, {1, objects}, {1, 2, aa}},
    {CAT89_GAT_OPERATION, {5, composition}, {1, 2, ac}}};

static const cat89_gat_term *const id_args[] = {&v0, &v0, &v1, &identity, &v2};
static const cat89_gat_term id_composite = {CAT89_GAT_APPLICATION, 3, 5,
                                            id_args};
static const cat89_gat_type id_context[] = {
    {0, 0, NULL}, {0, 0, NULL}, {1, 2, ab}};
static const cat89_gat_equation relations[] = {
    {{3, id_context}, &id_composite, &v2}};

static const cat89_gat_signature signature = {4, declarations, 1, relations};

static cat89_status apply(void *ctx, size_t op, const void *const *values,
                          size_t count, const void **out)
{
    (void)ctx;
    if (op != 3 || count != 5)
    {
        return CAT89_INVALID;
    }
    *out = values[4];
    return CAT89_OK;
}

int main(void)
{
    cat89_gat_context context = {5, composition};
    cat89_gat_type expected = {1, 2, ac};
    cat89_gat_type incorrect = {1, 2, ba};
    cat89_gat_term invalid = {CAT89_GAT_VARIABLE, 5, 0, NULL};
    static const char values[5] = {0, 1, 2, 3, 4};
    const void *valuation[5];
    const void *out;
    size_t i;

    T_START();
    T_STATUS(cat89_gat_validate(&signature, 64), CAT89_OK);
    T_STATUS(cat89_gat_check(&signature, &context, &composed, &expected, 64),
             CAT89_OK);
    T_STATUS(cat89_gat_check(&signature, &context, &wrong, &expected, 64),
             CAT89_DOMAIN);
    T_STATUS(cat89_gat_check(&signature, &context, &composed, &incorrect, 64),
             CAT89_DOMAIN);
    T_STATUS(cat89_gat_check(&signature, &context, &invalid, &expected, 64),
             CAT89_DOMAIN);
    T_STATUS(cat89_gat_validate(&signature, 0), CAT89_NOT_SUPPORTED);
    for (i = 0; i < 5; ++i)
    {
        valuation[i] = &values[i];
    }
    T_STATUS(cat89_gat_evaluate(&signature, &context, &composed, &expected,
                                valuation, 5, apply, NULL, 64, NULL, &out),
             CAT89_OK);
    T_ASSERT(out == &values[4]);
    return T_END() ? 0 : 1;
}
