# sjsu.CMPE-220.CPU-simulator

CPU simulator for SJSU 2026F CMPE 220 System Software instructed by Ishie Eswar. It simulates a simple, custom processor that executes binary code assembled from MIPS-like assembly programs.

<!-- # TOC
- [Title](#sjsucmpe-220cpu-simulator)
- [TOC](#toc)
- [Documents](#documents)
- [Project Overview](#project-overview)
- [Architecture](#architecture)
  - [Architectural Features](#architectural-features)
  - [CPU Core Diagram](#cpu-core-diagram)
  - [Instruction Set Architecture](#instruction-set-architecture)
- [Setup](#setup)
  - [Quickstart - Linux](#quickstart---linux)
  - [Quickstart - Windows](#quickstart---windows)
- [Simulator Help](#simulator-help)
- [Programs](#programs)
  - [Program Expectations](#program-expectations)
  - [Program and Simulator Limitations](#program-and-simulator-limitations)
  - [Program Examples](#program-examples)
    - [Simple](#simple)
    - [Factorial 8](#factorial-8)
    - [Recursion](#recursion)
    - [Fibonacci](#fibonacci)
- [Project](#project)
  - [Authors](#authors)
  - [AI Disclosure](#ai-disclosure)
  - [Existing Features](#existing-features)
  - [Missing Features](#missing-features) -->

# Documents

These are the fundamental documents to help familiarize yourself with this project.

- [README](./README.md)
- [TODO.md](./TODO.md)
- [Assembler / Disassembler](./docs/assembler-disassembler.md)
- [Instruction Set Architecture](./docs/isa.md)
- [Doxygen API Documentation](https://chrisbcarl.github.io/sjsu.CMPE-220.CPU-simulator)
- [Project Development Guide](./docs/project-development.md)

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

| Instr  | Syntax               | Type | jmp | ops | alu | ins | Opcode | Operation                       | Flags |
| ------ | -------------------- | ---- | --- | --- | --- | --- | ------ | ------------------------------- | ----- |
| `NOP`  | `NOP`                |      | 0   | 0   | 0   | 0   | `0x00` | do nothing                      |       |
| `HALT` | `HALT`               |      | 0   | 0   | 0   | 1   | `0x01` | terminate simulation w/ -1      |       |
| `PUSH` | `PUSH rd`            | R    | 0   | 1   | 0   | 0   | `0x20` | SP <- SP - 1; mem[SP] <- rd     |       |
| `LOAD` | `LOAD rd, imm(rs1)`  | I    | 0   | 2   | 0   | 0   | `0x40` | rd <- mem[rs1 + imm]            |       |
| `LI`   | `LI rd, imm`         | I    | 0   | 2   | 0   | 3   | `0x43` | rd <- imm (zero-extended)       |       |
| `NOT`  | `NOT rd, rs1`        | R    | 0   | 2   | 1   | 0   | `0x50` | rd <- ~rs1                      | Z     |
| `CMP`  | `CMP rd, rs1, rs2`   | R    | 0   | 3   | 1   | 0   | `0x70` | rd <- (rs1 - rs2 != 0) ? 1 : 0  | Z     |
| `ADD`  | `ADD rd, rs1, rs2`   | R    | 0   | 3   | 1   | 1   | `0x71` | rd <- rs1 + rs2                 | Z C O |
| `ADDI` | `ADDI rd, rs1, imm`  | I    | 0   | 3   | 1   | 5   | `0x75` | rd <- rs1 + imm (sign-extended) | Z C O |
| `JUMP` | `JUMP label`         | J    | 1   | 1   | 0   | 0   | `0xA0` | PC <- address                   |       |
| `CALL` | `CALL label`         | J    | 1   | 1   | 0   | 2   | `0xA2` | LR <- PC; PC <- address         |       |
| `BEQ`  | `BEQ rd, rs1, label` | I    | 1   | 3   | 1   | 0   | `0xF0` | if rd = rs1: PC <- imm          | Z     |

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
./bin/main -b tests/simple/simple.bin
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
& ./bin/main -b tests/simple/simple.bin
```

# Simulator Help

```bash
usage: main [-h] -i ISA_PATH -b BIN_PATH [-c CLOCKS] [-a ADDRESSES] [-d] [-s]

    How to use main

Examples:
    $ main                                                # sample program
    $ main -i ./test/recursive/recursive.isa              # custom ISA program
    $ main -b ./test/exponentiation/exponential-5.bin     # custom binary program
    $ main -d -b test/fibonacci/fibonacci.bin             # core dump every clock
    $ main -d -a 1 -c 10 -i test/fibonacci/fibonacci.isa  # 10 clocks, 1 address around PC, SP dumped every clock

options:
  -h, --help            show this help message and exit

required:
  -i ISA_PATH, --isa-path ISA_PATH
                        .isa file to simulate (default: None)
  -b BIN_PATH, --bin-path BIN_PATH
                        .bin file to simulate (default: None)

optional:
  -c CLOCKS, --clocks CLOCKS
                        how many clocks do you want to run? (default: 1024)
  -a ADDRESSES, --addresses ADDRESSES
                        how many addresses ~PC and 3/2*addresses ~SP? (default: 5)
  -d, --dump-core       print core dump every clock (default: False)
  -s, --silent          suppress all core dumps, useful for CLI automation (default: False)
```

# Programs

Our simulator runs programs that are compiled into binary using our ISA. You may use our assembler to accomplish this automatically from an assembly file.

## Program Expectations

Well written programs will adhere to the following conventions:

1. `.bin` format

- `.bin` means text containing one 32-bit binary word per instruction, with optional spaces and `;` comments.

2. `HALT` - terminate a program with this instruction, opcode `0x01`

- invoke `core_run` with a specified number of cycles if included in a C program.

3. `RAMSIZE` - programs should be under this size

- `JUMP` outside of this range is guarded against by the CPU core
- **WARNING**: if the `RAMSIZE`-th instruction is not `HALT`, the simulation will segfault.

## Program and Simulator Limitations

Software developers will keep the following stipulations in mind:

- **NO CODE SEGMENTATION**: at this time there are **no** restrictions on code placement. We have not implemented segmentation in any meaningful way, so the user is free to write text, data, stack, or heap logic in any location of RAM.
- **1024 Word RAM Size**: at this time we do not implement virtual memory or multi-level caching and have implemented RAM to be a constant 1024 word size.
    - **Counterexample:** The simulator increments the PC every cycle as it should, so if a program's 1024th word is not `HALT`, the PC will increment past the RAM size and the simulator will terminate with errors like [oops-1024.bin](./test/simple/oops-1024.bin):
        ```log
        ERROR: pc incremented above RAMSIZE! pc = 0x400
        ERROR: failed at stage 'fetch', clock 1023!
        ```
    - **Counterexample:** programs like [oops-too-big.bin](./test/simple/oops-too-big.bin) will not run because the size exceeds RAM size.
        ```log
        ERROR: test/simple/oops-too-big.bin:1025: program exceeds RAM capacity
        ```
- **RUNAWAY**: if a program explicitly executes 20 or more `NOP` instructions (opcode `0x01`) in a row, the simulator terminates with RUNAWAY messages like in [oops-runaway.bin](./test/simple/oops-runaway.bin)
    ```log
    WARN: RUNAWAY detected, program stopped
    ```

## Program Examples

### Simple

Let's demonstrate a simple program and our simulator behavior running it using [simple.bin](./test/simple/simple.bin)

The C program looks like [simple.c](./test/simple/simple.c):

```c
// gcc test/simple/simple.c -o bin/simple && bin/simple
#include <stdint.h>

int main() {
    #pragma GCC diagnostic ignored "-Wunused-but-set-variable"
    uint32_t a;
    uint32_t b = 0xBEEF;
    uint32_t c = 0xDEAD0000;
    a = b + c;
    return 0;
}
```

The Assembly-like ISA looks like [simple.isa](./test/simple/simple.isa), _note the `HALT` instruction at the end_:

```asm
LI R2, 48879        ; "0x0000 BEEF"
LUI R3, 57005       ; "0xDEAD 0000"
ADD R1, R2, R3      ; "0x0000 BEEF" + "0xDEAD 0000" = "0xDEAD BEEF"
HALT                ; terminate
```

The assembled binary looks like [simple.bin](./test/simple/simple.bin), _note the `HALT` instruction at the end_:

```log
01000011001000001011111011101111                ; LI R2, "0x0000 BEEF"
01000100001100001101111010101101                ; LUI R3, "0xDEAD 0000"
01110001000100100011000000000000                ; ADD R1, R2, R3 - "0x0000 BEEF" + "0xDEAD 0000" = "0xDEAD BEEF"
00000001000000000000000000000000                ; terminate
```

Running the simulator with the `-b` flag for binary and `-d` to print a core dump every clock will net the following output.

```bash
$ make
$ ./bin/main -d -b test/simple/simple.bin
INFO: setup
INFO: running
    CLK 3
    "ADD R1, R2, R3"
    GPRS: R0 : 0x00000000 | R1 : 0xdeadbeef | R2 : 0x0000beef | R3 : 0xdead0000 | R4 : 0x00000000 | R5 : 0x00000000 | R6 : 0x00000000 | R7 : 0x00000000 |
          R8 : 0x00000000 | R9 : 0x00000000 | R10: 0x00000000 | R11: 0x00000000 | R12: 0x00000000 | R13: 0x00000000 | R14: 0x00000000 | R15: 0x00000400 |
    SPRS: PC : 0x00000003 | IR : 0x71123000 | SP : 0x00000400 | LR : 0x00000000 |
    FLAG:      0x00       |   Z: 0          |   C: 0          |   O: 0          |
    MEM (5 ~[PC-1]@0x2):        addr        contents
        0x00000004  0x00000000
        0x00000003  0x01000000
        0x00000002  0x71123000
        0x00000001  0x4430dead
        0x00000000  0x4320beef
    MEM (5 ~[SP]@0x400):        addr        contents
        0x000003ff  0x00000000
        0x000003fe  0x00000000
        0x000003fd  0x00000000
        0x000003fc  0x00000000
        0x000003fb  0x00000000
INFO: teardown
```

- line 1: `clk` - the 0-indexed clock number, indicating the state on the falling edge of the `CLK`-th clock.
- line 2: `disassembly` - the executed binary instruction disassembled back into its original assembly instruction string
- line 3/4: `GPRS` - general purpose registers
    - GPR 14 is the link register, GPR 15 is the stack pointer, here printed in reverse because `SP` is typically more analyzed
- line 5: `SPRS` - special purpose registers
    - PC and IR are internal to the CPU core, `SP` and `LR` are GPRS 15, 14 respectively
- line 6: `FLAGS` - post-instruction behavior indicators. 8-bit
- line 7+: `MEM`: the text `(5 ~[PC-1]@0x2)` means "5 addreses around PC - 1, which is memory address 0x2 right now"

_NOTE_: PC is currently at `0x3`, meaning it's currently executing `0x01000000` whose disassembly is `HALT`. The core dump is of the CPU core's current register values and for convenience, the _last_ instruction. The "last ran instruction" is at `0x2`, PC - 1, and is word `0x71123000` whose disassembly is `ADD R1, R2, R3`. In truth, the currently running instruction is at `0x3` which is `HALT`. The CPU core stopped decoding and returned back to the simulator, so the core dump is dumping register contents and using the prior instruction information.

**NOTE:** By convention, the core is dumped to `STDOUT` _only_ on the last cycle after program termination by `HALT` or by error (either division by zero, no `HALT` at 1024, etc). The `-d` flag enables dumping every clock while the rest of the sample program analysis does not use `-d` since there would be too much output.

### Factorial 8

Lets analyze another program, [factorialof8.bin](./test/factorial8/factorialof8.bin). $8! = 40320$, and according to [factorialof8.isa](./test/factorial8/factorialof8.isa), R1 is used as the output as well as memory address `0x03FF`. Lets run and see if we get R1 = `0x9D80` and memory address@`0x03FF` = `0x9D80`.

```bash
$ make
$ ./bin/main -b test/factorial8/factorialof8.bin
INFO: setup
INFO: running
    CLK 33
    "STORE 0(R5), R1"
    GPRS: R0 : 0x00000000 | R1 : 0x00009d80 | R2 : 0x00000008 | R3 : 0x00000008 | R4 : 0x000089d0 | R5 : 0x000003ff | R6 : 0x00000000 | R7 : 0x00000000 |
          R8 : 0x00000000 | R9 : 0x00000000 | R10: 0x00000000 | R11: 0x00000000 | R12: 0x00000000 | R13: 0x00000000 | R14: 0x00000000 | R15: 0x00000400 |
    SPRS: PC : 0x00000009 | IR : 0x41510000 | SP : 0x00000400 | LR : 0x00000000 |
    FLAG:      0x01       |   Z: 1          |   C: 0          |   O: 0          |
    MEM (5 ~[PC-1]@0x8):        addr        contents
        0x0000000a  0x00000000
        0x00000009  0x01000000
        0x00000008  0x41510000
        0x00000007  0x435003ff
        0x00000006  0xf2230003
    MEM (7 ~[SP]@0x400):        addr        contents
        0x000003ff  0x00009d80
        0x000003fe  0x00000000
        0x000003fd  0x00000000
        0x000003fc  0x00000000
        0x000003fb  0x00000000
        0x000003fa  0x00000000
        0x000003f9  0x00000000
INFO: teardown
```

BINGO.

### Recursion

Lets analyze another program, [recursion.bin](./test/recursion/recursion.bin). The expected behavior is counting down from 3 using recursion. `R0` is the output, so we should see `R0 = 0x0` and we should also the see the stack populated with multiple of `0x3`, the location of the `count:` label.

```bash
$ make
$ ./bin/main -b test/recursion/recursion.bin
INFO: setup
INFO: running
    CLK 30
    "JUMP 0xc"
    GPRS: R0 : 0x00000000 | R1 : 0x00000000 | R2 : 0x00000000 | R3 : 0x00000000 | R4 : 0x00000000 | R5 : 0x00000000 | R6 : 0x00000000 | R7 : 0x00000000 |
          R8 : 0x00000000 | R9 : 0x00000000 | R10: 0x00000000 | R11: 0x00000000 | R12: 0x00000000 | R13: 0x00000000 | R14: 0x00000002 | R15: 0x00000400 |
    SPRS: PC : 0x0000000c | IR : 0xa000000c | SP : 0x00000400 | LR : 0x00000002 |
    FLAG:      0x01       |   Z: 1          |   C: 0          |   O: 0          |
    MEM (5 ~[PC-1]@0xb):        addr        contents
        0x0000000d  0x00000000
        0x0000000c  0x01000000
        0x0000000b  0x80000000
        0x0000000a  0x80000000
        0x00000009  0x21e00000
    MEM (7 ~[SP]@0x400):        addr        contents
        0x000003ff  0x00000002
        0x000003fe  0x00000009
        0x000003fd  0x00000009
        0x000003fc  0x00000000
        0x000003fb  0x00000000
        0x000003fa  0x00000000
        0x000003f9  0x00000000
INFO: teardown
```

BINGO.

### Fibonacci

Finally, let's analyze the big one, [fibonacci.bin](./test/fibonacci/fibonacci.bin). The program runs `fib(7)` and is expected to store the output in `R1` with N = 7 in `R0`. `13` is the 7th fibonacci number, so lets see what we've got.

```bash
$ make
$ ./bin/main -b test/fibonacci/fibonacci.bin
INFO: setup
INFO: running
    CLK 439
    "JUMP 0x1b"
    GPRS: R0 : 0x00000007 | R1 : 0x0000000d | R2 : 0x00000001 | R3 : 0x00000000 | R4 : 0x00000000 | R5 : 0x00000000 | R6 : 0x00000000 | R7 : 0x00000000 |
          R8 : 0x00000000 | R9 : 0x00000000 | R10: 0x00000000 | R11: 0x00000000 | R12: 0x00000000 | R13: 0x00000000 | R14: 0x00000005 | R15: 0x00000400 |
    SPRS: PC : 0x0000001b | IR : 0xa000001b | SP : 0x00000400 | LR : 0x00000005 |
    FLAG:      0x00       |   Z: 0          |   C: 0          |   O: 0          |
    MEM (5 ~[PC-1]@0x1a):        addr        contents
        0x0000001c  0x00000000
        0x0000001b  0x01000000
        0x0000001a  0x80000000
        0x00000019  0x71112000
        0x00000018  0x43200001
    MEM (7 ~[SP]@0x400):        addr        contents
        0x000003ff  0x00000007
        0x000003fe  0x00000005
        0x000003fd  0x00000013
        0x000003fc  0x00000013
        0x000003fb  0x00000013
        0x000003fa  0x00000013
        0x000003f9  0x00000013
INFO: teardown
```

BINGO. `R0` = 7, storing the original N, and `R1` = `0xd` = 13.

**NOTE**: It took 430 clocks for such a "simple" program, but it accomplished it! The lesson here is that memoization would be helpful, but the demonstration of raw recursion is academically useful.

# Project

## Authors

| Name / Email             | Github Username            | Instructions                  | Other Contributions                                                     |
| ------------------------ | -------------------------- | ----------------------------- | ----------------------------------------------------------------------- |
| [Chris Carl][1]          | chrisbcarl, chriscarl-sjsu | `ADD/LI/LUI/NOT/NEG`          | PM, DevOps, Stage exploration, core_dump, Example Programs Instructions |
| [Harsha Krishnaswamy][2] | harshakrishna15            | `LOAD/STORE/MOV/PUSH/POP`     | CLI UI, Example Programs, Instructions                                  |
| [Donovan Burk][3]        | ReverseBack2               | `AND/OR/XOR/SL/SLA/SR/SRA`    | Core Diagram, Core Structs, Core Stages, Instructions                   |
| [Jehu Zepeda-Silva][4]   | jehuzepeda-silva-rgb       | `BEQ/BNQ/BLT/BGT/BLE/BGE/CMP` | ISA Definition, Instructions                                            |
| [Mark Haiko][5]          | Bageldorf                  | `JMP/JR/CALL/RET`             | CLI UI, Example Programs, Instructions                                  |
| [Sriharsha Edukulla][6]  | sriharsha8000              | `SUB/MUL/DIV/ADDI`            | Assembler, Disassembler, ISA validation, Instructions                   |

[1]: mailto:chris.carl@sjsu.edu
[2]: mailto:harsha.krishnaswamy@sjsu.edu
[3]: mailto:donovan.burk@sjsu.edu
[4]: mailto:jehu.zepeda-silva@sjsu.edu
[5]: mailto:mark.haiko@sjsu.edu
[6]: mailto:sriharsha.edukulla@sjsu.edu

## AI Disclosure

The following files are declared to have been partially developed with the use of generative AI:

- Donovan Burk
    - **NONE!**
- Chris Carl
    - `Makefile`, `./.github/workflows/ci.yml`
- Jehu Zepeda-Silva
    - `isa.md`, `isa.h`, `isa.c`, `core.c`, `test_program.c`
- Harsha Krishnaswamy
    - `exponential-82.c`, `exponential-5.isa`, `exponential-5.bin`, `src/cpu/core.c`, `src/cpu/isa.c`, `Makefile`
- Sriharsha Edukulla
    - `src/cpu/isa.c`, `src/cpu/isa.h`, `docs/isa.md`, `test/isa/test_isa.c`
    - `apps/assembler.c`, `apps/disassembler.c`, `apps/text_io.h`, `test/test_tools.sh`
- Mark Haiko
    - `test/isa/test_programs.c`

## Existing Features

- 34 Instructions: nearly everything you'd expect to be there is!
- 142 Test Programs: recursion works!
- 6 Team Members: and it didn't fall apart!
- `~50` commits
- Academic integrity: CPU Core, ISA implementation, and most instructions were developed _BY HAND_!!!

## Missing Features

See [TODO.md](./TODO.md)

- `[ ]` call it cpu-sim instead of main
- `[ ]` explicit memory regions dump
- `[ ]` segmented programs
- `[ ]` logic gate-based emulation
- `[ ]` forwarding
- `[ ]` functional units, superscaling
- `[ ]` multi-level caching (RAM)
- `[ ]` virtual memory
- `[ ]` TLB
- `[ ]` C compiler
