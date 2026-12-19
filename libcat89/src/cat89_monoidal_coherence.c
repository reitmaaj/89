#include "cat89.h"
#include "cat89/iso.h"
#include <cat89/monoidal.h>
#include <stddef.h>

/* All arrays contain owned handles; failed operations leave slots NULL. */
static void release(cat89_category *c, cat89_iso **isos, size_t ni,
                    cat89_mor **arrows, size_t nm)
{
    size_t i;

    for (i = 0; i < ni; ++i)
    {
        cat89_iso_release(isos[i]);
    }
    for (i = 0; i < nm; ++i)
    {
        cat89_mor_release(c, arrows[i]);
    }
}

static cat89_status start(const cat89_monoidal *m, const cat89_eq *eq, int *out)
{
    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    if (m == NULL || eq == NULL ||
        cat89_eq_category(eq) != cat89_monoidal_category(m))
    {
        return CAT89_INVALID;
    }
    return CAT89_OK;
}

cat89_status cat89_monoidal_check_triangle(const cat89_monoidal *m,
                                           const cat89_eq *eq,
                                           const cat89_obj *a,
                                           const cat89_obj *b, int *out)
{
    cat89_category *c = cat89_monoidal_category(m);
    cat89_iso *i[3] = {NULL, NULL, NULL};
    cat89_mor *f[5] = {NULL, NULL, NULL, NULL, NULL};
    cat89_status st;

    st = start(m, eq, out);
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_associate(m, a, cat89_monoidal_unit(m), b, &i[0]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_left_unit(m, b, &i[1]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_right_unit(m, a, &i[2]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_identity(c, a, &f[0]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_identity(c, b, &f[1]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_mor(m, f[0], cat89_iso_forward(i[1]), &f[2]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_mor(m, cat89_iso_forward(i[2]), f[1], &f[3]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_compose(c, f[2], cat89_iso_forward(i[0]), &f[4]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_mor_equal(eq, f[4], f[3], out);
    }
    release(c, i, 3, f, 5);
    return st;
}

cat89_status
cat89_monoidal_check_pentagon(const cat89_monoidal *m, const cat89_eq *eq,
                              const cat89_obj *a, const cat89_obj *b,
                              const cat89_obj *c, const cat89_obj *d, int *out)
{
    cat89_category *category = cat89_monoidal_category(m);
    const cat89_obj *ab = NULL;
    const cat89_obj *bc = NULL;
    const cat89_obj *cd = NULL;
    cat89_iso *i[5] = {NULL, NULL, NULL, NULL, NULL};
    cat89_mor *f[7] = {NULL, NULL, NULL, NULL, NULL, NULL, NULL};
    cat89_status st;

    st = start(m, eq, out);
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_obj(m, a, b, &ab);
    }
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_obj(m, b, c, &bc);
    }
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_obj(m, c, d, &cd);
    }
    /* Short path: alpha_(ab,c,d), alpha_(a,b,cd). */
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_associate(m, ab, c, d, &i[0]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_associate(m, a, b, cd, &i[1]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_compose(category, cat89_iso_forward(i[1]),
                           cat89_iso_forward(i[0]), &f[0]);
    }
    /* Long path: alpha_(a,b,c) tensor id_d, alpha_(a,bc,d),
     * id_a tensor alpha_(b,c,d). */
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_associate(m, a, b, c, &i[2]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_associate(m, a, bc, d, &i[3]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_associate(m, b, c, d, &i[4]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_identity(category, d, &f[1]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_identity(category, a, &f[2]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_mor(m, cat89_iso_forward(i[2]), f[1], &f[3]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_mor(m, f[2], cat89_iso_forward(i[4]), &f[4]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_compose(category, cat89_iso_forward(i[3]), f[3], &f[5]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_compose(category, f[4], f[5], &f[6]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_mor_equal(eq, f[0], f[6], out);
    }
    release(category, i, 5, f, 7);
    return st;
}
