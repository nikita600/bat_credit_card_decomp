/* PC backend: reads a game file and applies a data table to it. */
#include <stdio.h>
#include <stdlib.h>
#include "data_init.h"

int DataInit_Load(const char *path, const DataInit *table, int count, int *skipped)
{
    FILE *f = fopen(path, "rb");
    u8 *buf;
    long len;
    int n;

    if (f == NULL) {
        return -1;
    }
    fseek(f, 0, SEEK_END);
    len = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = (u8 *)malloc((size_t)len);
    if (buf == NULL || fread(buf, 1, (size_t)len, f) != (size_t)len) {
        fclose(f);
        free(buf);
        return -1;
    }
    fclose(f);
    n = DataInit_Apply(buf, (u32)len, table, count, skipped);
    free(buf);
    return n;
}
