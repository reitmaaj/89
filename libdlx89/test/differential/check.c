/* check.c - test-only CLI used by the differential suite.
 *
 *   check parse FILE   prints "OK" or the failure status name
 *   check write FILE   prints the canonical spelling, or "!" on failure
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <dlx89.h>

static unsigned char *read_file(const char *path, size_t *len)
{
    FILE *f;
    long size;
    unsigned char *buf;
    size_t got;

    f = fopen(path, "rb");
    if (f == NULL)
    {
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) != 0)
    {
        fclose(f);
        return NULL;
    }
    size = ftell(f);
    if (size < 0)
    {
        fclose(f);
        return NULL;
    }
    if (fseek(f, 0, SEEK_SET) != 0)
    {
        fclose(f);
        return NULL;
    }
    buf = (unsigned char *)malloc((size_t)size + 1);
    if (buf == NULL)
    {
        fclose(f);
        return NULL;
    }
    got = fread(buf, 1, (size_t)size, f);
    fclose(f);
    buf[got] = 0;
    *len = got;
    return buf;
}

static int sink_write(void *ctx, const unsigned char *bytes, size_t len)
{
    FILE *out;

    out = (FILE *)ctx;
    if (fwrite(bytes, 1, len, out) != len)
    {
        return 1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    unsigned char *data;
    size_t len;
    dlx89_program *p;
    dlx89_error e;
    dlx89_status st;

    if (argc != 3)
    {
        return 2;
    }
    data = read_file(argv[2], &len);
    if (data == NULL)
    {
        return 2;
    }
    p = NULL;
    e.status = DLX89_OK;
    st = dlx89_parse(&p, data, len, NULL, &e);
    if (st != DLX89_OK)
    {
        printf("%s\n", dlx89_status_name(st));
        free(data);
        return 0;
    }
    if (strcmp(argv[1], "parse") == 0)
    {
        printf("OK\n");
    }
    else
    {
        dlx89_sink sink;

        sink.write = sink_write;
        sink.ctx = stdout;
        st = dlx89_write(p, &sink, NULL);
        if (st != DLX89_OK)
        {
            printf("!\n");
        }
    }
    dlx89_program_destroy(p);
    free(data);
    return 0;
}
