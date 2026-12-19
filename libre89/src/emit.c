#include "private.h"
#include "re89.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>

static int identifier(const char *s)
{
    size_t i;
    const char *letters, *rest;
    letters = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
    rest = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_";
    if (!s || !*s || !strchr(letters, *s)) return 0;
    for (i = 1; s[i]; ++i) if (!strchr(rest, s[i])) return 0;
    return 1;
}

/* C89 %lu is portable for unsigned long, not necessarily for size_t.
 * Reject unrepresentable state indices before emission. */
static void emit_labels(FILE *out, const re89_context *c, const char *name, int classes)
{
    size_t i, j;
    const re89_program *p;
    p = c->p;
    fprintf(out, "static const unsigned char %s_labels[%lu][%lu] = {\n",
            name, (unsigned long)c->used, (unsigned long)p->count);
    for (i = 0; i < c->used; ++i) {
        fputs("    {", out);
        for (j = 0; j < p->count; ++j)
            fprintf(out, "%s%d", j ? "," : "", c->labels[i * p->count + j]);
        fputs("},\n", out);
    }
    fputs("};\n", out);
    if (!classes) return;
    fprintf(out, "static const unsigned char %s_classes[256] = {\n", name);
    for (i = 0; i < 256; ++i)
        fprintf(out, "%u,%s", p->cls[i], i % 16 == 15 ? "\n" : "");
    fputs("};\n", out);
}

/* Emit an integer constant with an unsigned long suffix. */
static void emit_tables(FILE *out, const re89_context *c, const char *name)
{
    size_t i, j;
    const re89_program *p;
    const char *type;
    p = c->p;
    type = c->used - 1 <= UCHAR_MAX ? "unsigned char" :
           c->used - 1 <= USHRT_MAX ? "unsigned short" : "unsigned long";
    fprintf(out, "static const %s %s_trans[%lu][%u] = {\n",
            type, name, (unsigned long)c->used, p->classes);
    for (i = 0; i < c->used; ++i) {
        fputs("    {", out);
        for (j = 0; j < p->classes; ++j)
            fprintf(out, "%s%luUL", j ? "," : "",
                    (unsigned long)c->trans[i * p->classes + j]);
        fputs("},\n", out);
    }
    fputs("};\n", out);
}

static void emit_run_start(FILE *out, const re89_context *c, const char *name)
{
    fprintf(out, "static int %s_run(const unsigned char *s, size_t n,\n"
            "    size_t *consumed, unsigned char *out, int prefix)\n"
            "{\n    size_t i, q, j;\n    int found, accepted;\n"
            "    i = q = 0; found = 0; *consumed = 0;\n"
            "    memset(out, 0, %luUL);\n",
            name, (unsigned long)c->p->count);
}

static void emit_observe(FILE *out, const re89_context *c, const char *name)
{
    unsigned long k;
    k = (unsigned long)c->p->count;
    fprintf(out, "    accepted = 0;\n"
            "    for (j = 0; j < %luUL; ++j)\n"
            "        if (%s_labels[q][j]) accepted = 1;\n"
            "    if (i == n || (prefix && accepted)) {\n"
            "        if (!prefix || accepted) {\n"
            "            memcpy(out, %s_labels[q], %luUL);\n"
            "            *consumed = i; found = accepted;\n"
            "        }\n"
            "    }\n"
            "    if (i == n) return found;\n",
            k, name, name, k);
}

/* Direct-coded transition lowering. No computed goto, case ranges,
 * sentinel reads, or other non-C89 extensions. */
static int needs_classes(const re89_context *c)
{
    size_t i, j;
    for (i = 0; i < c->used; ++i)
        for (j = 1; j < c->p->classes; ++j)
            if (c->trans[i * c->p->classes + j] != c->trans[i * c->p->classes])
                return 1;
    return 0;
}

static void emit_direct(FILE *out, const re89_context *c, const char *name)
{
    size_t i, j, k, dst;
    unsigned long count;
    const re89_program *p;
    p = c->p;
    count = (unsigned long)p->count;
    fprintf(out, "static int %s_run(const unsigned char *s, size_t n,\n"
            "    size_t *consumed, unsigned char *out, int prefix)\n"
            "{\n    size_t i;\n    int found;\n"
            "    i = 0; found = 0; *consumed = 0;\n"
            "    memset(out, 0, %luUL);\n    (void)s;\n"
            "    goto state_0;\n", name, count);
    for (i = 0; i < c->used; ++i) {
        fprintf(out, "state_%lu:\n", (unsigned long)i);
        if (re89_priv_state_accepts(c, i)) {
            fprintf(out, "    if (prefix || i == n) {\n"
                    "        memcpy(out, %s_labels[%lu], %luUL);\n"
                    "        *consumed = i; found = 1;\n"
                    "    }\n    if (i == n) return found;\n",
                    name, (unsigned long)i, count);
        } else {
            /* Reference labels even if the entire language set is empty. */
            fprintf(out, "    if (i == n) {\n"
                    "        if (!prefix) memcpy(out, %s_labels[%lu], %luUL);\n"
                    "        return found;\n    }\n",
                    name, (unsigned long)i, count);
        }
        dst = c->trans[i * p->classes];
        for (j = 1; j < p->classes; ++j)
            if (c->trans[i * p->classes + j] != dst) break;
        if (j == p->classes) {
            fprintf(out, "    ++i; goto state_%lu;\n", (unsigned long)dst);
            continue;
        }
        fprintf(out, "    switch (%s_classes[s[i++]]) {\n", name);
        for (j = 1; j < p->classes; ++j) {
            dst = c->trans[i * p->classes + j];
            if (dst == c->trans[i * p->classes]) continue;
            for (k = 1; k < j; ++k)
                if (c->trans[i * p->classes + k] == dst) break;
            if (k != j) continue;
            for (k = j; k < p->classes; ++k)
                if (c->trans[i * p->classes + k] == dst)
                    fprintf(out, "    case %luUL:\n", (unsigned long)k);
            fprintf(out, "        goto state_%lu;\n", (unsigned long)dst);
        }
        fprintf(out, "    default: goto state_%lu;\n    }\n",
                (unsigned long)c->trans[i * p->classes]);
    }
    fputs("}\n", out);
}

static void emit_table_run(FILE *out, const re89_context *c, const char *name)
{
    emit_tables(out, c, name);
    emit_run_start(out, c, name);
    fputs("    for (;;) {\n", out);
    emit_observe(out, c, name);
    fprintf(out, "    q = %s_trans[q][%s_classes[s[i++]]];\n"
            "    }\n}\n", name, name);
}

int re89_emit_c(const re89_program *p, FILE *out, const char *name,
               re89_backend backend, size_t budget)
{
    re89_context *c;
    if (!out || !identifier(name) ||
        (backend != RE89_TABLE && backend != RE89_DIRECT)) return -1;
    c = re89_context_new(p, RE89_DFA, budget);
    if (!c) return -1;
    if (c->used > ULONG_MAX || p->count > ULONG_MAX) {
        re89_context_free(c); return -1;
    }
    fputs("/* Generated by libre89. UTF-8 bytes, explicit lengths. */\n"
          "#include <stddef.h>\n#include <string.h>\n", out);
    fprintf(out, "void %s_match(const unsigned char *, size_t, unsigned char *);\n"
            "int %s_prefix(const unsigned char *, size_t, size_t *, unsigned char *);\n",
            name, name);
    emit_labels(out, c, name, backend == RE89_TABLE || needs_classes(c));
    if (backend == RE89_TABLE) emit_table_run(out, c, name);
    else emit_direct(out, c, name);
    fprintf(out, "void %s_match(const unsigned char *s, size_t n,\n"
            "    unsigned char *out)\n"
            "{\n    size_t consumed;\n    (void)%s_run(s,n,&consumed,out,0);\n}\n"
            "int %s_prefix(const unsigned char *s, size_t n,\n"
            "    size_t *consumed, unsigned char *out)\n"
            "{\n    return %s_run(s,n,consumed,out,1);\n}\n",
            name, name, name, name);
    re89_context_free(c);
    return ferror(out) ? -1 : 0;
}

