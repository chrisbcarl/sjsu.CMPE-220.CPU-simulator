# sjsu.CMPE-220.CPU-simulator

CPU simulator for SJSU 2026F CMPE 220 System Software instructed by Ishie Eswar. It simulates a simple, custom processor that executes binary code assembled from MIPS-like assembly programs.


# Report Organization
- statement of work
- existing features
- missing features

# Running a program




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