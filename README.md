# SDG8 Code Generator (C)

A minimal assembler/code generator for a stack-based VM named SDG8. It assembles a tiny assembly language into SDG8 bytecode.

## Build

- Requirements: CMake (>=3.16), a C compiler (MSVC/Clang/GCC)
- Steps:
  - mkdir build && cd build
  - cmake ..
  - cmake --build . --config Release

## Usage

```
# Assemble input to binary
sdg8c path/to/input.s -o output.bin
```

Example:
```
sdg8c tests/sample.s -o sample.bin
```

## Assembly Syntax

- Instructions (case-insensitive):
  - PUSH <imm> (auto-selects 8/16-bit immediates)
  - POP, DUP
  - ADD, SUB, MUL, DIV, NEG
  - CMP
  - JMP <label>
  - JZ <label>
  - JNZ <label>
  - CALL <label>
  - RET
  - LOAD, STORE
  - HALT
- Labels: `name:` at the start of a line
- Comments: start with `;` or `#`

Branches and CALL use 16-bit little-endian relative offsets from the next instruction.

## Notes

- The ISA/opcode map is a starting point. If you have the official SDG8 spec, share it and we can align encodings.
- `sdg8_assemble_text` exposes a simple in-memory assembly API for embedding.
