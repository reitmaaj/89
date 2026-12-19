#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "re89.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

struct rule {
    char *name;
    re89_pattern pattern;
};
struct spec {
    struct rule *rules;
    size_t count, cap;
    char *data;
};

static int space(int c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static int letter(int c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static int digit(int c) { return c >= '0' && c <= '9'; }

static void skip(const char **s)
{
    for (;;) {
        while (space((unsigned char)**s)) ++*s;
        if (**s != '#') return;
        while (**s && **s != '\n') ++*s;
    }
}

static char *copy(const char *s, size_t n)
{
    char *p;
    if (n == (size_t)-1) return NULL;
    p = (char *)malloc(n + 1);
    if (p) { memcpy(p, s, n); p[n] = 0; }
    return p;
}

static int append(struct spec *sp, const char *name, size_t nn,
                  const char *pat, size_t pn)
{
    struct rule *r;
    size_t i, cap;
    for (i = 0; i < sp->count; ++i)
        if (strlen(sp->rules[i].name) == nn &&
            !memcmp(sp->rules[i].name, name, nn)) return 0;
    if (sp->count == sp->cap) {
        cap = sp->cap ? sp->cap * 2 : 16;
        if (cap < sp->cap || cap > (size_t)-1 / sizeof(*r)) return 0;
        r = (struct rule *)realloc(sp->rules, cap * sizeof(*r));
        if (!r) return 0;
        sp->rules = r; sp->cap = cap;
    }
    r = &sp->rules[sp->count];
    r->name = copy(name, nn);
    if (!r->name) return 0;
    r->pattern.data = pat; r->pattern.length = pn;
    ++sp->count;
    return 1;
}

static int parse(struct spec *sp)
{
    const char *s, *name, *pat;
    size_t nn, pn;
    s = sp->data;
    skip(&s);
    while (*s) {
        name = s;
        if (!letter((unsigned char)*s)) goto bad;
        do { ++s; } while (letter((unsigned char)*s) || digit((unsigned char)*s));
        nn = (size_t)(s - name);
        skip(&s);
        if (*s != '=') goto bad;
        ++s; skip(&s);
        if (*s != '/') goto bad;
        pat = ++s;
        while (*s && *s != '/') {
            if (*s == '\\') {
                ++s;
                if (!*s) goto bad;
            }
            ++s;
        }
        if (*s != '/') goto bad;
        pn = (size_t)(s - pat);
        ++s; skip(&s);
        if (*s != ';') goto bad;
        ++s;
        if (!append(sp, name, nn, pat, pn)) goto bad;
        skip(&s);
    }
    if (sp->count) return 1;
bad:
    fprintf(stderr, "invalid or empty specification near byte %lu\n",
            (unsigned long)(s - sp->data));
    return 0;
}

static char *read_file(const char *name)
{
    FILE *f;
    char *p, *q;
    size_t n, cap;
    int c;
    f = fopen(name, "rb");
    if (!f) return NULL;
    cap = 4096; n = 0;
    p = (char *)malloc(cap);
    if (!p) { fclose(f); return NULL; }
    while ((c = fgetc(f)) != EOF) {
        if (!c) { free(p); fclose(f); return NULL; }
        if (n == cap - 1) {
            if (cap > (size_t)-1 / 2) { free(p); fclose(f); return NULL; }
            cap *= 2; q = (char *)realloc(p, cap);
            if (!q) { free(p); fclose(f); return NULL; }
            p = q;
        }
        p[n++] = (char)c;
    }
    if (ferror(f)) { free(p); fclose(f); return NULL; }
    fclose(f); p[n] = 0;
    return p;
}

static void destroy(struct spec *sp)
{
    size_t i;
    for (i = 0; i < sp->count; ++i) free(sp->rules[i].name);
    free(sp->rules); free(sp->data);
}

static int header(FILE *f, const struct spec *sp, const char *name)
{
    size_t i;
    fprintf(f, "#ifndef %s_RE89_H\n#define %s_RE89_H\n#include <stddef.h>\n"
            "#ifdef __cplusplus\nextern \"C\" {\n#endif\n", name, name);
    for (i = 0; i < sp->count; ++i)
        fprintf(f, "#define %s_ID_%s %luUL\n", name, sp->rules[i].name,
                (unsigned long)i);
    fprintf(f, "#define %s_PATTERN_COUNT %luUL\n"
            "void %s_match(const unsigned char *, size_t, unsigned char *);\n"
            "int %s_prefix(const unsigned char *, size_t, size_t *, unsigned char *);\n"
            "#ifdef __cplusplus\n}\n#endif\n#endif\n",
            name, (unsigned long)sp->count, name, name);
    return !ferror(f);
}

/* New output files belong to the invoking user. Respect existing file
 * permissions when replacing output, and do not widen them on creation. */
static FILE *open_output(const char *path)
{
    int fd;
    FILE *stream;
#ifdef _WIN32
    fd = _open(path, _O_WRONLY | _O_CREAT | _O_TRUNC | _O_TEXT,
               _S_IREAD | _S_IWRITE);
#else
    fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
#endif
    if (fd < 0) return NULL;
#ifdef _WIN32
    stream = _fdopen(fd, "w");
    if (!stream) _close(fd);
#else
    stream = fdopen(fd, "w");
    if (!stream) close(fd);
#endif
    return stream;
}

int main(int argc, char **argv)
{
    const char *input, *output, *hpath, *name;
    re89_backend backend;
    re89_program *p;
    re89_pattern *patterns;
    re89_error err;
    struct spec sp;
    FILE *f;
    int i, ok;
    size_t j;
    input = output = hpath = NULL; name = "re89_generated";
    backend = RE89_DIRECT;
    memset(&sp, 0, sizeof(sp));
    for (i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--backend=table")) backend = RE89_TABLE;
        else if (!strcmp(argv[i], "--backend=direct")) backend = RE89_DIRECT;
        else if (!strcmp(argv[i], "-o") && i + 1 < argc) output = argv[++i];
        else if (!strcmp(argv[i], "--header") && i + 1 < argc) hpath = argv[++i];
        else if (!strcmp(argv[i], "--name") && i + 1 < argc) name = argv[++i];
        else if (argv[i][0] != '-' && !input) input = argv[i];
        else goto usage;
    }
    if (!input || !output || !strcmp(input, output) ||
        (hpath && (!strcmp(hpath, input) || !strcmp(hpath, output)))) goto usage;
    sp.data = read_file(input);
    if (!sp.data) { fprintf(stderr, "cannot read %s\n", input); return 1; }
    if (!parse(&sp)) { destroy(&sp); return 1; }
    if (sp.count > (size_t)-1 / sizeof(*patterns)) { destroy(&sp); return 1; }
    patterns = (re89_pattern *)malloc(sp.count * sizeof(*patterns));
    if (!patterns) { destroy(&sp); return 1; }
    for (j = 0; j < sp.count; ++j) patterns[j] = sp.rules[j].pattern;
    p = re89_compile(patterns, sp.count, NULL, &err);
    free(patterns);
    if (!p) {
        fprintf(stderr, "rule %lu, byte %lu: %s\n", (unsigned long)err.pattern,
                (unsigned long)err.offset, err.message);
        destroy(&sp); return 1;
    }
    f = open_output(output);
    ok = 0;
    if (f) {
        ok = re89_emit_c(p, f, name, backend, 0) == 0;
        if (fclose(f)) ok = 0;
    }
    if (ok && hpath) {
        f = open_output(hpath);
        if (!f) ok = 0;
        else { ok = header(f, &sp, name); if (fclose(f)) ok = 0; }
    }
    if (!ok) fprintf(stderr, "emission failed (name, state budget or I/O)\n");
    re89_program_free(p); destroy(&sp);
    return ok ? 0 : 1;
usage:
    fprintf(stderr, "usage: re89c [--backend=direct|table] [--name NAME] "
            "[--header FILE] INPUT -o OUTPUT\n");
    return 2;
}
