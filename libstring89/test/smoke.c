/* smoke.c - one end-to-end path: validate, copy, build, take, compare, free. */

#include "string89.h"
#include <string.h>

#include "string89_test.h"

int main(void)
{
    static const unsigned char text[] = "h\xC3\xA9llo"; /* h, U+00E9, llo */
    string89_view v;
    string89 s;
    string89 taken;
    string89_buf b;
    int r;

    string89_init(&s);
    string89_init(&taken);
    string89_buf_init(&b);

    r = string89_view_init(&v, text, sizeof(text) - 1);
    string89_test_check(r == STRING89_OK,
                        "smoke: view init accepts valid UTF-8");
    string89_test_valid_view(v, "smoke: view is valid");

    r = string89_from_view(&s, NULL, v);
    string89_test_check(r == STRING89_OK, "smoke: from_view copies");
    string89_test_valid_str(&s, "smoke: string is valid");
    string89_test_check(string89_view_equal(string89_view_of(&s), v) != 0,
                        "smoke: string equals source view");

    r = string89_buf_append(&b, NULL, v);
    string89_test_check(r == STRING89_OK, "smoke: append");
    string89_test_valid_buf(&b, "smoke: buffer is valid");

    r = string89_take(&taken, &b);
    string89_test_check(r == STRING89_OK, "smoke: take");
    string89_test_check(string89_view_equal(string89_view_of(&taken), v) != 0,
                        "smoke: taken equals source");
    string89_test_check(b.data == NULL, "smoke: take resets the buffer");

    string89_free(&s, NULL);
    string89_free(&taken, NULL);
    string89_buf_free(&b, NULL);

    return string89_test_report();
}
