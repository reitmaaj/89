/* fuzz_target.c - optional libFuzzer entry point for the reader.
 *
 * Built only by `just fuzz-libfuzzer` when the clang fuzzer runtime is
 * available. It shares the property of the deterministic smoke test: a
 * successfully parsed program must be releasable without error. */

#include <stddef.h>

#include <dlx89.h>

int LLVMFuzzerTestOneInput(const unsigned char *data, size_t size);

int LLVMFuzzerTestOneInput(const unsigned char *data, size_t size)
{
    dlx89_program *p;
    dlx89_error e;
    dlx89_status st;

    p = NULL;
    e.status = DLX89_OK;
    st = dlx89_parse(&p, data, size, NULL, &e);
    if (st == DLX89_OK)
    {
        dlx89_program_destroy(p);
    }
    return 0;
}
