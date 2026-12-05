/*
make -f CMPE-220/assignments/project/Makefile

2026-11-22 - Chris Carl - main.c - main runs mainloop of cpu cycle, incrementing every time
2026-10-14 18:51 - Chris Carl - main.c - added test_bench_cpu_simple, worked without compilation or
runtime errors first try, kinda strange that it didn't have anything.
2026-12-04 - Harsha Krishnaswamy - .bin loading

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
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// project
#include "common.h"
#include "core.h"

bool DUMP_FINAL_CLOCK = true;
bool DUMP_EVERY_CLOCK = false;
bool BREAK_ON_HALT = true;
uint32_t CLOCKS = RAMSIZE;
uint32_t ADDRESSES_IN_DUMP = 5;

/** Return 1 for an instruction, 0 for a blank or comment line, and -1 for invalid input.
 * @author Harsha Krishnaswamy
 */
static int parse_bin_line(const char *line, uint32_t *word)
{
    uint32_t value = 0;
    unsigned int bits = 0;

    for (size_t i = 0; line[i] != '\0' && line[i] != ';'; i++)
    {
        char ch = line[i];

        if (isspace((unsigned char)ch))
            continue;
        if ((ch != '0' && ch != '1') || bits == 32)
            return -1;

        value = (value << 1) | (uint32_t)(ch - '0');
        bits++;
    }

    if (bits == 0)
    {
        return 0;
    }
    if (bits != 32)
    {
        return -1;
    }

    *word = value;
    return 1;
}

/**
 * Load a text .bin program into RAM starting at address 0. core_setup() must be called first.
 *
 * @author Harsha Krishnaswamy
 */

static int load_bin_file(const char *path)
{
    FILE *file = fopen(path, "r");
    if (file == NULL)
    {
        perror(path);
        return EXIT_FAILURE;
    }

    char line[512];
    size_t line_number = 0;
    size_t word_count = 0;
    int status = EXIT_SUCCESS;

    while (fgets(line, sizeof(line), file) != NULL)
    {
        line_number++;

        if (strchr(line, '\n') == NULL && !feof(file))
        {
            fprintf(stderr, "%s:%zu: line is too long\n", path, line_number);
            status = EXIT_FAILURE;
            break;
        }

        uint32_t word;
        int result = parse_bin_line(line, &word);
        if (result == 0)
        {
            continue;
        }

        if (result < 0)
        {
            fprintf(stderr, "%s:%zu: expected a 32-bit instruction\n", path, line_number);
            status = EXIT_FAILURE;
            break;
        }

        if (word_count == RAMSIZE)
        {
            fprintf(stderr, "%s:%zu: program exceeds RAM capacity\n", path, line_number);
            status = EXIT_FAILURE;
            break;
        }

        RAM[word_count++] = word;
    }

    if (ferror(file))
    {
        perror(path);
        status = EXIT_FAILURE;
    }
    else if (status == EXIT_SUCCESS && word_count == 0)
    {
        fprintf(stderr, "%s: no instructions found\n", path);
        status = EXIT_FAILURE;
    }

    fclose(file);
    return status;
}

// Run ./bin/main -b path/to/program.bin to load and execute a .bin file.
// Run ./bin/main with no arguments to execute the built-in demo.
int main(int argc, char **argv)
{
    /**
     * @authors Chris Carl, Harsha Krishnaswamy
     *
     * Entrypoint into the simulator itself. Will mostly contain user-interaction code for setting
     * up simulation behavior.
     *
     * @param argc int - CLI argument count
     * @param argv char** - double array of strings, the compiled program name is always argv[0]
     * @return int - EXIT_SUCCESS or EXIT_FAILURE
     */

    bool help = false;
    const char *bin_path = NULL;
    for (int i = 0; i < argc; i++)
    {
        // printf("%s\n", argv[i]);
        // TODO: getopt here, -c clocks -a file.isa -b file.bin, -i interactive, etc.
        //  modify the globals here
        if (strcmp(argv[i], "-c") == 0 || strcmp(argv[i], "--core-dump") == 0)
        {
            DUMP_EVERY_CLOCK = true;
        }
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0)
        {
            help = true;
            break;
        }
        if (strcmp(argv[i], "-b") == 0 || strcmp(argv[i], "--bin-path") == 0)
        {
            bin_path = argv[i + 1];
        }
    }

    if (help)
    {
        fprintf(stderr, "Usage: %s [-b file.bin]\n", argv[0]);
        return EXIT_FAILURE;
    }

    printf("INFO: setup\n");
    // core_setup();
    if (core_setup() != 0)
        return EXIT_FAILURE;

    if (bin_path != NULL)
    {
        if (load_bin_file(bin_path) != EXIT_SUCCESS)
        {
            core_teardown();
            return EXIT_FAILURE;
        }
    }
    else
    {
        RAM[0] = 0x4320BEEF; // LI R2, "0x0000 BEEF"
        RAM[1] = 0x4430DEAD; // LUI R3, "0xDEAD 0000"
        RAM[2] = 0x71123000; // ADD R1, R2, R3 - "0x0000 BEEF" + "0xDEAD 0000" = "0xDEAD BEEF"
        RAM[3] = 0x01000000; // HALT
    }
    // NOTE: the rest of the RAM is 0's or NOPs... so halt or runaway will trigger

    printf("INFO: running\n");
    int result =
        core_run(CLOCKS, DUMP_FINAL_CLOCK, DUMP_EVERY_CLOCK, BREAK_ON_HALT, ADDRESSES_IN_DUMP);

    printf("INFO: teardown\n");
    core_teardown();

    if (result == 0 || result == -1)
    {
        return EXIT_SUCCESS;
    }

    return EXIT_FAILURE;
}
