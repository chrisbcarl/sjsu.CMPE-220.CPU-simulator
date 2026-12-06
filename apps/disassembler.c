/* 2026-12-05 - Sriharsha Edukulla - text .bin to .isa converter (#62) */
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

#include "isa.h"
#include "text_io.h"

static int convert(FILE* input, FILE* output, const char* path) {
    char line[TOOL_LINE_LEN];
    unsigned line_number = 0;
    uint32_t address = 0;
    int status;
    while ((status = read_line(input, line)) > 0) {
        line_number++;
        char* comment = strchr(line, ';');
        if (comment) *comment++ = '\0';
        char* code = trim(line);
        size_t length = strlen(code);
        if (length && (code[length - 1] == ':' || strncmp(code, "0x", 2) == 0)) {
            /* fibonacci.bin has decimal labels like 7: and a hex starting address. */
            char* end;
            errno = 0;
            unsigned long marker = strtoul(code, &end, strncmp(code, "0x", 2) == 0 ? 16 : 10);
            if (*end == ':') end++;
            if (errno || end == code || *end || marker != address) {
                fprintf(stderr, "%s:%u: address marker does not match word %u\n", path, line_number, address);
                return 1;
            }
            fprintf(output, "; %s", code);
            if (comment) fprintf(output, " ;%s", trim(comment));
            fputc('\n', output);
            continue;
        }
        if (*code) {
            uint32_t word = 0;
            unsigned bits = 0;
            for (char* p = code; *p; p++) {
                if (isspace((unsigned char)*p)) continue;
                if ((*p != '0' && *p != '1') || bits == 32) {
                    fprintf(stderr, "%s:%u: expected a 32-bit binary word\n", path, line_number);
                    return 1;
                }
                word = (word << 1) | (uint32_t)(*p - '0');
                bits++;
            }
            if (bits != 32 || !ISA_TABLE[word >> ISA_OPCODE_SHIFT].valid) {
                fprintf(stderr, "%s:%u: incomplete word or unsupported opcode\n", path, line_number);
                return 1;
            }
            char assembly[128];
            isa_disassemble_2(word, assembly, sizeof(assembly));
            fputs(assembly, output);
            if (comment) fputc(' ', output);
            address++;
        }
        if (comment) fprintf(output, ";%s", trim(comment));
        fputc('\n', output);
    }
    if (status < 0) {
        fprintf(stderr, "%s:%u: read error or line exceeds %d bytes\n", path, line_number + 1, TOOL_LINE_LEN - 1);
        return 1;
    }
    return 0;
}

int main(int argc, char** argv) {
    return text_tool_main(argc, argv, convert);
}
