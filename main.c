#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sdg8_asm.h"

static void usage(const char *prog) {
    fprintf(stderr, "Usage: %s <input.s> -o <output.bin>\n", prog);
}

int main(int argc, char **argv) {
    const char *in_path = NULL;
    const char *out_path = NULL;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            out_path = argv[++i];
        } else if (!in_path) {
            in_path = argv[i];
        } else {
            usage(argv[0]);
            return 1;
        }
    }

    if (!in_path || !out_path) {
        usage(argv[0]);
        return 1;
    }

    unsigned char *buf = NULL;
    size_t len = 0;
    char err[512] = {0};
    int rc = sdg8_assemble_file(in_path, &buf, &len, err, sizeof(err));
    if (rc != 0) {
        fprintf(stderr, "Assemble error: %s\n", err[0] ? err : "unknown error");
        return 2;
    }

    FILE *f = fopen(out_path, "wb");
    if (!f) {
        perror("fopen");
        free(buf);
        return 3;
    }
    if (fwrite(buf, 1, len, f) != len) {
        perror("fwrite");
        fclose(f);
        free(buf);
        return 4;
    }
    fclose(f);
    free(buf);

    printf("Wrote %zu bytes to %s\n", len, out_path);
    return 0;
}
