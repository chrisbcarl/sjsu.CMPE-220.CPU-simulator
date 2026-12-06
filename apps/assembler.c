/*
 * 2026-12-05 - Sriharsha Edukulla - .isa to text .bin converter (#62)
 * Based on Mark Haiko's two-pass assembler in src/main.c.
 */
#include <errno.h>
#include <stdlib.h>

#include "core.h"
#include "isa.h"
#include "text_io.h"

#define LABEL_LEN 64
typedef struct {
    char name[LABEL_LEN];
    uint32_t address;
} label;

static label labels[RAMSIZE];
static size_t label_count;

static void skip_space(char** cursor) {
    while (isspace((unsigned char)**cursor)) (*cursor)++;
}

static int punctuation(char** cursor, char expected) {
    skip_space(cursor);
    if (**cursor != expected) return 1;
    (*cursor)++;
    return 0;
}

static int register_value(char** cursor, uint8_t* value) {
    skip_space(cursor);
    char* text = *cursor;
    if (toupper((unsigned char)*text++) != 'R' || !isdigit((unsigned char)*text)) return 1;
    char* end;
    errno = 0;
    unsigned long number = strtoul(text, &end, 10);
    if (errno || number >= ISA_NUM_GPRS) return 1;
    *value = (uint8_t)number;
    *cursor = end;
    return 0;
}

static int number_value(char** cursor, long long minimum, long long maximum, uint32_t* value) {
    skip_space(cursor);
    char* text = *cursor;
    char* end = text;
    long long number;
    if (isalpha((unsigned char)*text) || *text == '_') {
        while (isalnum((unsigned char)*end) || *end == '_') end++;
        size_t i;
        for (i = 0; i < label_count; i++) {
            if (strlen(labels[i].name) == (size_t)(end - text) &&
                strncmp(labels[i].name, text, (size_t)(end - text)) == 0) break;
        }
        if (i == label_count) return 1;
        number = labels[i].address;
    } else {
        errno = 0;
        number = strtoll(text, &end, 0);
        if (errno || end == text) return 1;
    }
    if (number < minimum || number > maximum) return 1;
    *cursor = end;
    *value = (uint32_t)number;
    return 0;
}

static int assemble(char* text, uint32_t* word) {
    char* cursor = text;
    while (*cursor && !isspace((unsigned char)*cursor)) {
        *cursor = (char)toupper((unsigned char)*cursor);
        cursor++;
    }
    if (*cursor) *cursor++ = '\0';
    unsigned op;
    for (op = 0; op < OPCODES; op++) {
        if (ISA_TABLE[op].valid && strcmp(text, ISA_TABLE[op].mnemonic) == 0) break;
    }
    if (op == OPCODES) return 1;

    isa_instruction instruction = {0};
    instruction.op = (isa_opcode)op;
    isa_format format = ISA_TABLE[op].fmt;
    uint32_t immediate = 0;
    if (format == FMT_R) {
        if (register_value(&cursor, &instruction.rd)) return 1;
        if (ISA_OP_OPS(op) >= 2 &&
            (punctuation(&cursor, ',') || register_value(&cursor, &instruction.rs1))) return 1;
        if (ISA_OP_OPS(op) == 3 &&
            (punctuation(&cursor, ',') || register_value(&cursor, &instruction.rs2))) return 1;
    } else if (format == FMT_J) {
        if (number_value(&cursor, 0, ISA_ADDR_MASK, &instruction.addr)) return 1;
    } else if (format == FMT_I) {
        if (op == OP_STORE) {
            if (number_value(&cursor, 0, ISA_IMM_MASK, &immediate) ||
                punctuation(&cursor, '(') || register_value(&cursor, &instruction.rd) ||
                punctuation(&cursor, ')') || punctuation(&cursor, ',') ||
                register_value(&cursor, &instruction.rs1)) return 1;
        } else {
            if (register_value(&cursor, &instruction.rd) || punctuation(&cursor, ',')) return 1;
            if (op == OP_LOAD) {
                if (number_value(&cursor, 0, ISA_IMM_MASK, &immediate) ||
                    punctuation(&cursor, '(') || register_value(&cursor, &instruction.rs1) ||
                    punctuation(&cursor, ')')) return 1;
            } else if (op == OP_LI || op == OP_LUI) {
                if (number_value(&cursor, 0, ISA_IMM_MASK, &immediate)) return 1;
            } else {
                if (register_value(&cursor, &instruction.rs1) || punctuation(&cursor, ',') ||
                    number_value(&cursor, op == OP_ADDI ? -32768 : 0,
                                 op == OP_ADDI ? 32767 : (long long)ISA_IMM_MASK, &immediate)) return 1;
            }
        }
        /* Keep negative ADDI values signed without relying on an unsigned-to-signed cast. */
        instruction.imm = (int32_t)(immediate & ISA_IMM_MASK);
        if (ISA_TABLE[op].imm_signed && (immediate & 0x8000u)) instruction.imm -= 0x10000;
    }
    skip_space(&cursor);
    if (*cursor) return 1;
    *word = isa_encode(&instruction);
    return 0;
}

static int valid_label(const char* name) {
    if (!isalpha((unsigned char)*name) && *name != '_') return 0;
    for (const char* p = name + 1; *p; p++) {
        if (!isalnum((unsigned char)*p) && *p != '_') return 0;
    }
    return strlen(name) < LABEL_LEN;
}

static int convert(FILE* input, FILE* output, const char* path) {
    label_count = 0;
    for (int pass = 1; pass <= 2; pass++) {
        rewind(input);
        uint32_t address = 0;
        unsigned line_number = 0;
        char line[TOOL_LINE_LEN];
        int status;
        while ((status = read_line(input, line)) > 0) {
            line_number++;
            char* comment = strchr(line, ';');
            if (comment) *comment++ = '\0';
            char* code = trim(line);
            char* colon = strchr(code, ':');
            if (colon) {
                *colon = '\0';
                char* name = trim(code);
                if (!valid_label(name)) {
                    fprintf(stderr, "%s:%u: invalid label\n", path, line_number);
                    return 1;
                }
                if (pass == 1) {
                    for (size_t i = 0; i < label_count; i++) {
                        if (strcmp(labels[i].name, name) == 0) {
                            fprintf(stderr, "%s:%u: duplicate label '%s'\n", path, line_number, name);
                            return 1;
                        }
                    }
                    if (label_count == RAMSIZE) {
                        fprintf(stderr, "%s:%u: too many labels\n", path, line_number);
                        return 1;
                    }
                    strcpy(labels[label_count].name, name);
                    labels[label_count++].address = address;
                } else {
                    fprintf(output, "; %s:\n", name);
                }
                code = trim(colon + 1);
            }
            if (*code) {
                if (address == RAMSIZE) {
                    fprintf(stderr, "%s:%u: program exceeds RAMSIZE (%u words)\n", path, line_number, (unsigned)RAMSIZE);
                    return 1;
                }
                if (pass == 2) {
                    uint32_t word;
                    if (assemble(code, &word)) {
                        fprintf(stderr, "%s:%u: unknown instruction, label, or invalid operands\n", path, line_number);
                        return 1;
                    }
                    for (int bit = 31; bit >= 0; bit--) fputc('0' + ((word >> bit) & 1u), output);
                    if (comment) fputc(' ', output);
                }
                address++;
            }
            if (pass == 2) {
                if (comment) fprintf(output, ";%s", trim(comment));
                fputc('\n', output);
            }
        }
        if (status < 0) {
            fprintf(stderr, "%s:%u: read error or line exceeds %d bytes\n", path, line_number + 1, TOOL_LINE_LEN - 1);
            return 1;
        }
    }
    return 0;
}

int main(int argc, char** argv) {
    return text_tool_main(argc, argv, convert);
}
