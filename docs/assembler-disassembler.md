## Assembler and disassembler

<!-- 2026-12-05 - Sriharsha Edukulla - standalone tools (#62) -->

```sh
make MAKEFILE_DIR=. apps
./bin/assembler test/exponentiation/exponential-5.isa bin/exponential-5.bin
./bin/disassembler bin/exponential-5.bin bin/exponential-5.isa
```

Both tools take an input path and a new output path; existing output files are never overwritten.
`.bin` means text containing one 32-bit binary word per instruction, with optional spaces and `;` comments.
Labels are resolved to word addresses, and comments are kept. Disassembly uses numeric branch/jump targets.
The disassembler also accepts the address markers in `fibonacci.bin`; it decodes the actual bits, even when a handwritten comment disagrees.
Malformed input reports the file and line number without creating an output file.
Instructions need a valid entry in `ISA_TABLE`; instructions still missing from that table are reported as unsupported.

Run `make MAKEFILE_DIR=. test` for the unit tests and CLI checks. On macOS, existing flag-macro warnings may require `CFLAGS='-g -Wall -Wextra -O2'`.
