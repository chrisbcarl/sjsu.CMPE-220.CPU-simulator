#!/bin/sh
# 2026-12-05 - Sriharsha Edukulla - CLI examples, round trips and invalid input (#62)
set -eu
repo=$(cd "$(dirname "$0")/.." && pwd)
scratch=$(mktemp -d "$repo/bin/tool-tests.XXXXXX")
tools_dir=${1:-"$repo/bin"}
assembler="$tools_dir/assembler"
disassembler="$tools_dir/disassembler"

words() {
    awk '{sub(/;.*/, ""); gsub(/[[:space:]]/, ""); if (length($0) == 32 && $0 !~ /[^01]/) print}' "$1"
}

for name in exponentiation/exponential-5 factorial8/factorialof8 fibonacci/fibonacci; do
    base=${name##*/}
    "$assembler" "$repo/test/$name.isa" "$scratch/$base.bin"
    "$disassembler" "$scratch/$base.bin" "$scratch/$base.isa"
    "$assembler" "$scratch/$base.isa" "$scratch/$base.round.bin"
    words "$scratch/$base.bin" > "$scratch/expected"
    words "$scratch/$base.round.bin" > "$scratch/actual"
    cmp "$scratch/expected" "$scratch/actual"

    # Also read the checked-in binaries, including Fibonacci's spaced words/address markers.
    "$disassembler" "$repo/test/$name.bin" "$scratch/$base.original.isa"
    "$assembler" "$scratch/$base.original.isa" "$scratch/$base.original.bin"
    words "$repo/test/$name.bin" > "$scratch/expected"
    words "$scratch/$base.original.bin" > "$scratch/actual"
    cmp "$scratch/expected" "$scratch/actual"

    words "$scratch/$base.bin" > "$scratch/actual"
    cmp "$scratch/expected" "$scratch/actual"
done

cat > "$scratch/legacy.bin" <<'EOF'
0x00000000 ; start
00000000 0000 0000 0000 0000 0000 0000
1: ; end
00000001 0000 0000 0000 0000 0000 0000
EOF
"$disassembler" "$scratch/legacy.bin" "$scratch/legacy.isa"
"$assembler" "$scratch/legacy.isa" "$scratch/legacy.round.bin"
words "$scratch/legacy.bin" > "$scratch/expected"
words "$scratch/legacy.round.bin" > "$scratch/actual"
cmp "$scratch/expected" "$scratch/actual"

cat > "$scratch/limits.isa" <<'EOF'
; keep this comment
start: NOP
LI R0, 0
LUI R15, 65535
LOAD R15, 65535(R0)
STORE 0(R15), R0
MOV R15, R0
ADDI R15, R0, -32768
ADDI R0, R15, 32767
BEQ R0, R15, end
JUMP start
CALL 0xabcdef
JR R15
RET
end: HALT ; keep this too
EOF
"$assembler" "$scratch/limits.isa" "$scratch/limits.bin"
"$disassembler" "$scratch/limits.bin" "$scratch/limits.out.isa"
"$assembler" "$scratch/limits.out.isa" "$scratch/limits.round.bin"
words "$scratch/limits.bin" > "$scratch/expected"
words "$scratch/limits.round.bin" > "$scratch/actual"
cmp "$scratch/expected" "$scratch/actual"
grep -q 'keep this comment' "$scratch/limits.out.isa"
grep -q 'keep this too' "$scratch/limits.out.isa"
grep -q '^BEQ R0, R15, 0xd' "$scratch/limits.out.isa"
grep -q '^CALL 0xabcdef' "$scratch/limits.out.isa"

reject() {
    if "$1" "$scratch/invalid" "$scratch/rejected" > "$scratch/error" 2>&1; then
        printf 'Unexpected success: %s\n' "$2" >&2
        exit 1
    fi
    test ! -e "$scratch/rejected"
    grep -Eq ':1:|:2:' "$scratch/error"
}
for invalid in 'ADD R16, R1, R2' 'ADD 1, R1, R2' 'ADDI R1, R2, 32768' \
    'ADDI R1, R2, -32769' 'LI R1, 65536' 'LI R1, -1' 'LOAD R1, -1(R2)' \
    'LOAD R1, 3 R2' 'STORE 3(R1) R2' 'BEQ R1, R2, missing' 'JUMP 0x1000000' \
    'CALL -1' 'HALT R1' 'UNKNOWN' 'ADD R1, R2' 'LI R1, 99999999999999999999999'; do
    printf '%s\n' "$invalid" > "$scratch/invalid"
    reject "$assembler" "$invalid"
done
printf 'same: NOP\nsame: HALT\n' > "$scratch/invalid"
reject "$assembler" 'duplicate label'
for invalid in '0101' '11111111000000000000000000000000' \
    '0000000000000000000000000000000020' '000000000000000000000000000000000' '4:'; do
    printf '%s\n' "$invalid" > "$scratch/invalid"
    reject "$disassembler" "$invalid"
done

# Errors must not replace an existing output (or the input itself).
printf 'existing output\n' > "$scratch/keep"
if "$assembler" "$scratch/limits.isa" "$scratch/keep" > "$scratch/error" 2>&1; then exit 1; fi
test "$(cat "$scratch/keep")" = 'existing output'
cp "$scratch/limits.isa" "$scratch/same.isa"
if "$assembler" "$scratch/same.isa" "$scratch/same.isa" > "$scratch/error" 2>&1; then exit 1; fi
cmp "$scratch/limits.isa" "$scratch/same.isa"
printf 'Assembler/disassembler: examples, round trips and input checks PASS\n'
