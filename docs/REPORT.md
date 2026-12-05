# sjsu.CMPE-220.CPU-simulator

CPU simulator for SJSU 2026F CMPE 220 System Software instructed by Ishie Eswar. It simulates a simple, custom processor that executes binary code assembled from MIPS-like assembly programs.


# Report Organization
- statement of work
- existing features
- missing features

# Running a program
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