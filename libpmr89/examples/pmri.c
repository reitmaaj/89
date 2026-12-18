/* pmri - interactive parameterized multiset rewriting, not a game policy. */
#include <pmr89.h>
#include <pmr89/text.h>
#include <repl89.h>
#include <repl89/history.h>
#include <string89.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define SIZE_MAXIMUM ((size_t)-1)

typedef struct document
{
    pmr89_text_document *value;
    struct document *next;
} document;

typedef struct option
{
    pmr89_instance instance;
    pmr89_term *binding;
} option;

typedef struct session
{
    pmr89_text_symbols *symbols;
    pmr89_state *state;
    document *first;
    document *last;
    option *options;
    size_t count;
    size_t cap;
} session;

typedef struct bytes
{
    unsigned char *data;
    size_t len;
    size_t cap;
} bytes;

typedef enum command_result
{
    COMMAND_OK,
    COMMAND_ERROR,
    COMMAND_QUIT
} command_result;

static pmr89_status reserve(void **out, size_t *cap, size_t need, size_t width)
{
    size_t n;
    void *p;

    if (need <= *cap)
        return PMR89_OK;
    if (need > SIZE_MAXIMUM / width)
        return PMR89_EOVERFLOW;
    n = *cap == 0 ? 8 : *cap;
    if (n > SIZE_MAXIMUM / width)
        n = need;
    while (n < need)
    {
        if (n > SIZE_MAXIMUM / width / 2)
        {
            n = need;
            break;
        }
        n *= 2;
    }
    p = realloc(*out, n * width);
    if (p == NULL)
        return PMR89_ENOMEM;
    *out = p;
    *cap = n;
    return PMR89_OK;
}

static pmr89_status append_byte(bytes *b, int c)
{
    void *p;
    pmr89_status st;

    if (b->len == SIZE_MAXIMUM)
        return PMR89_EOVERFLOW;
    p = b->data;
    st = reserve(&p, &b->cap, b->len + 1, 1);
    if (st != PMR89_OK)
        return st;
    b->data = p;
    b->data[b->len++] = (unsigned char)c;
    return PMR89_OK;
}

static void clear_options(session *s)
{
    size_t i;

    for (i = 0; i < s->count; ++i)
        free(s->options[i].binding);
    free(s->options);
    s->options = NULL;
    s->count = 0;
    s->cap = 0;
}

static void session_free(session *s)
{
    document *d;
    document *next;

    clear_options(s);
    d = s->first;
    while (d != NULL)
    {
        next = d->next;
        pmr89_text_document_free(d->value);
        free(d);
        d = next;
    }
    pmr89_state_free(s->state);
    pmr89_text_symbols_free(s->symbols);
}

static pmr89_status session_new(session *s)
{
    pmr89_status st;

    s->symbols = NULL;
    s->state = NULL;
    s->first = NULL;
    s->last = NULL;
    s->options = NULL;
    s->count = 0;
    s->cap = 0;
    st = pmr89_text_symbols_new(&s->symbols);
    if (st != PMR89_OK)
        return st;
    st = pmr89_state_new(NULL, 0, &s->state);
    if (st != PMR89_OK)
    {
        pmr89_text_symbols_free(s->symbols);
        s->symbols = NULL;
    }
    return st;
}

static command_result report(pmr89_status st)
{
    if (st == PMR89_OK)
        return COMMAND_OK;
    fprintf(stderr, "pmri: operation failed (%d)\n", (int)st);
    return COMMAND_ERROR;
}

/* The core constructor copies/coalesces borrowed facts. The old state and
 * rules remain untouched unless the whole submission can be admitted. */
static pmr89_status merge(const pmr89_state *a, const pmr89_state *b,
                          pmr89_state **out)
{
    const pmr89_fact *af;
    const pmr89_fact *bf;
    pmr89_fact *facts;
    size_t na;
    size_t nb;
    pmr89_status st;

    af = pmr89_state_facts(a, &na);
    bf = pmr89_state_facts(b, &nb);
    if (na > SIZE_MAXIMUM - nb || na + nb > SIZE_MAXIMUM / sizeof(*facts))
        return PMR89_EOVERFLOW;
    if (na + nb == 0)
        return pmr89_state_new(NULL, 0, out);
    facts = malloc((na + nb) * sizeof(*facts));
    if (facts == NULL)
        return PMR89_ENOMEM;
    if (na != 0)
        memcpy(facts, af, na * sizeof(*facts));
    if (nb != 0)
        memcpy(facts + na, bf, nb * sizeof(*facts));
    st = pmr89_state_new(facts, na + nb, out);
    free(facts);
    return st;
}

static command_result admit(session *s, const unsigned char *data, size_t len,
                            const char *origin)
{
    document *d;
    pmr89_state *next;
    pmr89_text_diagnostic diag;
    pmr89_status st;
    size_t nf;
    size_t nr;

    d = malloc(sizeof(*d));
    if (d == NULL)
        return report(PMR89_ENOMEM);
    d->next = NULL;
    memset(&diag, 0, sizeof(diag));
    st = pmr89_text_parse(s->symbols, data, len, &d->value, &diag);
    if (st != PMR89_OK)
    {
        free(d);
        fprintf(stderr, "pmri: %s:%lu:%lu: %s (%d)\n", origin,
                (unsigned long)diag.line, (unsigned long)diag.column,
                diag.message == NULL ? "parse failed" : diag.message, (int)st);
        return COMMAND_ERROR;
    }
    (void)pmr89_state_facts(pmr89_text_document_state(d->value), &nf);
    (void)pmr89_text_document_rules(d->value, &nr);
    if (nf != 0)
    {
        st = merge(s->state, pmr89_text_document_state(d->value), &next);
        if (st != PMR89_OK)
        {
            pmr89_text_document_free(d->value);
            free(d);
            return report(st);
        }
        pmr89_state_free(s->state);
        s->state = next;
    }
    if (nf != 0 || nr != 0)
        clear_options(s);
    if (nr == 0)
    {
        pmr89_text_document_free(d->value);
        free(d);
    }
    else
    {
        if (s->last == NULL)
            s->first = d;
        else
            s->last->next = d;
        s->last = d;
    }
    return COMMAND_OK;
}

static command_result load(session *s, const char *path)
{
    bytes b = {NULL, 0, 0};
    FILE *f;
    int c;
    int failed;
    pmr89_status st;
    command_result result;

    f = fopen(path, "rb");
    if (f == NULL)
    {
        perror(path);
        return COMMAND_ERROR;
    }
    st = PMR89_OK;
    while (st == PMR89_OK && (c = fgetc(f)) != EOF)
        st = append_byte(&b, c);
    failed = ferror(f);
    if (fclose(f) != 0)
        failed = 1;
    if (failed)
    {
        fprintf(stderr, "pmri: could not read %s\n", path);
        result = COMMAND_ERROR;
    }
    else if (st != PMR89_OK)
        result = report(st);
    else
        result = admit(s, b.data, b.len, path);
    free(b.data);
    return result;
}

static pmr89_status emit(pmr89_status st, string89 *text)
{
    if (st == PMR89_OK && text->len != 0 &&
        fwrite(text->data, 1, text->len, stdout) != text->len)
        st = PMR89_EINVAL; /* example-local I/O error */
    string89_free(text, NULL);
    return st;
}

static pmr89_status show_state(const session *s)
{
    string89 text;
    pmr89_status st;

    string89_init(&text);
    st = pmr89_text_print_state(s->symbols, s->state, &text);
    return emit(st, &text);
}

static pmr89_status show_rule(const session *s, const pmr89_rule *r)
{
    string89 text;
    pmr89_status st;

    string89_init(&text);
    st = pmr89_text_print_rule(s->symbols, r, &text);
    return emit(st, &text);
}

static pmr89_status show_rules(const session *s)
{
    document *d;
    const pmr89_rule *r;
    size_t nr;
    size_t i;
    pmr89_status st;

    for (d = s->first; d != NULL; d = d->next)
    {
        r = pmr89_text_document_rules(d->value, &nr);
        for (i = 0; i < nr; ++i)
        {
            st = show_rule(s, &r[i]);
            if (st != PMR89_OK)
                return st;
        }
    }
    return PMR89_OK;
}

/* Build a temporary ground rule using the matcher's binding. No extra
 * public PMR API is necessary to present human-readable transitions. */
static void free_atoms(pmr89_atom *atoms, size_t n)
{
    size_t i;

    for (i = 0; i < n; ++i)
        free((void *)atoms[i].terms);
    free(atoms);
}

static pmr89_status ground_atoms(const pmr89_atom *in, size_t n,
                                 const pmr89_term *binding, pmr89_atom **out)
{
    pmr89_atom *atoms;
    pmr89_term *terms;
    pmr89_term t;
    size_t i;
    size_t j;

    if (n > SIZE_MAXIMUM / sizeof(*atoms))
        return PMR89_EOVERFLOW;
    atoms = n == 0 ? NULL : malloc(n * sizeof(*atoms));
    if (n != 0 && atoms == NULL)
        return PMR89_ENOMEM;
    for (i = 0; i < n; ++i)
    {
        if (in[i].arity > SIZE_MAXIMUM / sizeof(*terms))
        {
            free_atoms(atoms, i);
            return PMR89_EOVERFLOW;
        }
        terms = in[i].arity == 0 ? NULL : malloc(in[i].arity * sizeof(*terms));
        if (in[i].arity != 0 && terms == NULL)
        {
            free_atoms(atoms, i);
            return PMR89_ENOMEM;
        }
        for (j = 0; j < in[i].arity; ++j)
        {
            t = in[i].terms[j];
            terms[j] = t < 0 ? binding[(size_t)(-(t + 1))] : t;
        }
        atoms[i] = in[i];
        atoms[i].terms = terms;
    }
    *out = atoms;
    return PMR89_OK;
}

static pmr89_status show_option(const session *s, size_t number,
                                const pmr89_instance *instance)
{
    pmr89_rule rule;
    pmr89_atom *lhs;
    pmr89_atom *rhs;
    pmr89_status st;
    string89 text;

    rule = *instance->rule;
    st = ground_atoms(rule.lhs, rule.nlhs, instance->binding, &lhs);
    if (st != PMR89_OK)
        return st;
    st = ground_atoms(rule.rhs, rule.nrhs, instance->binding, &rhs);
    if (st == PMR89_OK)
    {
        rule.nvars = 0;
        rule.lhs = lhs;
        rule.rhs = rhs;
        string89_init(&text);
        st = pmr89_text_print_rule(s->symbols, &rule, &text);
        if (st == PMR89_OK && printf("%lu. ", (unsigned long)number) < 0)
            st = PMR89_EINVAL;
        st = emit(st, &text);
        free_atoms(rhs, rule.nrhs);
    }
    free_atoms(lhs, rule.nlhs);
    return st;
}

static pmr89_status collect(void *context, const pmr89_instance *instance)
{
    session *s;
    size_t n;
    pmr89_term *binding;
    void *p;
    pmr89_status st;

    s = context;
    n = instance->rule->nvars;
    if (n > SIZE_MAXIMUM / sizeof(*binding) || s->count == SIZE_MAXIMUM)
        return PMR89_EOVERFLOW;
    p = s->options;
    st = reserve(&p, &s->cap, s->count + 1, sizeof(*s->options));
    if (st != PMR89_OK)
        return st;
    s->options = p;
    binding = n == 0 ? NULL : malloc(n * sizeof(*binding));
    if (n != 0 && binding == NULL)
        return PMR89_ENOMEM;
    if (n != 0)
        memcpy(binding, instance->binding, n * sizeof(*binding));
    s->options[s->count].binding = binding;
    s->options[s->count].instance.rule = instance->rule;
    s->options[s->count].instance.binding = binding;
    ++s->count;
    return PMR89_OK;
}

static pmr89_status options(session *s)
{
    document *d;
    const pmr89_rule *r;
    size_t n;
    size_t i;
    pmr89_status st;

    clear_options(s);
    st = PMR89_OK;
    for (d = s->first; d != NULL && st == PMR89_OK; d = d->next)
    {
        r = pmr89_text_document_rules(d->value, &n);
        for (i = 0; i < n && st == PMR89_OK; ++i)
            st = pmr89_match(s->state, &r[i], collect, s);
    }
    for (i = 0; i < s->count && st == PMR89_OK; ++i)
        st = show_option(s, i + 1, &s->options[i].instance);
    if (st == PMR89_OK && s->count == 0 &&
        puts("No enabled transitions.") == EOF)
        st = PMR89_EINVAL;
    if (st != PMR89_OK)
        clear_options(s);
    return st;
}

static int whitespace(unsigned char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static int equal(const unsigned char *data, size_t n, const char *s)
{
    return n == strlen(s) && memcmp(data, s, n) == 0;
}

static int decimal(const unsigned char *data, size_t n, size_t *out)
{
    size_t i;
    size_t v;
    size_t digit;

    if (n == 0)
        return 0;
    v = 0;
    for (i = 0; i < n; ++i)
    {
        if (data[i] < '0' || data[i] > '9')
            return 0;
        digit = (size_t)(data[i] - '0');
        if (v > (SIZE_MAXIMUM - digit) / 10)
            return 0;
        v = v * 10 + digit;
    }
    *out = v;
    return 1;
}

/* A sequence of menu numbers denotes one simultaneous batch. Repetition
 * requests multiple copies of the same transition, not sequential firing. */
static command_result fire(session *s, const unsigned char *data, size_t len)
{
    pmr89_instance *instances;
    size_t count;
    size_t cap;
    size_t pos;
    size_t start;
    size_t n;
    void *p;
    pmr89_state *next;
    pmr89_status st;

    instances = NULL;
    count = 0;
    cap = 0;
    pos = 0;
    st = PMR89_OK;
    while (pos < len && st == PMR89_OK)
    {
        start = pos;
        while (pos < len && !whitespace(data[pos]))
            ++pos;
        if (!decimal(data + start, pos - start, &n) || n == 0 || n > s->count)
        {
            free(instances);
            fputs("pmri: no such option; run :options\n", stderr);
            return COMMAND_ERROR;
        }
        if (count == SIZE_MAXIMUM)
        {
            st = PMR89_EOVERFLOW;
            break;
        }
        p = instances;
        st = reserve(&p, &cap, count + 1, sizeof(*instances));
        if (st != PMR89_OK)
            break;
        instances = p;
        instances[count++] = s->options[n - 1].instance;
        while (pos < len && whitespace(data[pos]))
            ++pos;
    }
    if (st == PMR89_OK && count == 0)
    {
        free(instances);
        fputs("pmri: usage: :fire N [N ...]\n", stderr);
        return COMMAND_ERROR;
    }
    if (st == PMR89_OK)
        st = pmr89_apply(s->state, instances, count, &next);
    free(instances);
    if (st == PMR89_CONFLICT)
    {
        fputs("pmri: conflicting transitions; state unchanged\n", stderr);
        return COMMAND_ERROR;
    }
    if (st != PMR89_OK)
        return report(st);
    clear_options(s);
    pmr89_state_free(s->state);
    s->state = next;
    return COMMAND_OK;
}

static command_result help(void)
{
    return puts("Enter PMR facts and rules; each submission adds them.\n"
                ":state       print current facts\n"
                ":rules       print rules\n"
                ":options     enumerate enabled ground rewrites\n"
                ":fire N ...  apply options simultaneously\n"
                ":load PATH   add a complete PMR document\n"
                ":reset       discard facts, rules, and symbols\n"
                ":help        show commands\n"
                ":quit        exit (also Ctrl-D)") == EOF
               ? COMMAND_ERROR
               : COMMAND_OK;
}

static command_result command(session *s, const unsigned char *data, size_t len)
{
    size_t end;
    size_t start;
    size_t n;
    char *path;
    command_result result;
    session fresh;
    pmr89_status st;

    end = 0;
    while (end < len && !whitespace(data[end]))
        ++end;
    start = end;
    while (start < len && whitespace(data[start]))
        ++start;
    n = len - start;
    if (equal(data, end, ":fire"))
        return fire(s, data + start, n);
    if (equal(data, end, ":load") && n != 0 && n < SIZE_MAXIMUM &&
        memchr(data + start, '\0', n) == NULL &&
        memchr(data + start, '\n', n) == NULL &&
        memchr(data + start, '\r', n) == NULL)
    {
        path = malloc(n + 1);
        if (path == NULL)
            return report(PMR89_ENOMEM);
        memcpy(path, data + start, n);
        path[n] = '\0';
        result = load(s, path);
        free(path);
        return result;
    }
    if (n == 0)
    {
        if (equal(data, end, ":state"))
            return report(show_state(s));
        if (equal(data, end, ":rules"))
            return report(show_rules(s));
        if (equal(data, end, ":options"))
            return report(options(s));
        if (equal(data, end, ":help"))
            return help();
        if (equal(data, end, ":quit"))
            return COMMAND_QUIT;
        if (equal(data, end, ":reset"))
        {
            st = session_new(&fresh);
            if (st != PMR89_OK)
                return report(st);
            session_free(s);
            *s = fresh;
            return COMMAND_OK;
        }
    }
    fputs("pmri: invalid command; run :help\n", stderr);
    return COMMAND_ERROR;
}

static command_result submit(session *s, const unsigned char *data, size_t len)
{
    const unsigned char *source;
    size_t size;

    source = data;
    size = len;
    while (len != 0 && whitespace(*data))
    {
        ++data;
        --len;
    }
    while (len != 0 && whitespace(data[len - 1]))
        --len;
    if (len == 0)
        return COMMAND_OK;
    if (*data == ':')
        return command(s, data, len);
    return admit(s, source, size, "input");
}

/* In scripts, each physical line is a submission. Use :load for multiline
 * documents. Read raw bytes so malformed UTF-8 reaches the parser unchanged. */
static int batch(session *s)
{
    bytes b = {NULL, 0, 0};
    int c;
    int failed;
    pmr89_status st;
    command_result result;

    failed = 0;
    for (;;)
    {
        c = fgetc(stdin);
        if (c == EOF && ferror(stdin))
        {
            fputs("pmri: input error\n", stderr);
            failed = 1;
            break;
        }
        if (c == EOF || c == '\n')
        {
            result = submit(s, b.data, b.len);
            if (result == COMMAND_ERROR)
                failed = 1;
            if (result == COMMAND_QUIT || c == EOF)
                break;
            b.len = 0;
        }
        else
        {
            st = append_byte(&b, c);
            if (st != PMR89_OK)
            {
                (void)report(st);
                failed = 1;
                break;
            }
        }
    }
    free(b.data);
    return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}

static int interactive(session *s)
{
    repl89_config cfg;
    repl89 *r;
    repl89_text text;
    repl89_result res;
    repl89_status error;
    command_result result;
    int rc;

    cfg.input_fd = STDIN_FILENO;
    cfg.output_fd = STDOUT_FILENO;
    cfg.tab_width = 8;
    cfg.history_limit = 100;
    cfg.continuation_prompt = "... ";
    r = repl89_new(&cfg);
    if (r == NULL)
    {
        fputs("pmri: cannot initialize editor\n", stderr);
        return EXIT_FAILURE;
    }
    rc = EXIT_SUCCESS;
    puts("pmri: :help for commands");
    for (;;)
    {
        fflush(stdout);
        error = REPL89_OK;
        res = repl89_read(r, "pmr> ", &text, &error);
        if (res == REPL89_RESULT_EOF)
            break;
        if (res == REPL89_RESULT_CANCEL)
        {
            puts("^C");
            continue;
        }
        if (res != REPL89_RESULT_SUBMIT)
        {
            fprintf(stderr, "pmri: editor error %d\n", (int)error);
            rc = EXIT_FAILURE;
            break;
        }
        result = submit(s, (const unsigned char *)text.data, text.len);
        if (result == COMMAND_QUIT)
            break;
        if (text.len != 0 &&
            repl89_history_add(r, text.data, text.len) != REPL89_OK)
            fputs("pmri: could not retain history entry\n", stderr);
    }
    repl89_free(r);
    return rc;
}

int main(int argc, char **argv)
{
    session s;
    pmr89_status st;
    int i;
    int rc;

    if (argc > 1 && strcmp(argv[1], "--help") == 0)
    {
        puts("usage: pmri [document.pmr ...]");
        return help() == COMMAND_OK ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    st = session_new(&s);
    if (st != PMR89_OK)
    {
        (void)report(st);
        return EXIT_FAILURE;
    }
    rc = EXIT_SUCCESS;
    for (i = 1; i < argc; ++i)
    {
        if (load(&s, argv[i]) != COMMAND_OK)
        {
            rc = EXIT_FAILURE;
            break;
        }
    }
    if (rc == EXIT_SUCCESS)
        rc = isatty(STDIN_FILENO) && isatty(STDOUT_FILENO) ? interactive(&s)
                                                           : batch(&s);
    if (fflush(stdout) != 0 || ferror(stdout))
        rc = EXIT_FAILURE;
    session_free(&s);
    return rc;
}
