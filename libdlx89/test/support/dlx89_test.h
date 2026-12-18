#ifndef DLX89_TEST_H
#define DLX89_TEST_H

#include <stdio.h>
#include <string.h>

#include <dlx89.h>

extern int dlx89_test_failures;

#define T_ASSERT(expr)                                                         \
    do                                                                         \
    {                                                                          \
        if (!(expr))                                                           \
        {                                                                      \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr);    \
            dlx89_test_failures = dlx89_test_failures + 1;                     \
        }                                                                      \
    } while (0)

#define T_STATUS(expr, expected)                                               \
    do                                                                         \
    {                                                                          \
        int t_status_ = (expr);                                                \
        if (t_status_ != (int)(expected))                                      \
        {                                                                      \
            fprintf(stderr, "FAIL %s:%d: %s => %d (expected %d)\n", __FILE__,  \
                    __LINE__, #expr, t_status_, (int)(expected));              \
            dlx89_test_failures = dlx89_test_failures + 1;                     \
        }                                                                      \
    } while (0)

#define T_EQ_SIZE(a, b)                                                        \
    do                                                                         \
    {                                                                          \
        size_t t_a_ = (size_t)(a);                                             \
        size_t t_b_ = (size_t)(b);                                             \
        if (t_a_ != t_b_)                                                      \
        {                                                                      \
            fprintf(stderr, "FAIL %s:%d: %s==%s (%lu != %lu)\n", __FILE__,     \
                    __LINE__, #a, #b, (unsigned long)t_a_,                     \
                    (unsigned long)t_b_);                                      \
            dlx89_test_failures = dlx89_test_failures + 1;                     \
        }                                                                      \
    } while (0)

/* Compare a borrowed UTF-8 range with a NUL-terminated ASCII/UTF-8 literal. */
#define T_EQ_STR(str_, lit)                                                    \
    do                                                                         \
    {                                                                          \
        dlx89_str t_s_ = (str_);                                               \
        const char *t_l_ = (lit);                                              \
        size_t t_n_ = strlen(t_l_);                                            \
        if (t_s_.len != t_n_ ||                                                \
            (t_n_ != 0 && memcmp(t_s_.data, t_l_, t_n_) != 0))                 \
        {                                                                      \
            fprintf(stderr, "FAIL %s:%d: %s != \"%s\"\n", __FILE__, __LINE__,  \
                    #str_, t_l_);                                              \
            dlx89_test_failures = dlx89_test_failures + 1;                     \
        }                                                                      \
    } while (0)

int dlx89_test_summary(void);

#endif /* DLX89_TEST_H */
