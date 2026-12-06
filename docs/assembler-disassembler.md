# Assembler and Disassembler

<!--
2026-12-05 - Sriharsha Edukulla - standalone tools (#62)
-->

## Build and Run

```sh
make -f ./Makefile test  # unit tests and CLI checks
make -f ./Makefile apps  # just build the apps

./bin/assembler test/exponentiation/exponential-5.isa bin/exponential-5.bin
./bin/disassembler bin/exponential-5.bin bin/exponential-5.isa
```

## Behavior

- never overwrites output file on error
    - existing output files are never overwritten.
        - Malformed input reports the file and line number
- Labels are resolved to word addresses, and comments are kept. Disassembly uses numeric branch/jump targets.
- Instructions need a valid entry in `ISA_TABLE`; instructions still missing from that table are reported as unsupported.
