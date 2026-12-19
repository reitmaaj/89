#include "cat89.h"
#include "cat89/functor.h"
#include "cat89/nat.h"
#include <cat89/comonad.h>
#include <cat89/finset.h>
#include <cat89/monad.h>
#include <stddef.h>
#include <test.h>

int cat89_test_failures = 0;

int main(void)
{
    cat89_category *c = NULL;
    cat89_eq *eq = NULL;
    cat89_functor *id = NULL;
    cat89_nat *eta = NULL;
    cat89_monad *m = NULL;
    cat89_comonad *n = NULL;
    const cat89_obj *obj;
    size_t i;
    int valid;

    T_START();
    T_STATUS(cat89_finset_category_new(NULL, &c, &eq), CAT89_OK);
    T_STATUS(cat89_functor_identity(c, NULL, &id), CAT89_OK);
    T_STATUS(cat89_nat_identity(id, NULL, &eta), CAT89_OK);
    T_STATUS(cat89_monad_new(id, eta, eta, NULL, &m), CAT89_OK);
    T_STATUS(cat89_comonad_new(id, eta, eta, NULL, &n), CAT89_OK);
    cat89_nat_release(eta);
    cat89_functor_release(id);
    for (i = 0; i < 8; ++i)
    {
        T_STATUS(cat89_finset_obj(c, i, &obj), CAT89_OK);
        T_STATUS(cat89_monad_check(m, eq, obj, &valid), CAT89_OK);
        T_ASSERT(valid);
        T_STATUS(cat89_comonad_check(n, eq, obj, &valid), CAT89_OK);
        T_ASSERT(valid);
    }
    T_STATUS(cat89_monad_check(m, NULL, obj, &valid), CAT89_INVALID);
    T_ASSERT(!valid);
    cat89_comonad_release(n);
    cat89_monad_release(m);
    cat89_eq_release(eq);
    cat89_category_release(c);
    return T_END() ? 0 : 1;
}
