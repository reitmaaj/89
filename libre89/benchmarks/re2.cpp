#include <re2/re2.h>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include "corpus.h"

int main(int argc,char **argv)
{
    const unsigned long rounds = argc == 2 ? std::strtoul(argv[1],0,10) : 100000UL;
    if (!rounds) return 2;
    const char *pattern = "[a-z]+[0-9]+";
    RE2::Options opts;
    opts.set_never_capture(true);
    std::clock_t start = std::clock();
    for (unsigned long i = 0; i < 1000; ++i) {
        RE2 r(pattern,opts);
        assert(r.ok());
    }
    std::clock_t finish = std::clock();
    std::printf("RE2 compile      %10.3f us/op\n",
                double(finish-start)*1000/CLOCKS_PER_SEC);
    RE2 r(pattern,opts);
    std::size_t total = 0, lengths[WORDS];
    unsigned long wanted = 0, hits = 0;
    for (std::size_t i = 0; i < WORDS; ++i) {
        lengths[i] = std::strlen(words[i]); total += lengths[i];
        wanted += expected[i];
        assert(RE2::FullMatch(re2::StringPiece(words[i],lengths[i]),r) == !!expected[i]);
    }
    start = std::clock();
    for (unsigned long k = 0; k < rounds; ++k)
        for (std::size_t i = 0; i < WORDS; ++i)
            hits += RE2::FullMatch(re2::StringPiece(words[i],lengths[i]),r);
    finish = std::clock();
    assert(hits == wanted * rounds);
    double seconds = double(finish-start)/CLOCKS_PER_SEC;
    std::printf("%-16s %10.3f ms %10.2f MB/s\n","RE2 FullMatch",seconds*1000,
                seconds > 0 ? double(total)*rounds/seconds/1000000.0 : 0);
    return 0;
}
