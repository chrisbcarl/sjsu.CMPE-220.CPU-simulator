/*
make -f CMPE-220/assignments/project/Makefile

2026-12-05 - Chris Carl - main.c - CLI: added --addresses, --clocks, silent
2026-12-04 - Mark Haiko - main.c - CLI: ./bin/main -f example.isa assembles, runs and core dumps a program
2026-12-04 - Harsha Krishnaswamy - .bin loading
2026-11-22 - Chris Carl - main.c - main runs mainloop of cpu cycle, incrementing every time
2026-10-14 18:51 - Chris Carl - main.c - added test_bench_cpu_simple, worked without compilation or runtime errors first try, kinda strange that it didn't have anything.

```bash
gcc -g \
    -I./src/bench -I./src/cpu -I./src/ip -I./src/logic -I./src/meta -I./src/utilities \
    ./src/cpu/core.c ./src/cpu/isa.c ./src/ip/alu.c ./src/ip/memory.c \
    ./src/ip/registers.c ./src/logic/arithmetic.c ./src/logic/gates.c \
    ./src/logic/logic.c ./src/meta/errors.c ./src/meta/logging.c ./src/utilities/common.c \
    ./src/main.c \
    -fdiagnostics-color=always -g -o \
    ./bin/main && ./bin/main
*/

// stdlib
#include <ctype.h>
#include <getopt.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// project
#include "common.h"
#include "core.h"
#include "isa.h"

#define LINE_LEN 256
#define MAX_LABELS 256

bool SILENT = false;
bool DUMP_FINAL_CLOCK = true;
bool DUMP_EVERY_CLOCK = false;
bool BREAK_ON_HALT = true;
uint32_t CLOCKS = RAMSIZE;
uint32_t ADDRESSES_IN_DUMP = 5;

const char* PROG = "main";
const char* USAGE =
    "\
usage: main [-h] -i ISA_PATH -b BIN_PATH [-c CLOCKS] [-a ADDRESSES] [-d] [-s]\n\
\n\
    How to use main\n\
\n\
Examples:\n\
    $ main                                                # sample program\n\
    $ main -i ./test/recursive/recursive.isa              # custom ISA program\n\
    $ main -b ./test/exponentiation/exponential-5.bin     # custom binary program\n\
    $ main -d -b test/fibonacci/fibonacci.bin             # core dump every clock\n\
    $ main -d -a 1 -c 10 -i test/fibonacci/fibonacci.isa  # 10 clocks, 1 address around PC, SP dumped every clock\n\
\n\
options:\n\
  -h, --help            show this help message and exit\n\
\n\
required:\n\
  -i ISA_PATH, --isa-path ISA_PATH\n\
                        .isa file to simulate (default: None)\n\
  -b BIN_PATH, --bin-path BIN_PATH\n\
                        .bin file to simulate (default: None)\n\
\n\
optional:\n\
  -c CLOCKS, --clocks CLOCKS\n\
                        how many clocks do you want to run? (default: 1024)\n\
  -a ADDRESSES, --addresses ADDRESSES\n\
                        how many addresses ~PC and 3/2*addresses ~SP? (default: 5)\n\
  -d, --dump-core       print core dump every clock (default: False)\n\
  -s, --silent          suppress all core dumps, useful for CLI automation (default: False)\n\
";

typedef struct label {
    char name[LINE_LEN];  // for loop
    uint32_t addr;        // next addy
} label;

int parse_value(const char* token, label* labels, int label_count, long* value) {
    /**
     * @authors Mark Haiko
     *
     * Turn a register, number or label into a value
     *
     * @param token
     * @param labels
     * @param label_count
     * @param value
     * @return int - 0 on success, 1 if it's none of those
     */
    char* end = NULL;
    if (toupper((unsigned char)token[0]) == 'R' && isdigit((unsigned char)token[1])) {
        *value = strtol(token + 1, &end, 10);
        return *end != '\0' || *value >= ISA_NUM_GPRS;
    }
    *value = strtol(token, &end, 0);  // base 1, with 10, 0x10 and 010 all working
    if (end != token && *end == '\0') return 0;
    for (int i = 0; i < label_count; i++) {
        if (strcmp(labels[i].name, token) == 0) {
            *value = labels[i].addr;
            return 0;
        }
    }
    return 1;
}

int assemble(char* text, uint32_t* word, label* labels, int label_count) {
    /**
     * @authors Mark Haiko
     *
     * Assemble: ASM string to number, the reverse of isa_disassemble_2
     *
     * @param text - char* - one instruction, gets modified
     * @param word
     * @param labels
     * @param label_count
     * @return int - 0 on success, 1 if it's not a valid instruction
     */

    // load r15, 69(r13) turns into "load" "r15" "69" "r13", same order as isa_operands

    for (char* c = text; *c != '\0'; c++) {
        if (*c == ',' || *c == '(' || *c == ')') *c = ' ';
    }
    char* tokens[5];
    int count = 0;
    for (char* t = strtok(text, " \t\r\n"); t != NULL; t = strtok(NULL, " \t\r\n")) {
        if (count == 5) return 1;
        tokens[count++] = t;
    }
    if (count == 0) return 1;
    for (char* c = tokens[0]; *c != '\0'; c++) *c = (char)toupper((unsigned char)*c);  // mnemonics don't care about case, labels do

    // mnemonic into opcode, anything valid in ISA_TABLE plus the jumps, since jump_decode runs them, because I did it that way and it works

    int op = -1;
    isa_format fmt = FMT_NONE;
    for (int i = 0; i < OPCODES && op == -1; i++) {
        if (ISA_TABLE[i].valid && strcmp(ISA_TABLE[i].mnemonic, tokens[0]) == 0) {
            op = i;
            fmt = ISA_TABLE[i].fmt;
        }
    }
    if (strcmp(tokens[0], "RET") == 0) {
        op = OP_RET;
        fmt = FMT_NONE;
    }
    if (strcmp(tokens[0], "JUMP") == 0) {
        op = OP_JUMP;
        fmt = FMT_J;
    }
    if (strcmp(tokens[0], "JR") == 0) {
        op = OP_JR;
        fmt = FMT_R;
    }
    if (strcmp(tokens[0], "CALL") == 0) {
        op = OP_CALL;
        fmt = FMT_J;
    }
    if (op == -1) return 1;

    // operands, same order as isa_operands
    long v[3] = {0, 0, 0};
    int expected = 0;
    if (fmt == FMT_R)
        expected = ISA_OP_OPS(op);
    else if (fmt == FMT_I)
        expected = (op == OP_LI || op == OP_LUI) ? 2 : 3;
    else if (fmt == FMT_J)
        expected = 1;
    if (count - 1 != expected) return 1;
    for (int i = 0; i < expected; i++) {
        if (parse_value(tokens[i + 1], labels, label_count, &v[i])) return 1;
    }

    *word = (uint32_t)op << ISA_OPCODE_SHIFT;
    if (fmt == FMT_R) {
        *word |= (uint32_t)v[0] << ISA_RD_SHIFT | (uint32_t)v[1] << ISA_RS1_SHIFT | (uint32_t)v[2] << ISA_RS2_SHIFT;
    } else if (fmt == FMT_I) {
        long rd = v[0], rs1 = v[1], imm = v[2];
        if (op == OP_LI || op == OP_LUI) {
            rs1 = 0;
            imm = v[1];
        }  // "R, imm"
        else if (op == OP_LOAD) {
            imm = v[1];
            rs1 = v[2];
        }  // "R, imm(R)"
        else if (op == OP_STORE) {
            imm = v[0];
            rd = v[1];
            rs1 = v[2];
        }  // "imm(R), R"
        if (rd >= ISA_NUM_GPRS || rs1 >= ISA_NUM_GPRS || imm < -32768 || imm > (long)ISA_IMM_MASK) return 1;
        *word |= (uint32_t)rd << ISA_RD_SHIFT | (uint32_t)rs1 << ISA_RS1_SHIFT | ((uint32_t)imm & ISA_IMM_MASK);
    } else if (fmt == FMT_J) {
        if (v[0] < 0 || v[0] > (long)ISA_ADDR_MASK) return 1;
        *word |= (uint32_t)v[0];
    }
    return 0;
}

int load_isa_file(const char* path) {
    /**
     * @authors Mark Haiko
     *
     * Assemble a .isa file into RAM starting at address 0x0. ; starts a comment, "name:" is a label
     * pass 1 finds the labels, pass 2 assembles each instruction
     * must have run core_setup() first
     *
     * @param path - const char* - the .isa file
     * @return int - EXIT_SUCCESS or EXIT_FAILURE
     */

    FILE* file = fopen(path, "r");
    if (file == NULL) {
        fprintf(stderr, "ERROR: can't open '%s'!\n", path);
        return EXIT_FAILURE;
    }

    char line[LINE_LEN];
    label labels[MAX_LABELS];
    int label_count = 0;
    int errors = 0;
    for (int pass = 1; pass <= 2; pass++) {
        rewind(file);
        uint32_t addr = 0;
        int line_number = 0;
        while (fgets(line, sizeof(line), file) != NULL) {
            line_number += 1;
            char* code = line;
            char* comment = strchr(code, ';');
            if (comment != NULL) *comment = '\0';
            char* colon = strchr(code, ':');
            if (colon != NULL) {
                *colon = '\0';
                if (pass == 1 && label_count < MAX_LABELS && sscanf(code, " %255s", labels[label_count].name) == 1) {
                    labels[label_count].addr = addr;
                    label_count += 1;
                }
                code = colon + 1;
            }
            while (isspace((unsigned char)*code)) code++;
            code[strcspn(code, "\r\n")] = '\0';
            for (size_t n = strlen(code); n > 0 && isspace((unsigned char)code[n - 1]); n--) code[n - 1] = '\0';
            if (*code == '\0') continue;

            if (pass == 2) {
                char text[LINE_LEN];
                strcpy(text, code);  // assemble chops up code, keep a copy for the error message
                if (addr >= RAMSIZE || assemble(code, &RAM[addr], labels, label_count)) {
                    fprintf(stderr, "ERROR: %s line %d: '%s' is not a valid instruction!\n", path, line_number, text);
                    errors += 1;
                }
            }
            addr += 1;
        }
    }
    fclose(file);
    return errors == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

static int parse_bin_line(const char* line, uint32_t* word) {
    /**
     * @authors Harsha Krishnaswamy
     *
     * Return 1 for an instruction, 0 for a blank or comment line, and -1 for invalid input.
     */
    uint32_t value = 0;
    unsigned int bits = 0;

    for (size_t i = 0; line[i] != '\0' && line[i] != ';'; i++) {
        char ch = line[i];

        if (isspace((unsigned char)ch)) continue;
        if ((ch != '0' && ch != '1') || bits == 32) return -1;

        value = (value << 1) | (uint32_t)(ch - '0');
        bits++;
    }

    if (bits == 0) return 0;
    if (bits != 32) return -1;

    *word = value;
    return 1;
}

static int load_bin_file(const char* path) {
    /**
     * @authors Harsha Krishnaswamy
     *
     * Load a text .bin program into RAM starting at address 0. core_setup() must be called first.
     *
     * @param path - const char* - the .bin file
     * @return int - EXIT_SUCCESS or EXIT_FAILURE
     */

    FILE* file = fopen(path, "r");
    if (file == NULL) {
        perror(path);
        return EXIT_FAILURE;
    }

    char line[512];
    size_t line_number = 0;
    size_t word_count = 0;
    int status = EXIT_SUCCESS;

    while (fgets(line, sizeof(line), file) != NULL) {
        line_number++;

        if (strchr(line, '\n') == NULL && !feof(file)) {
            fprintf(stderr, "ERROR: %s:%zu: line is too long\n", path, line_number);
            status = EXIT_FAILURE;
            break;
        }

        uint32_t word;
        int result = parse_bin_line(line, &word);
        if (result == 0) continue;

        if (result < 0) {
            fprintf(stderr, "ERROR: %s:%zu: expected a 32-bit instruction\n", path, line_number);
            status = EXIT_FAILURE;
            break;
        }

        if (word_count == RAMSIZE) {
            fprintf(stderr, "ERROR: %s:%zu: program exceeds RAM capacity\n", path, line_number);
            status = EXIT_FAILURE;
            break;
        }

        RAM[word_count++] = word;
    }

    if (ferror(file)) {
        perror(path);
        status = EXIT_FAILURE;
    } else if (status == EXIT_SUCCESS && word_count == 0) {
        fprintf(stderr, "ERROR: %s: no instructions found\n", path);
        status = EXIT_FAILURE;
    }

    fclose(file);
    return status;
}

int main(int argc, char** argv) {
    /**
     * @authors Chris Carl, Mark Haiko, Harsha Krishnaswamy
     *
     * Entrypoint into the simulator itself. Will mostly contain user-interaction code for setting up simulation behavior.
     *  ex) ./bin/main                  the built-in demo program
     *  ex) ./bin/main -f program.isa   assemble, run, core dump
     *  ex) ./bin/main -b program.bin   load, run, core dump
     *
     * @param argc int - CLI argument count
     * @param argv char** - double array of strings, the compiled program name is always argv[0]
     * @return int - EXIT_SUCCESS or EXIT_FAILURE
     */

    static const struct option long_options[] = {
        {"isa-path", required_argument, NULL, 'i'},
        {"bin-path", required_argument, NULL, 'b'},
        {"clocks", required_argument, NULL, 'c'},
        {"addresses", required_argument, NULL, 'a'},
        {"core-dump", no_argument, NULL, 'd'},
        {"silent", no_argument, NULL, 's'},
        {"help", no_argument, NULL, 'h'},
        {NULL, 0, NULL, 0},
    };
    const char* isa_file = NULL;
    const char* bin_path = NULL;
    int option;
    while ((option = getopt_long(argc, argv, "i:b:c:a:dsh", long_options, NULL)) != -1) {
        if (option == 'i') {
            isa_file = optarg;
        } else if (option == 'b') {
            bin_path = optarg;
        } else if (option == 'c') {
            CLOCKS = (uint32_t)strtol(optarg, NULL, 10);
        } else if (option == 'a') {
            ADDRESSES_IN_DUMP = (uint32_t)strtol(optarg, NULL, 10);
        } else if (option == 'd') {
            DUMP_EVERY_CLOCK = true;
        } else if (option == 's') {
            SILENT = true;
            DUMP_EVERY_CLOCK = false;
            DUMP_FINAL_CLOCK = false;
        } else {
            fprintf(stderr, "%s", USAGE);
            return EXIT_FAILURE;
        }
    }

    if (isa_file != NULL && bin_path != NULL) {
        fprintf(stderr, "ERROR: specify either -i OR -b OR neither, not both!\n");
        return EXIT_FAILURE;
    }

    if (!SILENT) printf("INFO: setup\n");
    if (core_setup() != 0) return EXIT_FAILURE;

    int load_status = EXIT_SUCCESS;
    if (isa_file != NULL) {
        load_status = load_isa_file(isa_file);
    } else if (bin_path != NULL) {
        load_status = load_bin_file(bin_path);
    } else {
        fprintf(stdout, "INFO: running a sample program since neither -i nor -b were provided\n");
        RAM[0] = 0x4320BEEF;  // LI R2, "0x0000 BEEF"
        RAM[1] = 0x4430DEAD;  // LUI R3, "0xDEAD 0000"
        RAM[2] = 0x71123000;  // ADD R1, R2, R3 - "0x0000 BEEF" + "0xDEAD 0000" = "0xDEAD BEEF"
        RAM[3] = 0x01000000;  // HALT
        // NOTE: the rest of the RAM is 0's or NOPs... so halt or runaway will trigger
    }

    if (load_status != EXIT_SUCCESS) {
        core_teardown();
        return EXIT_FAILURE;
    }

    if (!SILENT) printf("INFO: running\n");
    int res = core_run(CLOCKS, DUMP_FINAL_CLOCK, DUMP_EVERY_CLOCK, BREAK_ON_HALT, ADDRESSES_IN_DUMP);

    if (!SILENT) printf("INFO: teardown\n");
    core_teardown();
    if (bin_path != NULL) return (res == 0 || res == -1) ? EXIT_SUCCESS : EXIT_FAILURE;
    return res > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
