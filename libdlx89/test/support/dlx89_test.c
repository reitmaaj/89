/* dlx89_test.c - shared test state. Each test binary links this object. */

#include "dlx89_test.h"

int dlx89_test_failures = 0;

int dlx89_test_summary(void)
{
    if (dlx89_test_failures == 0)
    {
        return 0;
    }
    fprintf(stderr, "failures: %d\n", dlx89_test_failures);
    return 1;
}
