#ifndef SDG8_CODEGEN_H
#define SDG8_CODEGEN_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Placeholder for higher-level IR to SDG8 assembly/bytecode in future extensions.
// For now, we only expose a convenience function to assemble from in-memory text.
int sdg8_assemble_text(const char *text, uint8_t **out, size_t *out_len, char *err, size_t errcap);

#ifdef __cplusplus
}
#endif

#endif // SDG8_CODEGEN_H
