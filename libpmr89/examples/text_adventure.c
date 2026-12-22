#include <pmr89.h>
#include <pmr89/text.h>
#include <string89.h>

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

/* The example reads a regular file as bytes; the parser validates UTF-8. */
static int read_source(const char *path, unsigned char **out, size_t *size)
{
    FILE *f;
    unsigned char *data;
    long n;
    size_t len;
    int ok;

    f = fopen(path, "rb");
    if (f == NULL)
        return 0;
    if (fseek(f, 0, SEEK_END) != 0 || (n = ftell(f)) < 0 ||
        fseek(f, 0, SEEK_SET) != 0)
    {
        fclose(f);
        return 0;
    }
    len = (size_t)n;
    if ((unsigned long)len != (unsigned long)n)
    {
        fclose(f);
        return 0;
    }
    data = len == 0 ? NULL : malloc(len);
    ok = len == 0 || (data != NULL && fread(data, 1, len, f) == len);
    if (fclose(f) != 0)
        ok = 0;
    if (!ok)
    {
        free(data);
        return 0;
    }
    *out = data;
    *size = len;
    return 1;
}

static pmr89_status show(const pmr89_text_symbols *symbols,
                         const pmr89_state *state)
{
    string89 out;
    pmr89_status st;

    string89_init(&out);
    st = pmr89_text_print_state(symbols, state, &out);
    if (st == PMR89_OK && out.len != 0 &&
        fwrite(out.data, 1, out.len, stdout) != out.len)
    {
        st = PMR89_EINVAL; /* example-local I/O failure */
    }
    string89_free(&out, NULL);
    return st;
}

/* No game-specific verbs, actor IDs, or action-generation logic. The menu
 * shows the resulting state for each admissible transition. */
struct menu
{
    const pmr89_text_symbols *symbols;
    const pmr89_state *state;
    pmr89_state *next;
    size_t number;
    size_t choice;
};

static pmr89_status option(void *context, const pmr89_instance *action)
{
    struct menu *m;
    pmr89_state *next;
    pmr89_status st;

    m = context;
    if (m->number == (size_t)-1)
        return PMR89_EOVERFLOW;
    ++m->number;
    if (m->choice != 0 && m->choice != m->number)
        return PMR89_OK;
    st = pmr89_apply(m->state, action, 1, &next);
    if (st != PMR89_OK)
        return st;
    if (m->choice != 0)
    {
        m->next = next;
        return PMR89_END;
    }
    printf("\n%lu. Resulting state:\n", (unsigned long)m->number);
    st = show(m->symbols, next);
    pmr89_state_free(next);
    return st;
}

static pmr89_status enumerate(struct menu *m, const pmr89_rule *rules,
                              size_t count)
{
    pmr89_status st;
    size_t i;

    m->number = 0;
    for (i = 0; i < count; ++i)
    {
        st = pmr89_match(m->state, &rules[i], option, m);
        if (st != PMR89_OK)
            return st;
    }
    return PMR89_OK;
}

int main(int argc, char **argv)
{
    unsigned char *source;
    size_t size;
    pmr89_text_symbols *symbols;
    pmr89_text_document *doc = NULL;
    pmr89_text_diagnostic d;
    pmr89_state *state;
    const pmr89_rule *rules;
    size_t count;
    pmr89_status st;
    struct menu m;
    char line[80];
    char *end;
    unsigned long choice;
    int result;

    if (argc != 2)
    {
        fprintf(stderr, "usage: %s adventure.pmr\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (!read_source(argv[1], &source, &size))
    {
        fprintf(stderr, "could not read %s\n", argv[1]);
        return EXIT_FAILURE;
    }
    st = pmr89_text_symbols_new(&symbols);
    if (st != PMR89_OK)
    {
        free(source);
        return EXIT_FAILURE;
    }
    st = pmr89_text_parse(symbols, source, size, &doc, &d);
    free(source);
    if (st != PMR89_OK)
    {
        fprintf(stderr, "%s:%lu:%lu: %s\n", argv[1], (unsigned long)d.line,
                (unsigned long)d.column, d.message);
        pmr89_text_symbols_free(symbols);
        return EXIT_FAILURE;
    }
    rules = pmr89_text_document_rules(doc, &count);
    st = pmr89_apply(pmr89_text_document_state(doc), NULL, 0, &state);
    result = EXIT_FAILURE;
    if (st == PMR89_OK)
    {
        m.symbols = symbols;
        for (;;)
        {
            puts("\nCurrent state:");
            st = show(symbols, state);
            if (st != PMR89_OK)
                break;
            m.state = state;
            m.choice = 0;
            st = enumerate(&m, rules, count);
            if (st != PMR89_OK)
                break;
            if (m.number == 0)
            {
                puts("No further actions.");
                result = EXIT_SUCCESS;
                break;
            }
            printf("Choose (0 quits): ");
            fflush(stdout);
            if (fgets(line, sizeof(line), stdin) == NULL)
            {
                result = ferror(stdin) ? EXIT_FAILURE : EXIT_SUCCESS;
                break;
            }
            errno = 0;
            choice = strtoul(line, &end, 10);
            if (errno != 0 || end == line || (*end != '\n' && *end != '\0') ||
                choice > m.number)
            {
                puts("Invalid choice.");
                continue;
            }
            if (choice == 0)
            {
                result = EXIT_SUCCESS;
                break;
            }
            m.choice = (size_t)choice;
            st = enumerate(&m, rules, count);
            if (st != PMR89_END)
                break;
            pmr89_state_free(state);
            state = m.next;
        }
        pmr89_state_free(state);
    }
    pmr89_text_document_free(doc);
    pmr89_text_symbols_free(symbols);
    return result;
}
