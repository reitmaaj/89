#include <cat89/presentation.h>
#include <test.h>

int cat89_test_failures = 0;

static void equations(void)
{
    cat89_presentation_edge graph[3] = {{0, 1}, {1, 0}, {0, 0}};
    static size_t fg[] = {0, 1};
    static size_t gf[] = {1, 0};
    static size_t hh[] = {2, 2};
    static size_t h[] = {2};
    static size_t context[] = {2, 0, 1, 2};
    cat89_presentation_equation eq[2] = {
        {{0, 2, fg}, {0, 0, NULL}},
        {{1, 2, gf}, {1, 0, NULL}}};
    cat89_presentation_path a = {0, 4, context};
    cat89_presentation_path b = {0, 2, hh};
    cat89_presentation_path d = {0, 1, h};
    cat89_presentation_path id = {0, 0, NULL};
    cat89_presentation_result result;
    cat89_presentation *p = NULL;
    cat89_presentation_equation stored;
    size_t target;

    T_STATUS(cat89_presentation_new(2, 3, graph, 2, eq, NULL, &p),
             CAT89_OK);
    fg[0] = 2;
    T_STATUS(cat89_presentation_equation_at(p, 0, &stored), CAT89_OK);
    T_EQ_UL(stored.left.edges[0], 0);
    T_STATUS(cat89_presentation_target(p, &a, &target), CAT89_OK);
    T_EQ_UL(target, 0);
    T_STATUS(cat89_presentation_compare(p, &a, &b, 4, 20, &result),
             CAT89_OK);
    T_ASSERT(result == CAT89_PRESENTATION_EQUAL);
    T_STATUS(cat89_presentation_compare(p, &a, &b, 3, 20, &result),
             CAT89_OK);
    T_ASSERT(result == CAT89_PRESENTATION_UNKNOWN);
    T_STATUS(cat89_presentation_compare(p, &a, &a, 0, 0, &result),
             CAT89_OK);
    T_ASSERT(result == CAT89_PRESENTATION_EQUAL);
    T_STATUS(cat89_presentation_compare(p, &d, &id, 3, 2, &result),
             CAT89_OK);
    T_ASSERT(result == CAT89_PRESENTATION_UNKNOWN);
    cat89_presentation_release(p);
}

static void finite_search(void)
{
    cat89_presentation_edge graph[3] = {{0, 0}, {0, 0}, {0, 0}};
    static size_t a[] = {0};
    static size_t b[] = {1};
    static size_t c[] = {2};
    cat89_presentation_equation eq = {{0, 1, a}, {0, 1, b}};
    cat89_presentation_path target = {0, 1, c};
    cat89_presentation_result result;
    cat89_presentation *p = NULL;

    T_STATUS(cat89_presentation_new(1, 3, graph, 1, &eq, NULL, &p),
             CAT89_OK);
    T_STATUS(cat89_presentation_compare(p, &eq.left, &target, 1, 1,
                                        &result), CAT89_OK);
    T_ASSERT(result == CAT89_PRESENTATION_UNKNOWN);
    T_STATUS(cat89_presentation_compare(p, &eq.left, &target, 1, 2,
                                        &result), CAT89_OK);
    T_ASSERT(result == CAT89_PRESENTATION_DISTINCT);
    T_STATUS(cat89_presentation_compare(p, &eq.left, &eq.right, 1, 1,
                                        &result), CAT89_OK);
    T_ASSERT(result == CAT89_PRESENTATION_EQUAL);
    cat89_presentation_release(p);
}

static void category(void)
{
    cat89_presentation_edge graph[2] = {{0, 1}, {1, 2}};
    static size_t f[] = {0};
    static size_t g[] = {1};
    cat89_presentation_path a = {0, 1, f};
    cat89_presentation_path b = {1, 1, g};
    cat89_presentation_path path;
    cat89_presentation *p = NULL;
    cat89_category *c = NULL;
    cat89_mor *fm = NULL;
    cat89_mor *gm = NULL;
    cat89_mor *gf = NULL;
    const cat89_obj *o;
    const cat89_obj *target;

    T_STATUS(cat89_presentation_new(3, 2, graph, 0, NULL, NULL, &p),
             CAT89_OK);
    T_STATUS(cat89_presentation_category_new(p, NULL, &c), CAT89_OK);
    cat89_presentation_release(p);
    T_STATUS(cat89_presentation_mor(c, &a, &fm), CAT89_OK);
    T_STATUS(cat89_presentation_mor(c, &b, &gm), CAT89_OK);
    T_STATUS(cat89_compose(c, gm, fm, &gf), CAT89_OK);
    T_STATUS(cat89_presentation_mor_path(c, gf, &path), CAT89_OK);
    T_EQ_UL(path.source, 0);
    T_EQ_UL(path.length, 2);
    T_EQ_UL(path.edges[0], 0);
    T_EQ_UL(path.edges[1], 1);
    T_STATUS(cat89_presentation_obj(c, 2, &o), CAT89_OK);
    T_STATUS(cat89_cod(c, gf, &target), CAT89_OK);
    T_ASSERT(cat89_obj_same(c, target, o));
    cat89_mor_release(c, gf);
    cat89_mor_release(c, gm);
    cat89_mor_release(c, fm);
    cat89_category_release(c);
}

int main(void)
{
    T_START();
    equations();
    finite_search();
    category();
    return T_END() ? 0 : 1;
}
