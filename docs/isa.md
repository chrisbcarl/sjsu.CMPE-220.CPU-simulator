# ISA Table

| Date       | Author             | Change                                                          |
| ---------- | ------------------ | --------------------------------------------------------------- |
| 2026-11-10 | Jehu Zepeda-Silva  | Instruction table and R/I/J bit layout, matching `isa.h`        |
| 2026-11-17 | Sriharsha Edukulla | Initial HALT/NOP validation and disassembly for issue #26       |
| 2026-11-20 | Sriharsha Edukulla | Added ADD, POP and LOAD validation and disassembly after review |
| 2026-11-22 | Chris Carl         | Sorted by opcode to compare with `test_isa.c`                   |
| 2026-11-23 | Chris Carl         | Added 'implemented' column and New Instruction.                 |
| 2026-11-25 | Chris Carl         | Updated the instructions for new instruction addition           |
| 2026-12-04 | Jehu Zepeda-Silva  | LI/LUI no longer change flags, matching the table below         |
| 2026-12-04 | Jehu Zepeda-Silva  | CMP implemented (compare_execute, also used by branch_execute)  |
| 2026-12-02 | Jehu Zepeda-Silva  | BEQ/BNQ/BLT/BGT/BLE/BGE implemented                             |
| 2026-12-01 | Sriharsha Edukulla | SUB, MUL, DIV and ADDI for #40                                  |
| 2026-12-04 | Sriharsha Edukulla | LOAD, STORE and MOV for #46                                     |
| 2026-12-01 | Chris Carl         | NEG/NOT marked as implemented                                   |
| 2026-12-01 | Chris Carl         | Explained the variants of the instruction types                 |

32-bit instructions, 16 registers (`R0`-`R15`), destination leftmost. Source of truth: [`src/cpu/isa.h`](../src/cpu/isa.h).

## Binary Program Expectations

Well written programs will adhere to the following conventions:

1. `HALT` - terminate a program with this instruction, opcode `0x01`

- invoke `core_run` with a specified number of cycles if included in a C program.

2. `RAMSIZE` - programs should be under this size

- `JUMP` outside of this range is guarded against by the CPU core
- **WARNING**: if the `RAMSIZE`-th instruction is not `HALT`, the simulation will segfault.

# New Instruction?

Implement in these areas:

- [`src/cpu/isa.c`](../src/cpu/isa.c)
  - `ISA_TABLE`: explain what string it should return for the mnemonic, its format, and whether its flags are altered
  - `isa_operands` / `isa_disassemble_2`: just double check that the format for your specific mnemonic is handled in the switch.
    - if you need to add something, do so in `isa_operands` first which affects `isa_disassemble_2`
- [`test/unit-tests/test_isa.c`](../test/unit-tests/test_isa.c)
  - `valid_instructions` add examples of instructions and what their word should be.
    - _NOTE:_ just as much a test case for the simulator as it is for the developer
- [`docs/isa.md`](../docs/isa.md)
  - `## Instructions` mark as implemented
  - `## Instructions by Opcode` copy output from test case and verify that its the same
- [`src/cpu/core.c`](../src/cpu/core.c)
  - `decode`: will definitely need to be logically altered to accomodate your new instruction.
    - just modify what you need to and run the test cases. that ensures whatever logic change you create doesnt break anyone else's work.
    - if it does alter memory, make sure you set the control signals here
  - `execute`: if your instruction is arithmetic or logical, you'll _definitely_ need to modify at least the ALU switch statement.
  - `memory`: if your instruction alters memory
    - _NOTE:_ you shouldn't _have_ to modify it. Odds are the only modifications you need are in `decode`
  - `writeback`: if your instruction alters registers
    - _NOTE:_ you shouldn't _have_ to modify it. Odds are the only modifications you need are in `decode`
- [`test/unit-tests/test_programs.c`](../test/unit-tests/test_programs.c)
  - main under `tps[]`
    - create a new test program that runs through some examples of your instructions.
    - make sure to create different test programs for checking the range of flags and input options
- [`src/main.c`](../src/main.c)
  - got a really spicy program? make that the default it loads with!

## Instruction formats

|Type |31-24 |23-20 |19-16 |15-12 |11-0 |variant|
|--- |--- |--- |--- |--- |--- | |
|**R**|opcode|rd |rs1 |rs2 |unused | |
|**R**|opcode|rd |rs1 |unused |unused |NEG/NOT|
|**I**|opcode|rd |rs1 |imm16 |imm16 | |
|**I**|opcode|rd |unused |imm16 |imm16 |LI/LUI |
|**J**|opcode|address24|address24|address24|address24| |
|**J**|opcode|rd |rs1 |imm16 |imm16 |B |
|**J**|opcode|unused |unused |unused |unused |RET |

Opcode bits:

```
bit:   7     6  5     4     3  2  1  0
     +-----+------+-----+------------+
     + jmp + ops  + alu +    ins     +
     +-----+------+-----+------------+
```

## Instructions

| Implemented | Instr   | Syntax               | Type | jmp | ops | alu | ins | Opcode | Operation                       | Flags |
| ----------- | ------- | -------------------- | ---- | --- | --- | --- | --- | ------ | ------------------------------- | ----- |
| X           | `NOP`   | `NOP`                |      | 0   | 0   | 0   | 0   | `0x00` | do nothing                      |       |
| X           | `HALT`  | `HALT`               |      | 0   | 0   | 0   | 1   | `0x01` | terminate simulation w/ -1      |       |
| X           | `RET`   | `RET`                |      | 1   | 0   | 0   | 0   | `0x80` | PC <- LR                        |       |
| X           | `PUSH`  | `PUSH rd`            | R    | 0   | 1   | 0   | 0   | `0x20` | SP <- SP - 1; mem[SP] <- rd     |       |
| X           | `POP`   | `POP rd`             | R    | 0   | 1   | 0   | 1   | `0x21` | rd <- mem[SP]; SP <- SP + 1     |       |
| X           | `JUMP`  | `JUMP label`         | J    | 1   | 1   | 0   | 0   | `0xA0` | PC <- address                   |       |
| X           | `JR`    | `JR rd`              | R    | 1   | 1   | 0   | 1   | `0xA1` | PC <- rd                        |       |
| X           | `CALL`  | `CALL label`         | J    | 1   | 1   | 0   | 2   | `0xA2` | LR <- PC; PC <- address         |       |
| X           | `LOAD`  | `LOAD rd, imm(rs1)`  | I    | 0   | 2   | 0   | 0   | `0x40` | rd <- mem[rs1 + imm]            |       |
| X           | `STORE` | `STORE imm(rd), rs1` | I    | 0   | 2   | 0   | 1   | `0x41` | mem[rd + imm] <- rs1            |       |
| X           | `MOV`   | `MOV rd, rs1`        | R    | 0   | 2   | 0   | 2   | `0x42` | rd <- rs1                       |       |
| X           | `LI`    | `LI rd, imm`         | I    | 0   | 2   | 0   | 3   | `0x43` | rd <- imm (zero-extended)       |       |
| X           | `LUI`   | `LUI rd, imm`        | I    | 0   | 2   | 0   | 4   | `0x44` | rd <- imm << 16                 |       |
| X           | `NOT`   | `NOT rd, rs1`        | R    | 0   | 2   | 1   | 0   | `0x50` | rd <- ~rs1                      | Z     |
| X           | `NEG`   | `NEG rd, rs1`        | R    | 0   | 2   | 1   | 1   | `0x51` | rd <- -rs1                      | Z C O |
| X           | `CMP`   | `CMP rd, rs1, rs2`   | R    | 0   | 3   | 1   | 0   | `0x70` | rd <- (rs1 - rs2 != 0) ? 1 : 0  | Z     |
| X           | `ADD`   | `ADD rd, rs1, rs2`   | R    | 0   | 3   | 1   | 1   | `0x71` | rd <- rs1 + rs2                 | Z C O |
| X           | `SUB`   | `SUB rd, rs1, rs2`   | R    | 0   | 3   | 1   | 2   | `0x72` | rd <- rs1 - rs2                 | Z C O |
| X           | `MUL`   | `MUL rd, rs1, rs2`   | R    | 0   | 3   | 1   | 3   | `0x73` | rd <- low 32 bits of rs1 X rs2  | Z     |
| X           | `DIV`   | `DIV rd, rs1, rs2`   | R    | 0   | 3   | 1   | 4   | `0x74` | rd <- rs1 / rs2                 | Z     |
| X           | `ADDI`  | `ADDI rd, rs1, imm`  | I    | 0   | 3   | 1   | 5   | `0x75` | rd <- rs1 + imm (sign-extended) | Z C O |
| X           | `AND`   | `AND rd, rs1, rs2`   | R    | 0   | 3   | 1   | 9   | `0x79` | rd <- rs1 & rs2                 | Z     |
| X           | `OR`    | `OR rd, rs1, rs2`    | R    | 0   | 3   | 1   | 10  | `0x7A` | rd <- rs1 OR rs2                | Z     |
| X           | `XOR`   | `XOR rd, rs1, rs2`   | R    | 0   | 3   | 1   | 11  | `0x7B` | rd <- rs1 ^ rs2                 | Z     |
| X           | `SL`    | `SL rd, rs1, rs2`    | R    | 0   | 3   | 1   | 12  | `0x7C` | rd <- rs1 << rs2 (zero-fill)    | Z     |
| X           | `SR`    | `SR rd, rs1, rs2`    | R    | 0   | 3   | 1   | 13  | `0x7D` | rd <- rs1 >> rs2 (zero-fill)    | Z     |
| X           | `SLA`   | `SLA rd, rs1, rs2`   | R    | 0   | 3   | 1   | 14  | `0x7E` | rd <- rs1 << rs2 (same as SL)   | Z     |
| X           | `SRA`   | `SRA rd, rs1, rs2`   | R    | 0   | 3   | 1   | 15  | `0x7F` | rd <- rs1 >> rs2 (sign-fill)    | Z     |
| X           | `BEQ`   | `BEQ rd, rs1, label` | I    | 1   | 3   | 1   | 0   | `0xF0` | if rd = rs1: PC <- imm          | Z     |
| X           | `BNQ`   | `BNQ rd, rs1, label` | I    | 1   | 3   | 1   | 1   | `0xF1` | if rd != rs1: PC <- imm         | Z     |
| X           | `BLT`   | `BLT rd, rs1, label` | I    | 1   | 3   | 1   | 2   | `0xF2` | if rd < rs1: PC <- imm          | Z     |
| X           | `BGT`   | `BGT rd, rs1, label` | I    | 1   | 3   | 1   | 3   | `0xF3` | if rd > rs1: PC <- imm          | Z     |
| X           | `BLE`   | `BLE rd, rs1, label` | I    | 1   | 3   | 1   | 4   | `0xF4` | if rd <= rs1: PC <- imm         | Z     |
| X           | `BGE`   | `BGE rd, rs1, label` | I    | 1   | 3   | 1   | 5   | `0xF5` | if rd >= rs1: PC <- imm         | Z     |

## Instructions by Opcode

### Via `print_isa_table` in `test_isa.c`

| Instr | Syntax             | Type | jmp | ops | alu | ins | Opcode | Flags |
| ----- | ------------------ | ---- | --- | --- | --- | --- | ------ | ----- |
| NOP   | NOP                | N    | 0   | 0   | 0   | 0   | 0x00   | -     |
| HALT  | HALT               | N    | 0   | 0   | 0   | 1   | 0x01   | -     |
| PUSH  | PUSH R%u           | R    | 0   | 1   | 0   | 0   | 0x20   | -     |
| POP   | POP R%u            | R    | 0   | 1   | 0   | 1   | 0x21   | -     |
| LOAD  | LOAD R%u, %u(R%u)  | I    | 0   | 2   | 0   | 0   | 0x40   | -     |
| STORE | STORE %u(R%u), R%u | I    | 0   | 2   | 0   | 1   | 0x41   | -     |
| MOV   | MOV R%u, R%u       | R    | 0   | 2   | 0   | 2   | 0x42   | -     |
| LI    | LI R%u, %u         | I    | 0   | 2   | 0   | 3   | 0x43   | -     |
| LUI   | LUI R%u, %u        | I    | 0   | 2   | 0   | 4   | 0x44   | -     |
| NOT   | NOT R%u, R%u       | R    | 0   | 2   | 1   | 0   | 0x50   | Z     |
| NEG   | NEG R%u, R%u       | R    | 0   | 2   | 1   | 1   | 0x51   | Z C O |
| CMP   | CMP R%u, R%u, R%u  | R    | 0   | 3   | 1   | 0   | 0x70   | Z     |
| ADD   | ADD R%u, R%u, R%u  | R    | 0   | 3   | 1   | 1   | 0x71   | Z C O |
| SUB   | SUB R%u, R%u, R%u  | R    | 0   | 3   | 1   | 2   | 0x72   | Z C O |
| MUL   | MUL R%u, R%u, R%u  | R    | 0   | 3   | 1   | 3   | 0x73   | Z     |
| DIV   | DIV R%u, R%u, R%u  | R    | 0   | 3   | 1   | 4   | 0x74   | Z     |
| ADDI  | ADDI R%u, R%u, %d  | I    | 0   | 3   | 1   | 5   | 0x75   | Z C O |
| AND   | AND R%u, R%u, R%u  | R    | 0   | 3   | 1   | 9   | 0x79   | Z     |
| OR    | OR R%u, R%u, R%u   | R    | 0   | 3   | 1   | 10  | 0x7A   | Z     |
| XOR   | XOR R%u, R%u, R%u  | R    | 0   | 3   | 1   | 11  | 0x7B   | Z     |
| SL    | SL R%u, R%u, R%u   | R    | 0   | 3   | 1   | 12  | 0x7C   | Z     |
| SR    | SR R%u, R%u, R%u   | R    | 0   | 3   | 1   | 13  | 0x7D   | Z     |
| SLA   | SLA R%u, R%u, R%u  | R    | 0   | 3   | 1   | 14  | 0x7E   | Z     |
| SRA   | SRA R%u, R%u, R%u  | R    | 0   | 3   | 1   | 15  | 0x7F   | Z     |
| RET   | RET                | N    | 1   | 0   | 0   | 0   | 0x80   | -     |
| JUMP  | JUMP %x            | J    | 1   | 1   | 0   | 0   | 0xA0   | -     |
| JR    | JR R%u             | R    | 1   | 1   | 0   | 1   | 0xA1   | -     |
| CALL  | CALL %x            | J    | 1   | 1   | 0   | 2   | 0xA2   | -     |
| BEQ   | BEQ R%u, R%u, 0x%x | I    | 1   | 3   | 1   | 0   | 0xF0   | Z     |
| BNQ   | BNQ R%u, R%u, 0x%x | I    | 1   | 3   | 1   | 1   | 0xF1   | Z     |
| BLT   | BLT R%u, R%u, 0x%x | I    | 1   | 3   | 1   | 2   | 0xF2   | Z     |
| BGT   | BGT R%u, R%u, 0x%x | I    | 1   | 3   | 1   | 3   | 0xF3   | Z     |
| BLE   | BLE R%u, R%u, 0x%x | I    | 1   | 3   | 1   | 4   | 0xF4   | Z     |
| BGE   | BGE R%u, R%u, 0x%x | I    | 1   | 3   | 1   | 5   | 0xF5   | Z     |

### Original, Sorted by Opcode Ascending

| Instr | Syntax             | Type | jmp | ops | alu | ins | Opcode | Flags |
| ----- | ------------------ | ---- | --- | --- | --- | --- | ------ | ----- |
| NOP   | NOP                | N    | 0   | 0   | 0   | 0   | 0x00   | -     |
| HALT  | HALT               | N    | 0   | 0   | 0   | 1   | 0x01   | -     |
| PUSH  | PUSH rd            | R    | 0   | 1   | 0   | 0   | 0x20   | -     |
| POP   | POP rd             | R    | 0   | 1   | 0   | 1   | 0x21   | -     |
| LOAD  | LOAD rd, imm(rs1)  | I    | 0   | 2   | 0   | 0   | 0x40   | -     |
| STORE | STORE imm(rd), rs1 | I    | 0   | 2   | 0   | 1   | 0x41   | -     |
| MOV   | MOV rd, rs1        | R    | 0   | 2   | 0   | 2   | 0x42   | -     |
| LI    | LI rd, imm         | I    | 0   | 2   | 0   | 3   | 0x43   | -     |
| LUI   | LUI rd, imm        | I    | 0   | 2   | 0   | 4   | 0x44   | -     |
| NOT   | NOT rd, rs1        | R    | 0   | 2   | 1   | 0   | 0x50   | Z     |
| NEG   | NEG rd, rs1        | R    | 0   | 2   | 1   | 1   | 0x51   | Z C O |
| CMP   | CMP rd, rs1, rs2   | R    | 0   | 3   | 1   | 0   | 0x70   | Z     |
| ADD   | ADD rd, rs1, rs2   | R    | 0   | 3   | 1   | 1   | 0x71   | Z C O |
| SUB   | SUB rd, rs1, rs2   | R    | 0   | 3   | 1   | 2   | 0x72   | Z C O |
| MUL   | MUL rd, rs1, rs2   | R    | 0   | 3   | 1   | 3   | 0x73   | Z     |
| DIV   | DIV rd, rs1, rs2   | R    | 0   | 3   | 1   | 4   | 0x74   | Z     |
| ADDI  | ADDI rd, rs1, imm  | I    | 0   | 3   | 1   | 5   | 0x75   | Z C O |
| AND   | AND rd, rs1, rs2   | R    | 0   | 3   | 1   | 9   | 0x79   | Z     |
| OR    | OR rd, rs1, rs2    | R    | 0   | 3   | 1   | 10  | 0x7A   | Z     |
| XOR   | XOR rd, rs1, rs2   | R    | 0   | 3   | 1   | 11  | 0x7B   | Z     |
| SL    | SL rd, rs1, rs2    | R    | 0   | 3   | 1   | 12  | 0x7C   | Z     |
| SR    | SR rd, rs1, rs2    | R    | 0   | 3   | 1   | 13  | 0x7D   | Z     |
| SLA   | SLA rd, rs1, rs2   | R    | 0   | 3   | 1   | 14  | 0x7E   | Z     |
| SRA   | SRA rd, rs1, rs2   | R    | 0   | 3   | 1   | 15  | 0x7F   | Z     |
| RET   | RET                | N    | 1   | 0   | 0   | 0   | 0x80   | -     |
| JUMP  | JUMP label         | J    | 1   | 1   | 0   | 0   | 0xA0   | -     |
| JR    | JR rd              | R    | 1   | 1   | 0   | 1   | 0xA1   | -     |
| CALL  | CALL label         | J    | 1   | 1   | 0   | 2   | 0xA2   | -     |
| BEQ   | BEQ rd, rs1, label | I    | 1   | 3   | 1   | 0   | 0xF0   | Z     |
| BNQ   | BNQ rd, rs1, label | I    | 1   | 3   | 1   | 1   | 0xF1   | Z     |
| BLT   | BLT rd, rs1, label | I    | 1   | 3   | 1   | 2   | 0xF2   | Z     |
| BGT   | BGT rd, rs1, label | I    | 1   | 3   | 1   | 3   | 0xF3   | Z     |
| BLE   | BLE rd, rs1, label | I    | 1   | 3   | 1   | 4   | 0xF4   | Z     |
| BGE   | BGE rd, rs1, label | I    | 1   | 3   | 1   | 5   | 0xF5   | Z     |

## Validation and disassembly

The legacy `isa_disassemble` supports `HALT`, `NOP`, `ADD`, `POP` and `LOAD`.
Other opcodes use its unsupported fallback. `LOAD` displays the raw 16-bit offset in decimal.
The newer `isa_disassemble_2` also formats `SUB`, `MUL`, `DIV` and `ADDI`;
`ADDI` prints a signed decimal immediate.

## Arithmetic behavior (#40)

- `SUB` sets C when it needs a borrow (`rs1 < rs2`); O reports signed overflow.
- `MUL` keeps the low 32 bits. `DIV` divides unsigned values and discards the remainder.
  Both update Z and preserve the other flags. Division by zero fails in execute (stage 3).
- `ADDI` sign-extends its 16-bit immediate and updates Z, C and O like ADD.

## Memory behavior (#46)

- `LOAD`, `STORE` and `MOV` preserve flags. The existing operand formatting also handles them in `isa_disassemble_2`.
- LOAD/STORE offsets are unsigned 16-bit word offsets. Address overflow fails in decode (stage 2); out-of-range RAM access fails in memory (stage 4), before write-back.
- STORE to `0xFF00` prints the low byte as a character; `0xFF01` prints a signed 32-bit integer. LOAD cannot read these output addresses.

Run the focused checks:

```sh
mkdir -p bin
cc -std=c11 -Wall -Wextra -Isrc/utilities -Isrc/cpu src/utilities/common.c src/cpu/isa.c test/unit-tests/test_isa.c -o bin/test_isa
./bin/test_isa
cc -std=c11 -Wall -Wextra -Isrc/utilities -Isrc/cpu src/utilities/common.c src/cpu/isa.c src/cpu/core.c test/unit-tests/test_programs.c -o bin/test_programs
./bin/test_programs
```
