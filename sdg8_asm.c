#include "sdg8_asm.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef struct { unsigned char *data; size_t len; size_t cap; } buf_t;
static void buf_init(buf_t *b) { b->data = NULL; b->len = 0; b->cap = 0; }
static int buf_reserve(buf_t *b, size_t need) {
    if (need <= b->cap) return 0;
    size_t ncap = b->cap ? b->cap * 2 : 64;
    while (ncap < need) ncap *= 2;
    unsigned char *nd = (unsigned char*)realloc(b->data, ncap);
    if (!nd) return -1;
    b->data = nd; b->cap = ncap; return 0;
}
static int buf_put8(buf_t *b, unsigned char v) { if (buf_reserve(b, b->len+1)) return -1; b->data[b->len++] = v; return 0; }
static int buf_put16le_at(buf_t *b, size_t pos, unsigned short v) { if (pos+2 > b->len) return -1; b->data[pos] = (unsigned char)(v & 0xFF); b->data[pos+1] = (unsigned char)((v >> 8) & 0xFF); return 0; }
static int buf_put16le(buf_t *b, unsigned short v) { if (buf_reserve(b, b->len+2)) return -1; b->data[b->len++] = (unsigned char)(v & 0xFF); b->data[b->len++] = (unsigned char)((v >> 8) & 0xFF); return 0; }

// Symbol table entry
typedef struct { char *name; size_t offset; } sym_t;
// Fixup entry: position of rel16 to patch and target label name
typedef struct { size_t pos; char *name; } fixup_t;

typedef struct { sym_t *items; size_t len; size_t cap; } vec_sym_t;
typedef struct { fixup_t *items; size_t len; size_t cap; } vec_fix_t;

static void vec_sym_init(vec_sym_t *v){ v->items=NULL; v->len=0; v->cap=0; }
static void vec_fix_init(vec_fix_t *v){ v->items=NULL; v->len=0; v->cap=0; }
static int vec_sym_push(vec_sym_t *v, const char *name, size_t off){
    if (v->len == v->cap){ size_t nc = v->cap? v->cap*2:16; sym_t *ni = (sym_t*)realloc(v->items, nc*sizeof(sym_t)); if(!ni) return -1; v->items=ni; v->cap=nc; }
    v->items[v->len].name = _strdup(name);
    v->items[v->len].offset = off;
    v->len++;
    return 0;
}
static int vec_fix_push(vec_fix_t *v, size_t pos, const char *name){
    if (v->len == v->cap){ size_t nc = v->cap? v->cap*2:16; fixup_t *ni = (fixup_t*)realloc(v->items, nc*sizeof(fixup_t)); if(!ni) return -1; v->items=ni; v->cap=nc; }
    v->items[v->len].pos = pos;
    v->items[v->len].name = _strdup(name);
    v->len++;
    return 0;
}
static void vec_sym_free(vec_sym_t *v){ for(size_t i=0;i<v->len;i++) free(v->items[i].name); free(v->items);} 
static void vec_fix_free(vec_fix_t *v){ for(size_t i=0;i<v->len;i++) free(v->items[i].name); free(v->items);} 

static const sym_t* sym_find(const vec_sym_t *v, const char *name){
    for(size_t i=0;i<v->len;i++) if (strcmp(v->items[i].name, name)==0) return &v->items[i];
    return NULL;
}

static char *ltrim(char *s){ while(*s && isspace((unsigned char)*s)) s++; return s; }
static void rtrim_inplace(char *s){ size_t n = strlen(s); while(n>0 && isspace((unsigned char)s[n-1])) n--; s[n]='\0'; }
static void strip_comment(char *s){ for(size_t i=0;s[i];++i){ if (s[i]==';' || s[i]=='#'){ s[i]='\0'; break; } } }

static int parse_int(const char *t, int *out){
    if (!t||!*t) return -1;
    char *end=NULL; long v=0;
    if (t[0]=='0' && (t[1]=='x'||t[1]=='X')) v = strtol(t, &end, 16);
    else v = strtol(t, &end, 10);
    if (*end!='\0') return -1;
    *out = (int)v; return 0;
}

static int emit_push(buf_t *b, int imm){
    if (imm >= -128 && imm <= 127){
        if (buf_put8(b, SDG8_OP_PUSHI8)) return -1;
        if (buf_put8(b, (unsigned char)(imm & 0xFF))) return -1;
    } else {
        if (buf_put8(b, SDG8_OP_PUSHI16)) return -1;
        if (buf_put16le(b, (unsigned short)imm)) return -1;
    }
    return 0;
}

static int emit_op(buf_t *b, unsigned char op){ return buf_put8(b, op); }

static int assemble_line_first_pass(const char *line, size_t *pc, vec_sym_t *syms){
    // Handle label: "name:" at start
    const char *p = line;
    while (*p && isspace((unsigned char)*p)) p++;
    const char *q = p;
    while (*q && (isalnum((unsigned char)*q) || *q=='_' )) q++;
    if (*q==':' && q>p){
        char name[128]; size_t n = (size_t)(q-p); if (n>=sizeof(name)) return -1; memcpy(name, p, n); name[n]='\0';
        if (vec_sym_push(syms, name, *pc)) return -1;
        p = q+1;
    }
    while (*p && isspace((unsigned char)*p)) p++;
    if (!*p) return 0; // empty or label-only

    // Rough size estimation by opcode
    char op[16]={0};
    sscanf(p, "%15s", op);
    if (_stricmp(op, "PUSH") == 0){
        int imm=0; // size varies 2 or 3 bytes total
        // We don't parse imm here; conservatively assume 3 bytes
        *pc += 3;
    } else if (_stricmp(op, "JMP")==0 || _stricmp(op, "JZ")==0 || _stricmp(op, "JNZ")==0 || _stricmp(op, "CALL")==0){
        *pc += 3; // opcode + rel16
    } else if (_stricmp(op, "POP")==0 || _stricmp(op, "DUP")==0 || _stricmp(op, "ADD")==0 || _stricmp(op, "SUB")==0 ||
               _stricmp(op, "MUL")==0 || _stricmp(op, "DIV")==0 || _stricmp(op, "NEG")==0 || _stricmp(op, "CMP")==0 ||
               _stricmp(op, "RET")==0 || _stricmp(op, "LOAD")==0 || _stricmp(op, "STORE")==0 || _stricmp(op, "HALT")==0){
        *pc += 1;
    } else {
        return -1;
    }
    return 0;
}

static int assemble_line_second_pass(char *line, buf_t *out, size_t base_pc, vec_fix_t *fixups){
    strip_comment(line);
    char *p = ltrim(line);
    // Label at start
    char *colon = strchr(p, ':');
    if (colon){
        // Terminate label and move p forward
        p = ltrim(colon+1);
    }
    if (!*p) return 0; // empty

    char op[16]={0};
    if (sscanf(p, "%15s", op) != 1) return 0;
    char *args = p + strlen(op);
    while (*args && isspace((unsigned char)*args)) args++;

    if (_stricmp(op, "PUSH")==0){
        char immstr[64]={0};
        if (sscanf(args, "%63s", immstr) != 1) return -1;
        int imm=0;
        if (parse_int(immstr, &imm)!=0) return -1;
        return emit_push(out, imm);
    }
    if (_stricmp(op, "POP")==0) return emit_op(out, SDG8_OP_POP);
    if (_stricmp(op, "DUP")==0) return emit_op(out, SDG8_OP_DUP);
    if (_stricmp(op, "ADD")==0) return emit_op(out, SDG8_OP_ADD);
    if (_stricmp(op, "SUB")==0) return emit_op(out, SDG8_OP_SUB);
    if (_stricmp(op, "MUL")==0) return emit_op(out, SDG8_OP_MUL);
    if (_stricmp(op, "DIV")==0) return emit_op(out, SDG8_OP_DIV);
    if (_stricmp(op, "NEG")==0) return emit_op(out, SDG8_OP_NEG);
    if (_stricmp(op, "CMP")==0) return emit_op(out, SDG8_OP_CMP);
    if (_stricmp(op, "RET")==0) return emit_op(out, SDG8_OP_RET);
    if (_stricmp(op, "LOAD")==0) return emit_op(out, SDG8_OP_LOAD);
    if (_stricmp(op, "STORE")==0) return emit_op(out, SDG8_OP_STORE);
    if (_stricmp(op, "HALT")==0) return emit_op(out, SDG8_OP_HALT);

    if (_stricmp(op, "JMP")==0 || _stricmp(op, "JZ")==0 || _stricmp(op, "JNZ")==0 || _stricmp(op, "CALL")==0){
        unsigned char opc = SDG8_OP_JMP;
        if (_stricmp(op, "JZ")==0) opc = SDG8_OP_JZ;
        else if (_stricmp(op, "JNZ")==0) opc = SDG8_OP_JNZ;
        else if (_stricmp(op, "CALL")==0) opc = SDG8_OP_CALL;
        if (emit_op(out, opc)) return -1;
        // record fixup position for rel16
        size_t rel_pos = out->len; // where rel16 starts
        if (buf_put16le(out, 0)) return -1; // placeholder
        char label[128]={0};
        if (sscanf(args, "%127s", label) != 1) return -1;
        if (vec_fix_push(fixups, rel_pos, label)) return -1;
        return 0;
    }

    return -1;
}

int sdg8_assemble_file(const char *path, uint8_t **out_buf, size_t *out_len, char *err, size_t errcap){
    FILE *f = fopen(path, "rb");
    if (!f){ if(err&&errcap) snprintf(err, errcap, "failed to open %s", path); return -1; }

    // Read entire file
    fseek(f, 0, SEEK_END);
    long flen = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *src = (char*)malloc((size_t)flen + 1);
    if (!src){ fclose(f); if(err&&errcap) snprintf(err, errcap, "oom"); return -1; }
    fread(src, 1, (size_t)flen, f);
    src[flen] = '\0';
    fclose(f);

    // First pass: collect labels and size
    vec_sym_t syms; vec_fix_t fix; vec_sym_init(&syms); vec_fix_init(&fix);
    size_t pc = 0;
    char *text = _strdup(src);
    char *saveptr = NULL;
    for (char *line = strtok_s(text, "\r\n", &saveptr); line; line = strtok_s(NULL, "\r\n", &saveptr)){
        strip_comment(line); rtrim_inplace(line);
        char *lt = ltrim(line); if (!*lt) continue;
        if (assemble_line_first_pass(lt, &pc, &syms) != 0){ if(err&&errcap) snprintf(err, errcap, "syntax error (first pass): %s", lt); free(text); free(src); vec_sym_free(&syms); vec_fix_free(&fix); return -1; }
    }
    free(text);

    // Second pass: emit
    buf_t buf; buf_init(&buf);
    text = _strdup(src);
    saveptr = NULL; pc = 0;
    for (char *line = strtok_s(text, "\r\n", &saveptr); line; line = strtok_s(NULL, "\r\n", &saveptr)){
        char *orig = line;
        strip_comment(line); rtrim_inplace(line);
        char *lt = ltrim(line); if (!*lt) continue;
        size_t before = buf.len;
        if (assemble_line_second_pass(lt, &buf, pc, &fix) != 0){ if(err&&errcap) snprintf(err, errcap, "syntax error: %s", orig); free(text); free(src); vec_sym_free(&syms); vec_fix_free(&fix); free(buf.data); return -1; }
        pc += (buf.len - before);
    }

    // Patch fixups (relative 16-bit from next instr)
    for (size_t i=0;i<fix.len;i++){
        const sym_t *s = sym_find(&syms, fix.items[i].name);
        if (!s){ if(err&&errcap) snprintf(err, errcap, "undefined label: %s", fix.items[i].name); free(text); free(src); vec_sym_free(&syms); vec_fix_free(&fix); free(buf.data); return -1; }
        size_t pos = fix.items[i].pos; // where rel16 is located
        // target offset relative to next byte after rel16
        int rel = (int)s->offset - (int)(pos + 2);
        buf_put16le_at(&buf, pos, (unsigned short)rel);
    }

    free(text); free(src); vec_sym_free(&syms); vec_fix_free(&fix);

    *out_buf = buf.data; *out_len = buf.len; return 0;
}
