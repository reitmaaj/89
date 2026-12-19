#include "cat89.h"
#include "cat89/functor.h"
#include "cat89/nat.h"
#include <cat89/adjunction.h>
#include <cat89/finset.h>
#include <stddef.h>
#include <test.h>

int cat89_test_failures = 0;

int main(void)
{
    cat89_category *c = NULL;
    cat89_eq *eq = NULL;
    cat89_functor *id = NULL;
    cat89_nat *eta = NULL;
    cat89_adjunction *adj = NULL;
    const cat89_obj *obj = NULL;
    int valid;

    T_START();
    T_STATUS(cat89_finset_category_new(NULL, &c, &eq), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 2, &obj), CAT89_OK);
    T_STATUS(cat89_functor_identity(c, NULL, &id), CAT89_OK);
    T_STATUS(cat89_nat_identity(id, NULL, &eta), CAT89_OK);
    T_STATUS(cat89_adjunction_new(id, id, eta, eta, NULL, &adj), CAT89_OK);
    cat89_nat_release(eta);
    cat89_functor_release(id);
    T_STATUS(cat89_adjunction_check_left(adj, eq, obj, &valid), CAT89_OK);
    T_ASSERT(valid);
    T_STATUS(cat89_adjunction_check_right(adj, eq, obj, &valid), CAT89_OK);
    T_ASSERT(valid);
    cat89_adjunction_release(adj);
    cat89_eq_release(eq);
    cat89_category_release(c);
    return T_END() ? 0 : 1;
}
