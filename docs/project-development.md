# Project Development

## Bootstrap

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

## Build

- Windows

```powershell
# dependencies - gnu C for win32
# RUN AS ADMINISTRATOR
Set-ExecutionPolicy -ExecutionPolicy Unrestricted -Scope LocalMachine  # WARNING: run any .ps1 script, dangerous but as a developer you are an adult
Set-ExecutionPolicy Bypass -Scope Process -Force; [System.Net.ServicePointManager]::SecurityProtocol = [System.Net.ServicePointManager]::SecurityProtocol -bor 3072; iex ((New-Object System.Net.WebClient).DownloadString('https://community.chocolatey.org/install.ps1'))
# restart the terminal
choco install mingw -y

# restart the terminal (non-admin)
# build
.\Makefile.ps1

wsl make  # alternative
```

- Linux

```bash
# dependencies - gnu C + make
# RUN AS ADMINISTRATOR
sudo apt update -y
sudo apt upgrade -y && sudo shutdown -r now
sudo apt install build-essential -y

# build
make -f ./Makefile
make all
make test
make apps
```

## Run

```bash
./bin/main
./bin/main -i ./test/simple/simple.isa
./bin/main -b ./test/simple/simple.bin
./bin/main -b ./test/simple/simple.bin
./bin/main -a 10 -d -b ./test/simple/simple.bin
```
