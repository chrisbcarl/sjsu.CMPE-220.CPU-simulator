# sjsu.CMPE-220.CPU-simulator

CPU simulator for SJSU 2026F CMPE 220 System Software instructed by Ishie Eswar. It simulates a simple, custom processor that executes binary code assembled from MIPS-like assembly programs.

# TOC

# Documents

These are the fundamental documents to help familiarize yourself with this project.

- [README](./README.md)
- [Instruction Set Architecture](./docs/isa.md)
- [Doxygen API Documentation](https://chrisbcarl.github.io/sjsu.CMPE-220.CPU-simulator)
- [Project Development Guide](./docs/development.md)

# Project Overview

CPU's are built foundationally on logic gates, and depending on certain assumptions about architecture, certain implications follow. That led us to implement a five "stage" `fetch`, `decode`, `execute`, `memory`, `write-back` cycle with 16 general purpose registers and instructions handled along the control signals and data path among the stages.

The simulator then is a program written in C that uses C-language constructs to emulate these five stages. The stages themselves are functions, the registers are held in structs, and the data and control signals are passed along from function to function globally to determine what "instruction" is being run, even if it is being completed earlier or after the execute stage.

# Architecture

We chose a 32-bit sized fixed word instruction size, same width registers, same width memory access, mostly register to register operations (with some conveniences), and single cycle architecture.

## Architectural Features

- CPU Core
  - 32-bit RISC Architecture
    - 32-bit word size
    - R-type, I-type, J-type instructions
    - Single Cycle, data-path is unified and shared among all instructions
    - 16 General Purpose Registers (GPR)
      - Link Register (GP R14), with instruction stack
      - Stack Register (GP R15), with data stack
  - L1 RAM
- Simulation
  - input: .bin files with 32-bit words
  - output: core dump with the memory, register, and telemetry information
- Project
  - CI/CD with GitHub Actions
    - automated unit tests via [test_isa.c](./test/unit-tests/test_isa.c), [test_isa.c](./test/unit-tests/test_programs.c) to ensure coverage
    - C style enforcement via `clang-format`
    - Markdown style enforcement via `prettier`
  - 6 Team Members using GitHub and GitHub Issue Tracking
    - automated issue creation via `.csv`

## CPU Core Diagram

The `fetch` stage is our entrypoint and should be yours for the diagram as well. This diagram is most directly implemented in the [core.c](./src/cpu/core.c) file.

![CPU Architecture Diagram](./docs/imgs/cpu-diagram.png)

## Instruction Set Architecture

ISA is a mapping of assembly-like instructions to their opcode. These opcodes are decoded by our simulator and the corresponding behavior or "instruction" is performed. Below are select excerpts of our ISA to illustrate the breadth of implementation while the full can be investigated at [ISA](./docs/isa.md).

| Implemented | Instr  | Syntax               | Type | jmp | ops | alu | ins | Opcode | Operation                      | Flags |
| ----------- | ------ | -------------------- | ---- | --- | --- | --- | --- | ------ | ------------------------------ | ----- |
| X           | `NOP`  | `NOP`                | —    | 0   | 0   | 0   | 0   | `0x00` | do nothing                     | —     |
| X           | `HALT` | `HALT`               | —    | 0   | 0   | 0   | 1   | `0x01` | terminate simulation w/ -1     | —     |
| X           | `PUSH` | `PUSH rd`            | R    | 0   | 1   | 0   | 0   | `0x20` | SP ← SP − 1; mem[SP] ← rd      | —     |
| X           | `LOAD` | `LOAD rd, imm(rs1)`  | I    | 0   | 2   | 0   | 0   | `0x40` | rd ← mem[rs1 + imm]            | —     |
| X           | `LI`   | `LI rd, imm`         | I    | 0   | 2   | 0   | 3   | `0x43` | rd ← imm (zero-extended)       | —     |
| X           | `NOT`  | `NOT rd, rs1`        | R    | 0   | 2   | 1   | 0   | `0x50` | rd ← ~rs1                      | Z     |
| X           | `CMP`  | `CMP rd, rs1, rs2`   | R    | 0   | 3   | 1   | 0   | `0x70` | rd ← (rs1 − rs2 ≠ 0) ? 1 : 0   | Z     |
| X           | `ADD`  | `ADD rd, rs1, rs2`   | R    | 0   | 3   | 1   | 1   | `0x71` | rd ← rs1 + rs2                 | Z C O |
| X           | `ADDI` | `ADDI rd, rs1, imm`  | I    | 0   | 3   | 1   | 5   | `0x75` | rd ← rs1 + imm (sign-extended) | Z C O |
| X           | `JUMP` | `JUMP label`         | J    | 1   | 1   | 0   | 0   | `0xA0` | PC ← address                   | —     |
| X           | `CALL` | `CALL label`         | J    | 1   | 1   | 0   | 2   | `0xA2` | LR ← PC; PC ← address          | —     |
| X           | `BEQ`  | `BEQ rd, rs1, label` | I    | 1   | 3   | 1   | 0   | `0xF0` | if rd = rs1: PC ← imm          | Z     |

# Setup

Setup can be achieved on `Windows` or `Linux`.

## Quickstart - Linux

```bash
# dependencies
sudo apt update -y && sudo apt install build-essential -y

# build
git clone https://github.com/chrisbcarl/sjsu.CMPE-220.CPU-simulator.git
cd ./sjsu.CMPE-220.CPU-simulator
make -f ./Makefile

# run simulator
./bin/main -i tests/factorial8/factorialof8.bin
```

## Quickstart - Windows

```powershell
# dependencies
# run as administrator
Set-ExecutionPolicy -ExecutionPolicy Unrestricted -Scope LocalMachine
Set-ExecutionPolicy Bypass -Scope Process -Force; [System.Net.ServicePointManager]::SecurityProtocol = [System.Net.ServicePointManager]::SecurityProtocol -bor 3072; iex ((New-Object System.Net.WebClient).DownloadString('https://community.chocolatey.org/install.ps1'))
choco install mingw -y

# build
# restart the terminal as user
git clone https://github.com/chrisbcarl/sjsu.CMPE-220.CPU-simulator.git
cd ./sjsu.CMPE-220.CPU-simulator
& ./Makefile.ps1

# run simulator
& ./bin/main -i tests/factorial8/factorialof8.bin
```

# Programs

- programs

## Simple Programs

    - simple

- c program
- isa
- binary

## Factorial 8

    - factorial8

- simple program
- factorial8, expected value in a memory location

```mips
LI R2, 48879        ; "0x0000 BEEF"
LUI R3, 57005       ; "0xDEAD 0000"
ADD R1, R2, R3      ; "0x0000 BEEF" + "0xDEAD 0000" = "0xDEAD BEEF"
HALT                ; terminate
```

```bash
$ ./bin/main -c -b test/simple/simple.bin
INFO: setup
INFO: running
    CLK 0
    "LI R2, 48879"
    GPRS: R0 : 0x00000000 | R1 : 0x00000000 | R2 : 0x0000beef | R3 : 0x00000000 | R4 : 0x00000000 | R5 : 0x00000000 | R6 : 0x00000000 | R7 : 0x00000000 |
          R8 : 0x00000000 | R9 : 0x00000000 | R10: 0x00000000 | R11: 0x00000000 | R12: 0x00000000 | R13: 0x00000000 | R14: 0x00000000 | R15: 0x00000000 |
    SPRS: PC: 0x00000001 | IR: 0x4320beef | FLAGS: 0x00000000 - Z: 0 | C: 0 | O: 0
    MEM (5 ~[PC-1]@0x0):
        addr        contents
        0x00000004  0x00000000
        0x00000003  0x01000000
        0x00000002  0x71123000
        0x00000001  0x4430dead
        0x00000000  0x4320beef
    CLK 1
    "LUI R3, 57005"
    GPRS: R0 : 0x00000000 | R1 : 0x00000000 | R2 : 0x0000beef | R3 : 0xdead0000 | R4 : 0x00000000 | R5 : 0x00000000 | R6 : 0x00000000 | R7 : 0x00000000 |
          R8 : 0x00000000 | R9 : 0x00000000 | R10: 0x00000000 | R11: 0x00000000 | R12: 0x00000000 | R13: 0x00000000 | R14: 0x00000000 | R15: 0x00000000 |
    SPRS: PC: 0x00000002 | IR: 0x4430dead | FLAGS: 0x00000000 - Z: 0 | C: 0 | O: 0
    MEM (5 ~[PC-1]@0x1):
        addr        contents
        0x00000004  0x00000000
        0x00000003  0x01000000
        0x00000002  0x71123000
        0x00000001  0x4430dead
        0x00000000  0x4320beef
    CLK 2
    "ADD R1, R2, R3"
    GPRS: R0 : 0x00000000 | R1 : 0xdeadbeef | R2 : 0x0000beef | R3 : 0xdead0000 | R4 : 0x00000000 | R5 : 0x00000000 | R6 : 0x00000000 | R7 : 0x00000000 |
          R8 : 0x00000000 | R9 : 0x00000000 | R10: 0x00000000 | R11: 0x00000000 | R12: 0x00000000 | R13: 0x00000000 | R14: 0x00000000 | R15: 0x00000000 |
    SPRS: PC: 0x00000003 | IR: 0x71123000 | FLAGS: 0x00000000 - Z: 0 | C: 0 | O: 0
    MEM (5 ~[PC-1]@0x2):
        addr        contents
        0x00000004  0x00000000
        0x00000003  0x01000000
        0x00000002  0x71123000
        0x00000001  0x4430dead
        0x00000000  0x4320beef
INFO: teardown
```

## Fibonacci

    - recursive

# Project

## Authors

## Statement of Work

## AI Disclosure

    - statement of work, contribution of work

## Existing Features

    - existing features

## Missing Features

    - missing features

# Project Features

## CPU Architecture

## Simulator

# TODO

- `[ ]` segmented programs
- `[ ]` assembler and disassembler
- `[ ]` logic based emulation
- `[ ]` l2 cache (RAM)
- `[ ]` forwarding
- `[ ]` functional units, superscaling

# Authors

| Name                | Email                          | Github Username            | Instructions                  | Other Contributions                                                        |
| ------------------- | ------------------------------ | -------------------------- | ----------------------------- | -------------------------------------------------------------------------- |
| Chris Carl          | <chris.carl@sjsu.edu>          | chrisbcarl, chriscarl-sjsu | `ADD/LI/LUI/NOT/NEG`          | PM, DevOps, Fetch/Decode/Execute exploration, core_dump, Instructions      |
| Harsha Krishnaswamy | <harsha.krishnaswamy@sjsu.edu> | harshakrishna15            |                               | Example Programs, Instructions                                             |
| Donovan Burk        | <donovan.burk@sjsu.edu>        | ReverseBack2               |                               | Core Diagram, Core Structs, Core Fetch/Decode/Execute/Mem/WB, Instructions |
| Jehu Zepeda-Silva   | <jehu.zepeda-silva@sjsu.edu>   | jehuzepeda-silva-rgb       | `BEQ/BNQ/BLT/BGT/BLE/BGE/CMP` | ISA Definition, Instructions                                               |
| Mark Haiko          | <mark.haiko@sjsu.edu>          | Bageldorf                  | `JMP/JR/CALL/RET`             | Example Programs, Instructions, Instructions                               |
| Sriharsha Edukulla  | <sriharsha.edukulla@sjsu.edu>  | sriharsha8000              | `SUB/MUL/DIV/ADDI`            | ISA validation, ISA disassembly, Instructions                              |

## AI Disclaimer

The following files are declared to have been partially developed with the use of generative AI:

- Chris Carl
  - `Makefile`, `./.github/workflows/ci.yml`
- Jehu Zepeda-Silva
  - `isa.md`, `isa.h`, `isa.c`, `core.c`, `test_program.c`
- Harsha Krishnaswamy
  - `exponential-82.c`, `exponential-5.isa`, `exponential-5.bin`
- Sriharsha Edukulla
  - `src/cpu/isa.c`, `src/cpu/isa.h`, `docs/isa.md`, `test/isa/test_isa.c`
- Mark Haiko
- `test/isa/test_programs.c`
