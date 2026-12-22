/* test_status.c - CONVENTIONS.md section 14 status surface. */

#include "string89.h"
#include <string.h>

#include "string89_test.h"

int main(void)
{
    string89_test_check(STRING89_OK == 0, "status: OK is zero");
    string89_test_check(STRING89_EINVAL < 0, "status: EINVAL negative");
    string89_test_check(STRING89_EBOUND < 0, "status: EBOUND negative");

    string89_test_check(strcmp(string89_status_name(STRING89_OK), "OK") == 0,
                        "status: name OK");
    string89_test_check(strcmp(string89_status_name(STRING89_EUTF8), "EUTF8") ==
                            0,
                        "status: name EUTF8");
    string89_test_check(
        strcmp(string89_status_name((string89_status)9999), "UNKNOWN") == 0,
        "status: name unknown");

    string89_test_check(string89_status_message(STRING89_OK) != NULL,
                        "status: message OK");
    string89_test_check(string89_status_message((string89_status)9999) != NULL,
                        "status: message unknown");

    return string89_test_report();
}
