/* A C++98/C++23 store provider interoperates with the C evaluator. */
#include <datalog89.h>
#include <stddef.h>

struct store_state
{
    unsigned calls;
    datalog89_const value;
    int reject;
};

extern "C"
{
    static int insert(void *ctx, datalog89_rel relation, size_t arity,
                      const datalog89_const *tuple, int *inserted)
    {
        store_state *state = static_cast<store_state *>(ctx);
        if (relation != 7 || arity != 1 || state->reject)
        {
            return 1;
        }
        ++state->calls;
        state->value = tuple[0];
        *inserted = 1;
        return 0;
    }

    static int scan_open(void *, datalog89_rel, size_t, const datalog89_const *,
                         const unsigned char *, datalog89_scan **)
    {
        return 1;
    }

    static int scan_next(void *, datalog89_scan *, datalog89_const *, int *)
    {
        return 1;
    }

    static void scan_close(void *, datalog89_scan *)
    {
    }
}

int main()
{
    store_state state = {0, 0, 0};
    datalog89_store_ops ops = {insert, scan_open, scan_next, scan_close};
    datalog89_eval_config config;
    config.store.ctx = &state;
    config.store.ops = &ops;
    datalog89_eval *eval = 0;
    datalog89_const fact = 42;
    if (datalog89_eval_create(&config, &eval) != DATALOG89_OK)
    {
        return 1;
    }
    datalog89_status first = datalog89_eval_add_fact(eval, 7, 1, &fact);
    state.reject = 1;
    datalog89_status second = datalog89_eval_add_fact(eval, 7, 1, &fact);
    datalog89_eval_destroy(eval);
    return first == DATALOG89_OK && second == DATALOG89_ESTORE &&
                   state.calls == 1 && state.value == fact
               ? 0
               : 1;
}
