/* 2026-12-05 - Sriharsha Edukulla - shared file handling for the ISA tools (#62) */
#ifndef TEXT_IO_H
#define TEXT_IO_H

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define TOOL_LINE_LEN 4096

static char* trim(char* text) {
    while (isspace((unsigned char)*text)) text++;
    size_t n = strlen(text);
    while (n && isspace((unsigned char)text[n - 1])) text[--n] = '\0';
    return text;
}

/* Return 1 for a line, 0 for EOF, or -1 for a read error/oversized line. */
static int read_line(FILE* input, char* line) {
    if (!fgets(line, TOOL_LINE_LEN, input)) return ferror(input) ? -1 : 0;
    if (!strchr(line, '\n') && !feof(input)) {
        int next = fgetc(input);
        if (next != EOF || ferror(input)) return -1;
    }
    return 1;
}

static int text_tool_main(int argc, char** argv,
                          int (*convert)(FILE*, FILE*, const char*)) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s INPUT OUTPUT\n", argv[0]);
        return 1;
    }
    FILE* input = fopen(argv[1], "r");
    if (!input) {
        perror(argv[1]);
        return 1;
    }
    /* Validate everything before creating the output file. */
    FILE* staged = tmpfile();
    if (!staged) {
        perror("temporary output");
        fclose(input);
        return 1;
    }
    int result = convert(input, staged, argv[1]);
    if (fclose(input)) result = 1;
    if (fflush(staged) || ferror(staged)) result = 1;
    if (!result) {
        FILE* output = fopen(argv[2], "wx");
        if (!output) {
            perror(argv[2]);
            result = 1;
        } else {
            rewind(staged);
            char block[TOOL_LINE_LEN];
            size_t n;
            while ((n = fread(block, 1, sizeof(block), staged)) != 0) {
                if (fwrite(block, 1, n, output) != n) {
                    result = 1;
                    break;
                }
            }
            if (ferror(staged)) result = 1;
            if (fclose(output)) result = 1;
            if (result) fprintf(stderr, "Could not finish writing %s\n", argv[2]);
        }
    }
    fclose(staged);
    return result;
}
#endif
