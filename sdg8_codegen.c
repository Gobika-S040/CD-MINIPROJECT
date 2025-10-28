#include "sdg8_codegen.h"
#include "sdg8_asm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int sdg8_assemble_text(const char *text, uint8_t **out, size_t *out_len, char *err, size_t errcap) {
    // Write text to a temporary file and reuse sdg8_assemble_file for simplicity.
    // This keeps the public surface stable if we add a memory-based assembler later.
    char tmpPath[L_tmpnam];
    if (!tmpnam(tmpPath)) {
        if (err && errcap) snprintf(err, errcap, "tmpnam failed");
        return -1;
    }
    FILE *f = fopen(tmpPath, "wb");
    if (!f) {
        if (err && errcap) snprintf(err, errcap, "failed to open temp file");
        return -1;
    }
    fwrite(text, 1, strlen(text), f);
    fclose(f);

    int rc = sdg8_assemble_file(tmpPath, out, out_len, err, errcap);
    remove(tmpPath);
    return rc;
}
