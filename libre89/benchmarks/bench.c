#include "re89.h"
#include "bench_direct.h"
#include "bench_table.h"
#include "corpus.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef WITH_RE2C
int bench_re2c(const unsigned char *);
#endif

static re89_context *contexts[3];
static int nfa(const unsigned char *s, size_t n)
{
    unsigned char a;
    re89_match(contexts[0],s,n,&a); return a;
}
static int lazy(const unsigned char *s, size_t n)
{
    unsigned char a;
    re89_match(contexts[1],s,n,&a); return a;
}
static int eager(const unsigned char *s, size_t n)
{
    unsigned char a;
    re89_match(contexts[2],s,n,&a); return a;
}
static int direct(const unsigned char *s, size_t n)
{
    unsigned char a;
    bench_direct_match(s,n,&a); return a;
}
static int table(const unsigned char *s, size_t n)
{
    unsigned char a;
    bench_table_match(s,n,&a); return a;
}
#ifdef WITH_RE2C
static int re2c_match(const unsigned char *s, size_t n)
{
    (void)n; return bench_re2c(s);
}
#endif

static void run(const char *name,int (*fn)(const unsigned char *,size_t),
                unsigned long rounds)
{
    size_t i, lengths[WORDS], total;
    unsigned long k, hits, wanted;
    clock_t start, finish;
    double seconds;
    total = 0; wanted = 0; hits = 0;
    for (i = 0; i < WORDS; ++i) {
        lengths[i] = strlen(words[i]); total += lengths[i];
        wanted += (unsigned long)expected[i];
        assert(fn((const unsigned char *)words[i],lengths[i]) == expected[i]);
    }
    start = clock();
    for (k = 0; k < rounds; ++k)
        for (i = 0; i < WORDS; ++i)
            hits += (unsigned long)fn((const unsigned char *)words[i],lengths[i]);
    finish = clock();
    assert(hits == wanted * rounds);
    seconds = (double)(finish-start)/CLOCKS_PER_SEC;
    printf("%-16s %10.3f ms %10.2f MB/s\n",name,seconds*1000,
           seconds > 0 ? (double)total*rounds/seconds/1000000.0 : 0);
}

int main(int argc,char **argv)
{
    re89_pattern pattern;
    re89_program *p;
    re89_context *c;
    unsigned long rounds, k;
    size_t i;
    clock_t start, finish;
    rounds = argc == 2 ? strtoul(argv[1],NULL,10) : 100000UL;
    if (!rounds) return 2;
    pattern.data = "[a-z]+[0-9]+"; pattern.length = strlen(pattern.data);
    start = clock();
    for (k = 0; k < 1000; ++k) {
        p = re89_compile(&pattern,1,NULL,NULL); assert(p);
        re89_program_free(p);
    }
    finish = clock();
    printf("compile NFA      %10.3f us/op\n",
           (double)(finish-start)*1000/CLOCKS_PER_SEC);
    p = re89_compile(&pattern,1,NULL,NULL); assert(p);
    start = clock();
    for (k = 0; k < 1000; ++k) {
        c = re89_context_new(p,RE89_DFA,0); assert(c);
        re89_context_free(c);
    }
    finish = clock();
    printf("construct DFA    %10.3f us/op\n",
           (double)(finish-start)*1000/CLOCKS_PER_SEC);
    contexts[0] = re89_context_new(p,RE89_NFA,0);
    contexts[1] = re89_context_new(p,RE89_ADAPTIVE,64);
    contexts[2] = re89_context_new(p,RE89_DFA,0);
    for (i = 0; i < 3; ++i) assert(contexts[i]);
    run("NFA",nfa,rounds); run("lazy DFA",lazy,rounds);
    run("eager DFA",eager,rounds); run("direct C89",direct,rounds);
    run("table C89",table,rounds);
#ifdef WITH_RE2C
    run("re2c C",re2c_match,rounds);
#endif
    for (i = 0; i < 3; ++i) re89_context_free(contexts[i]);
    re89_program_free(p);
    return 0;
}
