#ifndef SDG8_ASM_H
#define SDG8_ASM_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SDG8_OP_PUSHI8  = 0x01,
    SDG8_OP_PUSHI16 = 0x02,
    SDG8_OP_POP     = 0x03,
    SDG8_OP_DUP     = 0x04,

    SDG8_OP_ADD     = 0x10,
    SDG8_OP_SUB     = 0x11,
    SDG8_OP_MUL     = 0x12,
    SDG8_OP_DIV     = 0x13,
    SDG8_OP_NEG     = 0x14,

    SDG8_OP_CMP     = 0x20,

    SDG8_OP_JMP     = 0x30, // rel16
    SDG8_OP_JZ      = 0x31, // rel16
    SDG8_OP_JNZ     = 0x32, // rel16

    SDG8_OP_CALL    = 0x40, // rel16
    SDG8_OP_RET     = 0x41,

    SDG8_OP_LOAD    = 0x50,
    SDG8_OP_STORE   = 0x51,

    SDG8_OP_HALT    = 0xFF
} sdg8_opcode_t;

// Assembles a source file with SDG8 assembly into a freshly allocated buffer.
// Returns 0 on success. On success, *out points to malloc'd memory that the caller must free.
int sdg8_assemble_file(const char *path, uint8_t **out, size_t *out_len, char *err, size_t errcap);

#ifdef __cplusplus
}
#endif

#endif // SDG8_ASM_H
