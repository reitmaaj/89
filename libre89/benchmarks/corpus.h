#ifndef RE89_BENCH_CORPUS_H
#define RE89_BENCH_CORPUS_H
static const char *const words[] = {
    "identifier1234567890", "verylongidentifierabcdefghijklmnopqrstuvwxyz42",
    "a1", "abc", "01234", "abcdefgh123456789xyz", "lowercase123",
    "x1234567890123456789012345678901234567890", "Mixed42", "z0"
};
static const int expected[] = {1,1,1,0,0,0,1,1,0,1};
#define WORDS (sizeof(words)/sizeof(words[0]))
#endif
