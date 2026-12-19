#include <pmr89/text.h>

#include <pmr89.h>

int main()
{
    pmr89_text_symbols *symbols = 0;
    if (pmr89_text_symbols_new(&symbols) != PMR89_OK)
    {
        return 1;
    }
    pmr89_text_symbols_free(symbols);
    return 0;
}
