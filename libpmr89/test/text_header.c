#include <pmr89/text.h>

int main(void)
{
    pmr89_text_symbols *symbols;

    if (pmr89_text_symbols_new(&symbols) != PMR89_OK)
    {
        return 1;
    }
    pmr89_text_symbols_free(symbols);
    return 0;
}
