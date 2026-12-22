#ifndef DLX89_FAULT_H
#define DLX89_FAULT_H

/* Test-only allocation-failure hooks, provided by test/fixtures/fault_mem.c.
 * Never installed and never linked into the production archive. */

void dlx89_test_alloc_reset(void);
void dlx89_test_fail_alloc_at(unsigned long n);
unsigned long dlx89_test_alloc_calls(void);

#endif /* DLX89_FAULT_H */
