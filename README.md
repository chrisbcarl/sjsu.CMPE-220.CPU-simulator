# sjsu.CMPE-220.CPU-simulator

CPU simulator for SJSU 2026F CMPE 220 System Software instructed by Ishie Eswar. It simulates a simple, custom processor that executes binary code assembled from MIPS-like assembly programs.

# Documents
- [Project Report](./docs/REPORT.md)
- [Instruction Set Architecture](./docs/isa.md)
- [Doxygen API Documentation](https://chrisbcarl.github.io/sjsu.CMPE-220.CPU-simulator)
- [Project Development Guide](./docs/development.md)

# Quickstart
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


# Project Features

## CPU Architecture

- 32-bit RISC Architecture
    - 32-bit word size
    - R-type, I-type, J-type instructions
    - Single Cycle, data-path is unified and shared among all instructions
    - 16 General Purpose Registers (GPR)
        - Link Register (GP R14), with instruction stack
        - Stack Register (GP R15), with data stack
- L1 RAM

![CPU Architecture Diagram](./docs/imgs/cpu-diagram.png)

## Simulator

- input: .bin files with 32-bit words
- output: core dump with the memory, register, and telemetry information


# TODO
- `[ ]` segmented programs
- `[ ]` assembler and disassembler
- `[ ]` logic based emulation
- `[ ]` l2 cache (RAM)
- `[ ]` forwarding
- `[ ]` functional units, superscaling


# Authors

|Name               |Email                         |Github Username           |Instructions                 |Other Contributions                                                       |
|-------------------|------------------------------|--------------------------|-                            |-----------------------------------------------------                     |
|Chris Carl         |<chris.carl@sjsu.edu>         |chrisbcarl, chriscarl-sjsu|`ADD/LI/LUI/NOT/NEG`         |PM, DevOps, Fetch/Decode/Execute exploration, core_dump, Instructions     |
|Harsha Krishnaswamy|<harsha.krishnaswamy@sjsu.edu>|harshakrishna15           |                             |Example Programs, Instructions                                            |
|Donovan Burk       |<donovan.burk@sjsu.edu>       |ReverseBack2              |                             |Core Diagram, Core Structs, Core Fetch/Decode/Execute/Mem/WB, Instructions|
|Jehu Zepeda-Silva  |<jehu.zepeda-silva@sjsu.edu>  |jehuzepeda-silva-rgb      |`BEQ/BNQ/BLT/BGT/BLE/BGE/CMP`|ISA Definition, Instructions                                              |
|Mark Haiko         |<mark.haiko@sjsu.edu>         |Bageldorf                 |`JMP/JR/CALL/RET`            |Example Programs, Instructions, Instructions                              |
|Sriharsha Edukulla |<sriharsha.edukulla@sjsu.edu> |sriharsha8000             |`SUB/MUL/DIV/ADDI`           |ISA validation, ISA disassembly, Instructions                             |

## AI Disclaimer

The following files are declared to have been partially developed with the use of generative AI:

- Chris Carl
    - `Makefile`
- Jehu Zepeda-Silva
    - `isa.md`, `isa.h`, `isa.c`, `core.c`, `test_program.c`
- Harsha Krishnaswamy
    - `exponential-82.c`, `exponential-5.isa`, `exponential-5.bin`
- Sriharsha Edukulla
    - `src/cpu/isa.c`, `src/cpu/isa.h`, `docs/isa.md`, `test/isa/test_isa.c`
- Mark Haiko
 - `test/isa/test_programs.c`