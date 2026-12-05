# sjsu.CMPE-220.CPU-simulator

<!-- 2026-12-04 - Harsha Krishnaswamy - Stack attribution -->

CPU simulator for SJSU 2026F CMPE 220 System Software instructed by Ishie Eswar. It simulates a simple, custom processor that executes binary code compiled from C programs.

[Doxygen API Documentation](https://chrisbcarl.github.io/sjsu.CMPE-220.CPU-simulator)

## CPU Architecture Features

- 32-bit RISC Architecture
  - 32-bit word size
  - R-type, I-type, J-type instructions
  - data-path is unified and shared among all instructions
  - 16 General Purpose Registers (GPR)
  - Link Register (GP R14)
    - implies an instruction stack
  - Stack Register (GP R15)
    - implies a data stack
- Single Cycle
- L1 RAM

## Simulator Features

- input: .bin files with 32-bit words
- output: text log with the memory, register, and telemetry information

## Program Expectations

Well written programs will adhere to the following conventions:

1. `HALT` - terminate a program with this instruction, opcode `0x01`
   - invoke `core_run` with a specified number of cycles if included in a C program.
2. `RAMSIZE` - programs should be under this size
   - `JUMP` outside of this range is guarded against.
   - **WARNING**: if the `RAMSIZE`-th instruction is not `HALT`, the simulation will segfault.

## Project Features

- documentation
- collaborative group effort: no slackers
- unionized (kidding)

# Development Setup

```bash
git clone https://github.com/chrisbcarl/sjsu.CMPE-220.CPU-simulator
cd sjsu.CMPE-220.CPU-simulator
code ./  # launch vscode

# setup custom git user with SJSU email address
git config user.name "First Last"
git config user.email "first.last@sjsu.com"

# setup python virtualenv, requires 3.10+
poetry config virtualenvs.in-project true --local
poetry install
```

# Run

- Windows

```powershell
# dependencies - gnu C for win32
# RUN AS ADMINISTRATOR
Set-ExecutionPolicy -ExecutionPolicy Unrestricted -Scope LocalMachine  # WARNING: run any .ps1 script, dangerous but as a developer you are an adult
Set-ExecutionPolicy Bypass -Scope Process -Force; [System.Net.ServicePointManager]::SecurityProtocol = [System.Net.ServicePointManager]::SecurityProtocol -bor 3072; iex ((New-Object System.Net.WebClient).DownloadString('https://community.chocolatey.org/install.ps1'))
# restart the terminal
choco install mingw -y

# restart the terminal (non-admin)
# build n run
.\build.ps1

wsl make  # alternative
```

- Linux

```bash
# dependencies - gnu C + make
# RUN AS ADMINISTRATOR
sudo apt update -y
sudo apt upgrade -y && sudo shutdown -r now
sudo apt install build-essential -y

# build n run
make -f ./Makefile
```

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
  - `exponential-82.c`, `exponential-5.isa`, `exponential-5.bin`, `src/cpu/core.c`, `src/cpu/isa.c`
- Sriharsha Edukulla
  - `src/cpu/isa.c`, `src/cpu/isa.h`, `docs/isa.md`, `test/isa/test_isa.c`
  - `apps/assembler.c`, `apps/disassembler.c`, `apps/text_io.h`, `test/test_tools.sh`
- Mark Haiko
- `test/isa/test_programs.c`
