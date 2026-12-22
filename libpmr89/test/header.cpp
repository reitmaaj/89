#include <pmr89.h>

int main()
{
    pmr89_state *state = 0;
    if (pmr89_state_new(0, 0, &state) != PMR89_OK)
    {
        return 1;
    }
    pmr89_state_free(state);
    return 0;
}
