#ifndef STRING89_TEST_H
#define STRING89_TEST_H

#include "unicode89.h"
#include <stddef.h>

#include "string89.h"

extern int string89_test_failures;
extern int string89_test_checks;

void string89_test_check(int cond, const char *what);
void string89_test_check_status(int got, int want, const char *what);
int string89_test_report(void);

/* View over a NUL-terminated test literal. */
string89_view string89_test_cview(const char *s);

/* Build a valid buffer from scalar values; returns the new length. */
size_t string89_test_put_cp(unsigned char *buf, size_t at, unicode89_cp cp);

/* Invariant oracle: shape plus libunicode89 validation. */
void string89_test_valid_view(string89_view v, const char *what);
void string89_test_valid_str(const string89 *s, const char *what);
void string89_test_valid_buf(const string89_buf *s, const char *what);

/* Check that v holds exactly [bytes, bytes + len). */
void string89_test_view_is(string89_view v, const unsigned char *bytes,
                           size_t len, const char *what);

/* ---- Deterministic fault allocator -------------------------------------- */

#define STRING89_TEST_SLOTS 64

typedef struct string89_test_slot
{
    void *p;
    size_t size;
    int used;
} string89_test_slot;

typedef struct string89_test_fault
{
    string89_alloc alloc;
    long fail_at;  /* 1-based allocation index to fail; 0 = never */
    long calls;    /* allocation attempts (malloc + realloc) */
    long frees;    /* free calls on live blocks */
    long live;     /* live blocks */
    long bad_free; /* unknown, double, or cross-allocator free observed */
    unsigned long tag;
    string89_test_slot slots[STRING89_TEST_SLOTS];
} string89_test_fault;

void string89_test_fault_init(string89_test_fault *f, unsigned long tag);

/* Fail the n-th allocation after this call; n == 0 disarms. */
void string89_test_fault_fail_next(string89_test_fault *f, long n);

int string89_test_fault_leaked(const string89_test_fault *f);

/* ---- Deterministic PRNG -------------------------------------------------- */

unsigned long string89_test_rand(unsigned long *state);

#endif
