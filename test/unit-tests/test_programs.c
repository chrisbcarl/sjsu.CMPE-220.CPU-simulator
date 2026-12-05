/*
2026-12-05 - Donovan Burk - Logical operations added
2026-12-04 - Sriharsha Edukulla - LOAD/STORE/MOV programs, memory bounds and output checks (#46)
2026-11-23 - Chris Carl - test_programs.c - added LI, LUI, ADD and test scaffolding
2026-11-25 - Chris Carl - test_programs.c - added ADD variants to test flag generation, all is well
2026-12-02 - Jehu Zepeda-Silva - test_programs.c - BEQ/BNQ/BLT/BGT/BLE/BGE taken/not-taken + signed
cases, BLT loop 2026-12-04 - Jehu Zepeda-Silva - test_programs.c - branch tests end in an explicit
HALT (0x01000000) after the HALT/NOP swap (#74); program_length counts the HALT too (only
program_length words are loaded into RAM) 2026-12-04 - Jehu Zepeda-Silva - test_programs.c - CMP
tests (CMP_TEST + equal-writes-0) 2026-12-04 - Jehu Zepeda-Silva - test_programs.c - LI/LUI keep
flags; BRANCH_TEST now checks Z in every case 2026-12-01 - Sriharsha Edukulla - test_programs.c -
arithmetic and error cases (#40) 2026-12-01 - Chris Carl - test_programs.c - NEG/NOT 2026-12-02 -
Sriharsha Edukulla - test_programs.c - clearer arithmetic test cases 2026-12-02 - Sriharsha Edukulla
- test_programs.c - clearer arithmetic test cases 2026-12-04 - Mark Haiko - test_programs.c -
JUMP/CALL/RET/JR test cases 2026-12-04 - Jehu Zepeda-Silva - test_programs.c - one aligned line per
test in the output 2026-12-04 - Chris Carl - test_programs.c - added NOP and HALT test cases
properly accounting for new sim convention
2026-12-04 - Harsha Krishnaswamy - Stack tests

Build and run from the repository root:
    mkdir -p bin
    cc -std=c11 -Wall -Wextra -Isrc/utilities -Isrc/cpu src/utilities/common.c src/cpu/isa.c
src/cpu/core.c test/unit-tests/test_programs.c -o bin/test_programs
    ./bin/test_programs
*/
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"  // COMMON_BUFFER_0, assert
#include "core.h"
#include "isa.h"

typedef struct test_program {
    const char* program_name;
    bool dump_final_clock;
    bool dump_every_clock;
    size_t program_length;
    uint8_t flags_init;
    uint8_t flags_expected;
    const uint32_t* gprs_init;
    const uint32_t* gprs_expected;
    const uint32_t* program;
    int sim_exit_code_expected;
} test_program;

// reclaim some space, otherwise declaring an array of test_programs is quite verbose
typedef const uint32_t cua_t[];  // const uint32_t[]
#define REG_INIT [0x0] = 0, [0x1] = 0, [0x2] = 0, [0x3] = 0, [0x4] = 0, [0x5] = 0, [0x6] = 0, [0x7] = 0, [0x8] = 0, [0x9] = 0, [0xa] = 0, [0xb] = 0, [0xc] = 0, [0xd] = 0, [0xe] = 0, [0xf] = 0
#define INSTR_INIT [0x0] = 0, [0x1] = 0, [0x2] = 0, [0x3] = 0, [0x4] = 0, [0x5] = 0, [0x6] = 0, [0x7] = 0, [0x8] = 0, [0x9] = 0, [0xa] = 0, [0xb] = 0, [0xc] = 0, [0xd] = 0, [0xe] = 0, [0xf] = 0
#define nZnCnO ((!FLAG_Z) | (!FLAG_C) | (!FLAG_O))
#define nZnCO ((!FLAG_Z) | (!FLAG_C) | FLAG_O)
#define nZCnO ((!FLAG_Z) | FLAG_C | (!FLAG_O))
#define nZCO ((!FLAG_Z) | FLAG_C | FLAG_O)
#define ZnCnO (FLAG_Z | (!FLAG_C) | (!FLAG_O))
#define ZnCO (FLAG_Z | (!FLAG_C) | FLAG_O)
#define ZCnO (FLAG_Z | FLAG_C | (!FLAG_O))
#define ZCO (FLAG_Z | FLAG_C | FLAG_O)

/* Branch test: R1 = a, R2 = b, then
 *      0: LI  R3, 0x600D
 *      1: Bxx R1, R2, 3      (branch over the next instruction)
 *      2: LI  R3, 0xBAD      (only runs if the branch is NOT taken)
 *      3: HALT           (explicit 0x01000000: since #74, 0x00000000 is NOP, not HALT)
 * R3 ends as 0x600D if taken, 0xBAD if not.
 * Flags: Z = (a == b) whether taken or not. LI does not change flags (ISA flags '-'), so the
 *        branch's Z survives the LI at address 2. BRANCH_FLAGS_TEST also checks C and O are
 * untouched.
 */
#define BRANCH_TEST(name, opcode, a, b, taken, expected_exit_code)            \
    {name, false, false, 4, nZnCnO, ((a) == (b)) ? ZnCnO : nZnCnO,            \
     (cua_t){REG_INIT, [1] = (a), [2] = (b)},                                 \
     (cua_t){REG_INIT, [1] = (a), [2] = (b), [3] = (taken) ? 0x600D : 0xBAD}, \
     (cua_t){INSTR_INIT, [0] = 0x4330600D, [1] = ((uint32_t)(opcode) << ISA_OPCODE_SHIFT) | 0x00120003, [2] = 0x43300BAD, [3] = 0x01000000}, expected_exit_code}

/* Branch flags test: the branch is the only instruction, 0: Bxx R1, R2, 1 (target = next address,
 * so taken or not, HALT at address 1 is next). Starts with C and O set: branches must only change
 * Z. Z = (a == b), C and O stay set.
 */
#define BRANCH_FLAGS_TEST(name, opcode, a, b, expected_exit_code) \
    {name, false, false, 2, nZCO, ((a) == (b)) ? ZCO : nZCO,      \
     (cua_t){REG_INIT, [1] = (a), [2] = (b)},                     \
     (cua_t){REG_INIT, [1] = (a), [2] = (b)},                     \
     (cua_t){INSTR_INIT, [0] = ((uint32_t)(opcode) << ISA_OPCODE_SHIFT) | 0x00120001, [1] = 0x01000000}, expected_exit_code}

/* CMP test: R1 = a, R2 = b, R3 = 0xBAD (proves CMP overwrites it), then
 *      0: CMP R3, R1, R2     R3 = (a != b) ? 1 : 0
 *      1: HALT
 * Starts with C and O high: CMP must only change Z (Z = a == b).
 * NOTE: when a == b the expected R3 is 0, which load_run_test skips; "CMP(2, 2) writes 0" covers
 * that.
 */
#define CMP_TEST(name, a, b, expected_exit_code)                          \
    {name, false, false, 2, nZCO, ((a) == (b)) ? ZCO : nZCO,              \
     (cua_t){REG_INIT, [1] = (a), [2] = (b), [3] = 0xBAD},                \
     (cua_t){REG_INIT, [1] = (a), [2] = (b), [3] = ((a) != (b)) ? 1 : 0}, \
     (cua_t){INSTR_INIT, [0] = 0x70312000, [1] = 0x01000000}, expected_exit_code}

#pragma GCC diagnostic ignored "-Woverride-init"

void load_run_test(const test_program* tp) {
    // reset
    core_reset();  // better to simply reset than to load and unload the core all the time
    // load
    for (size_t i = 0; i < tp->program_length; i++) {
        RAM[i] = tp->program[i];
    }
    // init
    set_flags(tp->flags_init);
    for (size_t i = 0; i < ISA_NUM_GPRS; i++) {
        set_register_value(i, tp->gprs_init[i]);
    }
    // run
    int res = core_run(tp->program_length, tp->dump_final_clock, tp->dump_every_clock, true, 3);
    assert(res == tp->sim_exit_code_expected, "'%s' failed to run!\n", tp->program_name);
    // test
    for (size_t i = 0; i < ISA_NUM_GPRS; i++) {
        uint32_t expected = tp->gprs_expected[i];
        uint32_t value = get_register_value(i);
        // Zero results and registers that should stay unchanged matter too.
        assert(value == expected, "'%s' R%lu expected 0x%x, encountered 0x%x!\n", tp->program_name,
               i, expected, value);
    }
    assert(get_flags() == tp->flags_expected, "'%s' FLAGS expected 0x%x, encountered 0x%x!\n",
           tp->program_name, tp->flags_expected, get_flags());
}

static void test_memory_access(void) {
    core_reset();
    RAM[0] = 0x41120002;  // STORE 2(R1), R2
    RAM[1] = 0x40310002;  // LOAD R3, 2(R1)
    RAM[2] = 0x43400009;  // LI R4, 9
    RAM[3] = 0x71534000;  // ADD R5, R3, R4
    set_register_value(1, RAMSIZE - 3);
    set_register_value(2, 0x12345678);
    set_register_value(3, 99);
    set_flags(ZCO);

    assert(core_cycle() == 0, "STORE to the last RAM word failed!\n");
    assert(RAM[RAMSIZE - 1] == 0x12345678, "STORE wrote the wrong value!\n");
    assert(get_register_value(1) == RAMSIZE - 3 && get_register_value(2) == 0x12345678,
           "STORE changed its registers!\n");
    assert(get_flags() == ZCO, "STORE changed flags!\n");

    // The next fetch must not repeat the previous STORE.
    RAM[RAMSIZE - 1] = 0;
    assert(core_cycle() == 0, "LOAD from the last RAM word failed!\n");
    assert(get_register_value(3) == 0, "LOAD failed to replace a register with zero!\n");
    assert(get_flags() == ZCO, "LOAD changed flags!\n");
    assert(core_cycle() == 0 && core_cycle() == 0, "Instructions after LOAD failed!\n");
    assert(get_register_value(4) == 9 && get_register_value(5) == 9,
           "Stale memory controls affected LI/ADD!\n");
    assert(RAM[RAMSIZE - 1] == 0, "LI/ADD changed data memory!\n");

    // Address zero is valid data memory too.
    core_reset();
    RAM[0] = 0x40310000;  // LOAD R3, 0(R1), with R1 = 0
    assert(core_cycle() == 0 && get_register_value(3) == 0x40310000, "LOAD at address zero failed!\n");
    core_reset();
    RAM[0] = 0x41120000;  // STORE 0(R1), R2
    assert(core_cycle() == 0 && RAM[0] == 0, "STORE of zero at address zero failed!\n");

    // LOAD may replace its own base; STORE may use one register for both inputs.
    core_reset();
    RAM[0] = 0x40110000;  // LOAD R1, 0(R1)
    RAM[100] = 42;
    set_register_value(1, 100);
    assert(core_cycle() == 0 && get_register_value(1) == 42, "LOAD overwrote its base too early!\n");
    core_reset();
    RAM[0] = 0x41110000;  // STORE 0(R1), R1
    set_register_value(1, 100);
    assert(core_cycle() == 0 && RAM[100] == 100 && get_register_value(1) == 100,
           "STORE with a shared base/source failed!\n");
    printf("  Memory: first/last word, zero loads and shared registers PASS\n");
}

static void test_memory_errors(void) {
    const struct {
        const char* name;
        uint32_t word, base;
        int stage;
    } cases[] = {
        {"LOAD past RAM", 0x40310000, RAMSIZE, 4},
        {"STORE past RAM", 0x41120000, RAMSIZE, 4},
        {"LOAD at UINT32_MAX", 0x40310000, UINT32_MAX, 4},
        {"STORE at UINT32_MAX", 0x41120000, UINT32_MAX, 4},
        {"LOAD address wraps", 0x40310001, UINT32_MAX, 2},
        {"STORE address wraps", 0x41120001, UINT32_MAX, 2},
        {"LOAD offset 65535", 0x4031FFFF, 0, 4},
        {"STORE offset 65535", 0x4112FFFF, 0, 4},
        {"LOAD from character output", 0x40310000, MMIO_PUTCHAR, 4},
        {"LOAD from integer output", 0x40310000, MMIO_PUTINT, 4},
        {"STORE to unmapped output", 0x41120000, MMIO_PUTINT + 1, 4},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        core_reset();
        RAM[0] = cases[i].word;
        RAM[RAMSIZE - 1] = 77;
        set_register_value(1, cases[i].base);
        set_register_value(2, 42);
        set_register_value(3, 99);
        set_flags(ZCO);
        assert(core_cycle() == cases[i].stage, "%s did not fail at stage %d!\n", cases[i].name, cases[i].stage);
        assert(get_register_value(1) == cases[i].base && get_register_value(2) == 42 &&
                   get_register_value(3) == 99 && get_flags() == ZCO,
               "%s changed registers or flags!\n", cases[i].name);
        assert(RAM[0] == cases[i].word && RAM[RAMSIZE - 1] == 77, "%s changed RAM!\n", cases[i].name);
    }
    printf("  Memory: out-of-range and overflowing addresses PASS\n");
}

static void test_output_store(uint32_t address, uint32_t value) {
    core_reset();
    RAM[0] = 0x41120000;  // STORE 0(R1), R2, followed by NOP
    set_register_value(1, address);
    set_register_value(2, value);
    set_flags(ZCO);
    assert(core_cycle() == 0 && core_cycle() == 0, "Output STORE/NOP failed!\n");
    assert(get_register_value(1) == address && get_register_value(2) == value,
           "Output STORE changed its registers!\n");
    assert(get_flags() == ZCO && RAM[0] == 0x41120000, "Output STORE changed flags or RAM!\n");
}

static void test_instruction_errors(void) {
    core_reset();
    RAM[0] = 0x74312000;  // DIV R3, R1, R2, with R2 = 0
    set_register_value(1, 10);
    set_register_value(3, 99);
    set_flags(ZCO);
    assert(core_cycle() == 3, "Division by zero should fail in execute!\n");
    assert(get_register_value(3) == 99 && get_flags() == ZCO, "Failed DIV changed state!\n");

    /**
     * @author Harsha Krishnaswamy
     */

    core_reset();
    RAM[0] = 0x21300000;  // POP R3
    set_register_value(3, 99);
    set_flags(ZCO);

    assert(core_cycle() == 2, "POP on an empty stack should fail in decode!\n");
    assert(get_register_value(ISA_REG_SP) == RAMSIZE && get_register_value(3) == 99 &&
               get_flags() == ZCO,
           "Failed POP changed SP, R3, or flags!\n");

    // A shared instruction number must not turn NEG/BLT into an ALU .
    // TODO: @sriharsha8000 check if this still makes sense to hold onto for branching
    // 0x51310000 (NEG was in this group, but it usese the ALU path just fine)
    // 0xF2310000 (BLT was in this group, "BLT is not SUB" is covered by the BRANCH_TEST programs
    // above.) const uint32_t other_groups[] = {}; for (size_t i = 0; i < sizeof(other_groups) /
    // sizeof(other_groups[0]); i++) {
    //     core_reset();
    //     RAM[0] = other_groups[i];
    //     set_register_value(3, 99);
    //     set_flags(ZCO);
    //     assert(core_cycle() == 2, "An unsupported opcode group reached the arithmetic path!\n");
    //     assert(get_register_value(3) == 99 && get_flags() == ZCO, "Unsupported instruction
    //     changed state!\n");
    // }
}

int main(void) {
    /**
     * @author Chris Carl
     * The intention of this is, write VERY SMALL test programs that utilize all of the instructions
     * you've just added. It's also a way to test flag results at the end of these programs.
     */
    fprintf(stdout, "test_programs\n");

    // TODO: add new test programs here!

    /** @author Harsha Krishnaswamy */
    const test_program tps[] = {
        {
            "PUSH/POP restore values in reverse order",
            false,
            false,
            5,
            ZCO,
            ZCO,
            (cua_t){REG_INIT, [1] = 0x12345678, [2] = 0xFEDCBA98, [ISA_REG_SP] = RAMSIZE},
            (cua_t){REG_INIT, [1] = 0x12345678, [2] = 0xFEDCBA98, [3] = 0xFEDCBA98,
                    [4] = 0x12345678, [ISA_REG_SP] = RAMSIZE},
            (cua_t){
                [0] = 0x20100000,  // PUSH R1
                [1] = 0x20200000,  // PUSH R2
                [2] = 0x21300000,  // POP R3
                [3] = 0x21400000,  // POP R4
                [4] = 0x01000000,  // HALT
            },
            0,
        },
        // Chris Carl's very first program ever. It's a miracle how all of this just works...
        {
            "LI-LUI-ADD",
            true,
            false,
            3,
            nZnCnO,
            nZnCnO,  // name, core dump on final clock, core dump each clock, instruction count, init flags, expected flags
            (cua_t){
                // gpr init
                REG_INIT,  // fills in [0xi] = 0
            },
            (cua_t){
                // gpr expected
                REG_INIT,          // [0xi] = 0, overriden just below
                [1] = 0xDEADBEEF,  // R1
                [2] = 0x0000BEEF,  // R2
                [3] = 0xDEAD0000,  // R3
            },
            (cua_t){
                // binary instructions
                INSTR_INIT,        // [0xi] = 0, overriden just below
                [0] = 0x4320BEEF,  // LI R2, "0x0000 BEEF"
                [1] = 0x4430DEAD,  // LUI R3, "0xDEAD 0000"
                [2] = 0x71123000,  // ADD R1, R2, R3 - "0x0000 BEEF" + "0xDEAD 0000" = "0xDEAD BEEF"
            },
            0,  // expected simulator exit code
        },

        // NOP - expected runaway, -2
        {"NOP", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT}, (cua_t){REG_INIT},
         (cua_t){
             INSTR_INIT,
             [0] = 0x00000000,
         },
         -2},  // RUNAWAY is -2

        // HALT - simulator is supposed to terminate, -1
        {"HALT", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT}, (cua_t){REG_INIT},
         (cua_t){
             INSTR_INIT,
             [0] = 0x01000000,
         },
         -1},  // TERMINATED is -1

        // LI/LUI
        {"LI R2, 0xBEEF", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT}, (cua_t){REG_INIT, [2] = 0x0000BEEF},
         (cua_t){INSTR_INIT, [0] = 0x4320BEEF}, 0},
        {"LUI R3, 0xDEAD", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT}, (cua_t){REG_INIT, [3] = 0xDEAD0000},
         (cua_t){INSTR_INIT, [0] = 0x4430DEAD}, 0},

        // NOT - pure logical, only Z flag can go high (using NEG test cases to demonstrate)
        {"NEG", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [1] = 0x1}, (cua_t){REG_INIT, [1] = 0xFFFFFFFE},
         (cua_t){
             INSTR_INIT,
             [0] = 0x50110000,
         },
         0},
        {"NEG", false, false, 1, nZnCnO, ZnCnO,
         (cua_t){REG_INIT, [1] = 0xFFFFFFFF}, (cua_t){REG_INIT, [1] = 0x0},
         (cua_t){
             INSTR_INIT,
             [0] = 0x50110000,
         },
         0},  // the ONLY Z case.
        {"NEG", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [1] = 69}, (cua_t){REG_INIT, [1] = ~(uint32_t)(69)},
         (cua_t){
             INSTR_INIT,
             [0] = 0x50110000,
         },
         0},
        {"NEG", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [1] = 0x0}, (cua_t){REG_INIT, [1] = 0xFFFFFFFF},
         (cua_t){
             INSTR_INIT,
             [0] = 0x50110000,
         },
         0},
        {"NEG", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [1] = 0x80000000}, (cua_t){REG_INIT, [1] = 0x7FFFFFFF},
         (cua_t){
             INSTR_INIT,
             [0] = 0x50110000,
         },
         0},
        {"NEG", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [1] = 0x7FFFFFFF}, (cua_t){REG_INIT, [1] = 0x80000000},
         (cua_t){
             INSTR_INIT,
             [0] = 0x50110000,
         },
         0},

        // NEG - 2's complement, aka invert + 1
        {"NEG", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [1] = 0x1}, (cua_t){REG_INIT, [1] = 0xFFFFFFFF},
         (cua_t){
             INSTR_INIT,
             [0] = 0x51110000,
         },
         0},
        {"NEG", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [1] = 0xFFFFFFFF}, (cua_t){REG_INIT, [1] = 0x1},
         (cua_t){
             INSTR_INIT,
             [0] = 0x51110000,
         },
         0},
        {"NEG", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [1] = 69}, (cua_t){REG_INIT, [1] = (uint32_t)(-69)},
         (cua_t){
             INSTR_INIT,
             [0] = 0x51110000,
         },
         0},
        {"NEG", false, false, 1, nZnCnO, ZCnO,  // inverting a 0 gets you 0xF, adding 1 carries
         (cua_t){REG_INIT, [1] = 0x0}, (cua_t){REG_INIT, [1] = 0x0},
         (cua_t){
             INSTR_INIT,
             [0] = 0x51110000,
         },
         0},
        {"NEG", false, false, 1, nZnCnO, nZnCO,  // inverting a 0x80 gets you 0x7F, adding 1 results in signed overflows
         (cua_t){REG_INIT, [1] = 0x80000000}, (cua_t){REG_INIT, [1] = 0x80000000},
         (cua_t){
             INSTR_INIT,
             [0] = 0x51110000,
         },
         0},
        {"NEG", false, false, 1, nZnCnO, nZnCnO,  // inverting a 0x7F gets you 0x80, adding 1 changes nothing
         (cua_t){REG_INIT, [1] = 0x7FFFFFFF}, (cua_t){REG_INIT, [1] = 0x80000001},
         (cua_t){
             INSTR_INIT,
             [0] = 0x51110000,
         },
         0},

        // ADD R3, R1, R2 - normal, no flags
        {"ADD(1+2)", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [1] = 0x1, [2] = 0x2}, (cua_t){REG_INIT, [1] = 0x1, [2] = 0x2, [3] = 0x3},
         (cua_t){
             INSTR_INIT,
             [0] = 0x71312000,
         },
         0},
        {"ADD(1+2)-swap", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [2] = 0x1, [1] = 0x2}, (cua_t){REG_INIT, [2] = 0x1, [1] = 0x2, [3] = 0x3},
         (cua_t){
             INSTR_INIT,
             [0] = 0x71312000,
         },
         0},

        // ADD R3, R1, R2 - create 0, expect ZO
        {"ADD(1+-1)", false, false, 1, nZnCnO, ZCnO,
         (cua_t){REG_INIT, [1] = 0x1, [2] = 0xFFFFFFFF}, (cua_t){REG_INIT, [1] = 0x1, [2] = 0xFFFFFFFF, [3] = 0x0},
         (cua_t){
             INSTR_INIT,
             [0] = 0x71312000,
         },
         0},
        {"ADD(1+-1)-swap", false, false, 1, nZnCnO, ZCnO,
         (cua_t){REG_INIT, [2] = 0x1, [1] = 0xFFFFFFFF}, (cua_t){REG_INIT, [2] = 0x1, [1] = 0xFFFFFFFF, [3] = 0x0},
         (cua_t){
             INSTR_INIT,
             [0] = 0x71312000,
         },
         0},
        {"ADD(-1+1)", false, false, 1, nZnCnO, ZCnO,
         (cua_t){REG_INIT, [1] = 0xFFFFFFFF, [2] = 0x1}, (cua_t){REG_INIT, [1] = 0xFFFFFFFF, [2] = 0x1, [3] = 0x0},
         (cua_t){
             INSTR_INIT,
             [0] = 0x71312000,
         },
         0},
        {"ADD(-1+1)-swap", false, false, 1, nZnCnO, ZCnO,
         (cua_t){REG_INIT, [2] = 0xFFFFFFFF, [1] = 0x1}, (cua_t){REG_INIT, [2] = 0xFFFFFFFF, [1] = 0x1, [3] = 0x0},
         (cua_t){
             INSTR_INIT,
             [0] = 0x71312000,
         },
         0},

        // ADD R3, R1, R2 - 2 positive, go negative, expect O
        {"ADD(0x7F+1)", false, false, 1, nZnCnO, nZnCO,
         (cua_t){REG_INIT, [1] = 0x7FFFFFFF, [2] = 0x1}, (cua_t){REG_INIT, [1] = 0x7FFFFFFF, [2] = 0x1, [3] = 0x80000000},
         (cua_t){
             INSTR_INIT,
             [0] = 0x71312000,
         },
         0},
        {"ADD(0x7F+1)-swap", false, false, 1, nZnCnO, nZnCO,
         (cua_t){REG_INIT, [2] = 0x7FFFFFFF, [1] = 0x1}, (cua_t){REG_INIT, [2] = 0x7FFFFFFF, [1] = 0x1, [3] = 0x80000000},
         (cua_t){
             INSTR_INIT,
             [0] = 0x71312000,
         },
         0},
        {"ADD(0x7F+0x7F)", false, false, 1, nZnCnO, nZnCO,
         (cua_t){REG_INIT, [1] = 0x7FFFFFFF, [2] = 0x7FFFFFFF}, (cua_t){REG_INIT, [1] = 0x7FFFFFFF, [2] = 0x7FFFFFFF, [3] = 0xFFFFFFFE},
         (cua_t){
             INSTR_INIT,
             [0] = 0x71312000,
         },
         0},

        // ADD R3, R1, R2 - 1 negative, 1 positive, go positive, expect C
        {"ADD(-1+2)", false, false, 1, nZnCnO, nZCnO,
         (cua_t){REG_INIT, [1] = 0xFFFFFFFF, [2] = 0x2}, (cua_t){REG_INIT, [1] = 0xFFFFFFFF, [2] = 0x2, [3] = 0x1},
         (cua_t){
             INSTR_INIT,
             [0] = 0x71312000,
         },
         0},
        {"ADD(-1+2)-swap", false, false, 1, nZnCnO, nZCnO,
         (cua_t){REG_INIT, [2] = 0xFFFFFFFF, [1] = 0x2}, (cua_t){REG_INIT, [2] = 0xFFFFFFFF, [1] = 0x2, [3] = 0x1},
         (cua_t){
             INSTR_INIT,
             [0] = 0x71312000,
         },
         0},

        // ADD R3, R1, R2 - 1 negative, 1 positive, go negative, expect nothing
        {"ADD(-2+1)", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [1] = 0xFFFFFFFE, [2] = 0x1}, (cua_t){REG_INIT, [1] = 0xFFFFFFFE, [2] = 0x1, [3] = 0xFFFFFFFF},
         (cua_t){
             INSTR_INIT,
             [0] = 0x71312000,
         },
         0},
        {"ADD(-2+1)-swap", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [2] = 0xFFFFFFFE, [1] = 0x1}, (cua_t){REG_INIT, [2] = 0xFFFFFFFE, [1] = 0x1, [3] = 0xFFFFFFFF},
         (cua_t){
             INSTR_INIT,
             [0] = 0x71312000,
         },
         0},

         // Logical Operations
         {"AND R2, R4, R8", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [4] = 0xC, [8] = 0xA},
         (cua_t){REG_INIT, [2] = 0x8, [4] = 0xC, [8] = 0xA},
         (cua_t){
             INSTR_INIT,
             [0] = 0x79248000,
         },
         0},

         {"AND -> zero", false, false, 1, nZCO, ZCO,
         (cua_t){REG_INIT, [2] = 99, [4] = 0xAAAAAAAA, [8] = 0x55555555},
         (cua_t){REG_INIT, [4] = 0xAAAAAAAA, [8] = 0x55555555},
         (cua_t){INSTR_INIT, [0] = 0x79248000},
         0},

        {"OR R2, R4, R8", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [4] = 0xC, [8] = 0xA},
         (cua_t){REG_INIT, [2] = 0xE, [4] = 0xC, [8] = 0xA},
         (cua_t){
             INSTR_INIT,
             [0] = 0x7A248000,
         },
         0},

         {"OR high bit with zero -> high bit, Z cleared", false, false, 1, ZCO, nZCO,
         (cua_t){REG_INIT, [4] = 0x80000000},
         (cua_t){REG_INIT, [2] = 0x80000000, [4] = 0x80000000},
         (cua_t){INSTR_INIT, [0] = 0x7A248000},
         0},

        {"XOR R2, R4, R8", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [4] = 0xC, [8] = 0xA},
         (cua_t){REG_INIT, [2] = 0x6, [4] = 0xC, [8] = 0xA},
         (cua_t){
             INSTR_INIT,
             [0] = 0x7B248000,
         },
         0},

         {"XOR identical values -> zero", false, false, 1, nZCO, ZCO,
         (cua_t){REG_INIT, [2] = 99, [4] = 0xFFFFFFFF, [8] = 0xFFFFFFFF},
         (cua_t){REG_INIT, [4] = 0xFFFFFFFF, [8] = 0xFFFFFFFF},
         (cua_t){INSTR_INIT, [0] = 0x7B248000},
         0},

         {"XOR two-register swap", false, false, 3, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [6] = 0xA, [9] = 0xC},
         (cua_t){REG_INIT, [6] = 0xC, [9] = 0xA},
         (cua_t){
             INSTR_INIT,
             [0] = 0x7B669000,  // XOR R6, R6, R9
             [1] = 0x7B996000,  // XOR R9, R9, R6
             [2] = 0x7B696000,  // XOR R6, R9, R6
         },
         0},

        {"SL R2, R4, R8", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [4] = 0x3, [8] = 0x2},
         (cua_t){REG_INIT, [2] = 0xC, [4] = 0x3, [8] = 0x2},
         (cua_t){
             INSTR_INIT,
             [0] = 0x7C248000,
         },
         0},

         {"SL 0x800 << 31 -> zero", false, false, 1, nZCO, ZCO,
         (cua_t){REG_INIT, [2] = 99, [4] = 0x800, [8] = 31},
         (cua_t){REG_INIT, [4] = 0x800, [8] = 31},
         (cua_t){INSTR_INIT, [0] = 0x7C248000},
         0},

        {"SLA R2, R4, R8", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [4] = 0xFFFFFFFE, [8] = 0x1},
         (cua_t){REG_INIT, [2] = 0xFFFFFFFC, [4] = 0xFFFFFFFE, [8] = 0x1},
         (cua_t){
             INSTR_INIT,
             [0] = 0x7E248000,
         },
         0},

         {"SLA high bit << 1 -> zero", false, false, 1, nZCO, ZCO,
         (cua_t){REG_INIT, [2] = 99, [4] = 0x80000000, [8] = 1},
         (cua_t){REG_INIT, [4] = 0x80000000, [8] = 1},
         (cua_t){INSTR_INIT, [0] = 0x7E248000},
         0},

        {"SLA shift by zero -> unchanged", false, false, 1, ZCO, nZCO,
         (cua_t){REG_INIT, [4] = 0xFFFFFFFF},
         (cua_t){REG_INIT, [2] = 0xFFFFFFFF, [4] = 0xFFFFFFFF},
         (cua_t){INSTR_INIT, [0] = 0x7E248000},
         0},

        {"SR R2, R4, R8", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [4] = 0x80000000, [8] = 0x1},
         (cua_t){REG_INIT, [2] = 0x40000000, [4] = 0x80000000, [8] = 0x1},
         (cua_t){
             INSTR_INIT,
             [0] = 0x7D248000,
         },
         0},

         {"SR all ones >> 31 -> 1", false, false, 1, ZCO, nZCO,
         (cua_t){REG_INIT, [4] = 0xFFFFFFFF, [8] = 31},
         (cua_t){REG_INIT, [2] = 1, [4] = 0xFFFFFFFF, [8] = 31},
         (cua_t){INSTR_INIT, [0] = 0x7D248000},
         0},

        {"SR 1 >> 31 -> zero", false, false, 1, nZCO, ZCO,
         (cua_t){REG_INIT, [2] = 99, [4] = 1, [8] = 31},
         (cua_t){REG_INIT, [4] = 1, [8] = 31},
         (cua_t){INSTR_INIT, [0] = 0x7D248000},
         0},

        {"SRA R2, R4, R8", false, false, 1, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [4] = 0x80000000, [8] = 0x1},
         (cua_t){REG_INIT, [2] = 0xC0000000, [4] = 0x80000000, [8] = 0x1},
         (cua_t){
             INSTR_INIT,
             [0] = 0x7F248000,
         },
         0},

         {"SRA negative >> 31 -> all ones", false, false, 1, ZCO, nZCO,
         (cua_t){REG_INIT, [4] = 0x80000000, [8] = 31},
         (cua_t){REG_INIT, [2] = 0xFFFFFFFF, [4] = 0x80000000, [8] = 31},
         (cua_t){INSTR_INIT, [0] = 0x7F248000},
         0},

        {"SRA positive >> 31 -> zero", false, false, 1, nZCO, ZCO,
         (cua_t){REG_INIT, [2] = 99, [4] = 0x7FFFFFFF, [8] = 31},
         (cua_t){REG_INIT, [4] = 0x7FFFFFFF, [8] = 31},
         (cua_t){INSTR_INIT, [0] = 0x7F248000},
         0},

        // BEQ R1, R2: taken -> R3 = 0x600D, not taken -> R3 = 0xBAD
        BRANCH_TEST("BEQ(1, 2)", OP_BEQ, 0x1, 0x2, false, 0),
        BRANCH_TEST("BEQ(2, 2)", OP_BEQ, 0x2, 0x2, true, 0),
        BRANCH_TEST("BEQ(2, 1)", OP_BEQ, 0x2, 0x1, false, 0),
        BRANCH_TEST("BEQ(-1, 1)", OP_BEQ, 0xFFFFFFFF, 0x1, false, 0),
        BRANCH_TEST("BEQ(1, -1)", OP_BEQ, 0x1, 0xFFFFFFFF, false, 0),
        BRANCH_TEST("BEQ(-2147483648, 2147483647)", OP_BEQ, 0x80000000, 0x7FFFFFFF, false, 0),
        // BNQ R1, R2: taken -> R3 = 0x600D, not taken -> R3 = 0xBAD
        BRANCH_TEST("BNQ(1, 2)", OP_BNQ, 0x1, 0x2, true, 0),
        BRANCH_TEST("BNQ(2, 2)", OP_BNQ, 0x2, 0x2, false, 0),
        BRANCH_TEST("BNQ(2, 1)", OP_BNQ, 0x2, 0x1, true, 0),
        BRANCH_TEST("BNQ(-1, 1)", OP_BNQ, 0xFFFFFFFF, 0x1, true, 0),
        BRANCH_TEST("BNQ(1, -1)", OP_BNQ, 0x1, 0xFFFFFFFF, true, 0),
        BRANCH_TEST("BNQ(-2147483648, 2147483647)", OP_BNQ, 0x80000000, 0x7FFFFFFF, true, 0),
        // BLT R1, R2: taken -> R3 = 0x600D, not taken -> R3 = 0xBAD
        BRANCH_TEST("BLT(1, 2)", OP_BLT, 0x1, 0x2, true, 0),
        BRANCH_TEST("BLT(2, 2)", OP_BLT, 0x2, 0x2, false, 0),
        BRANCH_TEST("BLT(2, 1)", OP_BLT, 0x2, 0x1, false, 0),
        BRANCH_TEST("BLT(-1, 1)", OP_BLT, 0xFFFFFFFF, 0x1, true, 0),
        BRANCH_TEST("BLT(1, -1)", OP_BLT, 0x1, 0xFFFFFFFF, false, 0),
        BRANCH_TEST("BLT(-2147483648, 2147483647)", OP_BLT, 0x80000000, 0x7FFFFFFF, true, 0),
        // BGT R1, R2: taken -> R3 = 0x600D, not taken -> R3 = 0xBAD
        BRANCH_TEST("BGT(1, 2)", OP_BGT, 0x1, 0x2, false, 0),
        BRANCH_TEST("BGT(2, 2)", OP_BGT, 0x2, 0x2, false, 0),
        BRANCH_TEST("BGT(2, 1)", OP_BGT, 0x2, 0x1, true, 0),
        BRANCH_TEST("BGT(-1, 1)", OP_BGT, 0xFFFFFFFF, 0x1, false, 0),
        BRANCH_TEST("BGT(1, -1)", OP_BGT, 0x1, 0xFFFFFFFF, true, 0),
        BRANCH_TEST("BGT(-2147483648, 2147483647)", OP_BGT, 0x80000000, 0x7FFFFFFF, false, 0),
        // BLE R1, R2: taken -> R3 = 0x600D, not taken -> R3 = 0xBAD
        BRANCH_TEST("BLE(1, 2)", OP_BLE, 0x1, 0x2, true, 0),
        BRANCH_TEST("BLE(2, 2)", OP_BLE, 0x2, 0x2, true, 0),
        BRANCH_TEST("BLE(2, 1)", OP_BLE, 0x2, 0x1, false, 0),
        BRANCH_TEST("BLE(-1, 1)", OP_BLE, 0xFFFFFFFF, 0x1, true, 0),
        BRANCH_TEST("BLE(1, -1)", OP_BLE, 0x1, 0xFFFFFFFF, false, 0),
        BRANCH_TEST("BLE(-2147483648, 2147483647)", OP_BLE, 0x80000000, 0x7FFFFFFF, true, 0),
        // BGE R1, R2: taken -> R3 = 0x600D, not taken -> R3 = 0xBAD
        BRANCH_TEST("BGE(1, 2)", OP_BGE, 0x1, 0x2, false, 0),
        BRANCH_TEST("BGE(2, 2)", OP_BGE, 0x2, 0x2, true, 0),
        BRANCH_TEST("BGE(2, 1)", OP_BGE, 0x2, 0x1, true, 0),
        BRANCH_TEST("BGE(-1, 1)", OP_BGE, 0xFFFFFFFF, 0x1, false, 0),
        BRANCH_TEST("BGE(1, -1)", OP_BGE, 0x1, 0xFFFFFFFF, true, 0),
        BRANCH_TEST("BGE(-2147483648, 2147483647)", OP_BGE, 0x80000000, 0x7FFFFFFF, false, 0),

        // branch flags: Z = (R1 == R2), C and O untouched
        BRANCH_FLAGS_TEST("BEQ-flags(2, 2)", OP_BEQ, 0x2, 0x2, 0),
        BRANCH_FLAGS_TEST("BEQ-flags(1, 2)", OP_BEQ, 0x1, 0x2, 0),
        BRANCH_FLAGS_TEST("BNQ-flags(2, 2)", OP_BNQ, 0x2, 0x2, 0),
        BRANCH_FLAGS_TEST("BNQ-flags(1, 2)", OP_BNQ, 0x1, 0x2, 0),
        BRANCH_FLAGS_TEST("BLT-flags(2, 2)", OP_BLT, 0x2, 0x2, 0),
        BRANCH_FLAGS_TEST("BLT-flags(1, 2)", OP_BLT, 0x1, 0x2, 0),
        BRANCH_FLAGS_TEST("BGT-flags(2, 2)", OP_BGT, 0x2, 0x2, 0),
        BRANCH_FLAGS_TEST("BGT-flags(1, 2)", OP_BGT, 0x1, 0x2, 0),
        BRANCH_FLAGS_TEST("BLE-flags(2, 2)", OP_BLE, 0x2, 0x2, 0),
        BRANCH_FLAGS_TEST("BLE-flags(1, 2)", OP_BLE, 0x1, 0x2, 0),
        BRANCH_FLAGS_TEST("BGE-flags(2, 2)", OP_BGE, 0x2, 0x2, 0),
        BRANCH_FLAGS_TEST("BGE-flags(1, 2)", OP_BGE, 0x1, 0x2, 0),

        // CMP R3, R1, R2: R3 = (R1 != R2) ? 1 : 0, Z = (R1 == R2), C and O untouched
        CMP_TEST("CMP(1, 2)", 0x1, 0x2, 0),
        CMP_TEST("CMP(2, 2)", 0x2, 0x2, 0),
        CMP_TEST("CMP(2, 1)", 0x2, 0x1, 0),
        CMP_TEST("CMP(-1, -1)", 0xFFFFFFFF, 0xFFFFFFFF, 0),
        CMP_TEST("CMP(-2147483648, 2147483647)", 0x80000000, 0x7FFFFFFF, 0),
        // LI/LUI never change flags (ISA flags '-'): flags must come out exactly as they went in,
        // and LI R1, 0 must NOT set Z
        {"LI keeps ZCO", false, false, 2, ZCO, ZCO,
         (cua_t){REG_INIT}, (cua_t){REG_INIT, [2] = 0x0000BEEF},
         (cua_t){INSTR_INIT, [0] = 0x4320BEEF, [1] = 0x01000000}, 0},  // LI R2, 0xBEEF; HALT
        {"LUI keeps ZCO", false, false, 2, ZCO, ZCO,
         (cua_t){REG_INIT}, (cua_t){REG_INIT, [3] = 0xDEAD0000},
         (cua_t){INSTR_INIT, [0] = 0x4430DEAD, [1] = 0x01000000}, 0},  // LUI R3, 0xDEAD; HALT
        {"LI 0 does not set Z", false, false, 2, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [1] = 0xBAD}, (cua_t){REG_INIT},
         (cua_t){INSTR_INIT, [0] = 0x43100000, [1] = 0x01000000}, 0},  // LI R1, 0; HALT
        {"LI keeps C only", false, false, 2, nZCnO, nZCnO,
         (cua_t){REG_INIT}, (cua_t){REG_INIT, [4] = 0x1},
         (cua_t){INSTR_INIT, [0] = 0x43400001, [1] = 0x01000000}, 0},  // LI R4, 1; HALT

        // CMP equal really writes 0: load_run_test can't check a 0, so add the result to 0x600D
        {"CMP(2, 2) writes 0", false, false, 3, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [1] = 2, [2] = 2, [3] = 0xBAD, [5] = 0x600D},
         (cua_t){REG_INIT, [1] = 2, [2] = 2, [4] = 0x600D, [5] = 0x600D},
         (cua_t){
             INSTR_INIT,
             [0] = 0x70312000,  // CMP R3, R1, R2  -> R3 = 0
             [1] = 0x71435000,  // ADD R4, R3, R5  -> R4 = 0 + 0x600D
             [2] = 0x01000000,  // HALT
         },
         0},

        // BLT loop: count R1 from 0 up to 5 (backward branch), R4 = 1 is the step
        //  12 clocks: 2 x LI, then 5 x (ADD, BLT). Last BLT compares 5 with 5 -> not taken, Z set
        {"BLT-loop(0..5)", false, false, 16, nZnCnO, ZnCnO,
         (cua_t){REG_INIT, [4] = 1}, (cua_t){REG_INIT, [1] = 5, [2] = 5, [4] = 1},
         (cua_t){
             INSTR_INIT,
             [0] = 0x43100000,  // LI  R1, 0
             [1] = 0x43200005,  // LI  R2, 5
             [2] = 0x71114000,  // ADD R1, R1, R4
             [3] = 0xF2120002,  // BLT R1, R2, 2
             [4] = 0x01000000,  // HALT
         },
         0},

        // SUB updates Z/C/O and uses C for borrow.
        // 0x80 is an unused test bit that should survive; ZCO | 0x80 is 0b10000111.
        {"SUB 5-2 = 3 -> ZCO cleared, 0x80 kept", false, false, 1, ZCO | 0x80, 0x80,
         (cua_t){REG_INIT, [1] = 5, [2] = 2}, (cua_t){REG_INIT, [1] = 5, [2] = 2, [3] = 3},
         (cua_t){
             INSTR_INIT,
             [0] = 0x72312000,
         },
         0},
        {"SUB 7-7 = 0 -> Z", false, false, 1, ZCO, FLAG_Z,
         (cua_t){REG_INIT, [1] = 7, [2] = 7, [3] = 99}, (cua_t){REG_INIT, [1] = 7, [2] = 7, [3] = 0},
         (cua_t){
             INSTR_INIT,
             [0] = 0x72312000,
         },
         0},
        {"SUB 0-1 = 0xFFFFFFFF -> C (borrow)", false, false, 1, 0, FLAG_C,
         (cua_t){REG_INIT, [2] = 1}, (cua_t){REG_INIT, [2] = 1, [3] = 0xFFFFFFFF},
         (cua_t){
             INSTR_INIT,
             [0] = 0x72312000,
         },
         0},
        {"SUB -2147483648-1 -> O (signed overflow)", false, false, 1, 0, FLAG_O,
         (cua_t){REG_INIT, [1] = 0x80000000, [2] = 1},
         (cua_t){REG_INIT, [1] = 0x80000000, [2] = 1, [3] = 0x7FFFFFFF},
         (cua_t){
             INSTR_INIT,
             [0] = 0x72312000,
         },
         0},
        {"SUB 2147483647-(-1) -> CO (borrow and signed overflow)", false, false, 1, 0, FLAG_C | FLAG_O,
         (cua_t){REG_INIT, [1] = 0x7FFFFFFF, [2] = 0xFFFFFFFF},
         (cua_t){REG_INIT, [1] = 0x7FFFFFFF, [2] = 0xFFFFFFFF, [3] = 0x80000000},
         (cua_t){
             INSTR_INIT,
             [0] = 0x72312000,
         },
         0},
        {"SUB 9-4 = 5 -> R1, no flags", false, false, 1, 0, 0,
         (cua_t){REG_INIT, [1] = 9, [2] = 4}, (cua_t){REG_INIT, [1] = 5, [2] = 4},
         (cua_t){
             INSTR_INIT,
             [0] = 0x72112000,
         },
         0},

        // MUL and DIV change Z only; C, O and unrelated bits survive.
        {"MUL 3*7 = 21 -> Z cleared, CO and 0x80 kept", false, false, 1, ZCO | 0x80, FLAG_C | FLAG_O | 0x80,
         (cua_t){REG_INIT, [1] = 3, [2] = 7}, (cua_t){REG_INIT, [1] = 3, [2] = 7, [3] = 21},
         (cua_t){
             INSTR_INIT,
             [0] = 0x73312000,
         },
         0},
        {"MUL 0xFFFFFFFF*2 = 0xFFFFFFFE (low 32 bits) -> no flags", false, false, 1, 0, 0,
         (cua_t){REG_INIT, [1] = 0xFFFFFFFF, [2] = 2},
         (cua_t){REG_INIT, [1] = 0xFFFFFFFF, [2] = 2, [3] = 0xFFFFFFFE},
         (cua_t){
             INSTR_INIT,
             [0] = 0x73312000,
         },
         0},
        {"MUL 65536*65536 = 0 (low 32 bits) -> Z, CO kept", false, false, 1, FLAG_C | FLAG_O, ZCO,
         (cua_t){REG_INIT, [1] = 0x10000, [2] = 0x10000, [3] = 99},
         (cua_t){REG_INIT, [1] = 0x10000, [2] = 0x10000, [3] = 0},
         (cua_t){
             INSTR_INIT,
             [0] = 0x73312000,
         },
         0},
        {"MUL 7*0 = 0 -> Z", false, false, 1, 0, FLAG_Z,
         (cua_t){REG_INIT, [1] = 7, [3] = 99}, (cua_t){REG_INIT, [1] = 7, [3] = 0},
         (cua_t){
             INSTR_INIT,
             [0] = 0x73312000,
         },
         0},
        {"DIV 8/3 = 2 (remainder dropped) -> Z cleared, CO kept", false, false, 1, ZCO, FLAG_C | FLAG_O,
         (cua_t){REG_INIT, [1] = 8, [2] = 3}, (cua_t){REG_INIT, [1] = 8, [2] = 3, [3] = 2},
         (cua_t){
             INSTR_INIT,
             [0] = 0x74312000,
         },
         0},
        {"DIV 2/3 = 0 -> Z", false, false, 1, 0, FLAG_Z,
         (cua_t){REG_INIT, [1] = 2, [2] = 3, [3] = 99}, (cua_t){REG_INIT, [1] = 2, [2] = 3, [3] = 0},
         (cua_t){
             INSTR_INIT,
             [0] = 0x74312000,
         },
         0},
        {"DIV 4294967295/2 = 2147483647 (unsigned) -> no flags", false, false, 1, 0, 0,
         (cua_t){REG_INIT, [1] = 0xFFFFFFFF, [2] = 2},
         (cua_t){REG_INIT, [1] = 0xFFFFFFFF, [2] = 2, [3] = 0x7FFFFFFF},
         (cua_t){
             INSTR_INIT,
             [0] = 0x74312000,
         },
         0},
        {"DIV 0/7 = 0 -> Z, CO kept", false, false, 1, FLAG_C | FLAG_O, ZCO,
         (cua_t){REG_INIT, [2] = 7, [3] = 99}, (cua_t){REG_INIT, [2] = 7, [3] = 0},
         (cua_t){
             INSTR_INIT,
             [0] = 0x74312000,
         },
         0},
        {"DIV 9/3 = 3 -> R1, no flags", false, false, 1, 0, 0,
         (cua_t){REG_INIT, [1] = 9, [2] = 3}, (cua_t){REG_INIT, [1] = 3, [2] = 3},
         (cua_t){
             INSTR_INIT,
             [0] = 0x74112000,
         },
         0},

        // ADDI uses a signed 16-bit immediate, including both boundary values.
        {"ADDI 7+5 = 12 -> ZCO cleared", false, false, 1, ZCO, 0,
         (cua_t){REG_INIT, [1] = 7}, (cua_t){REG_INIT, [1] = 7, [3] = 12},
         (cua_t){
             INSTR_INIT,
             [0] = 0x75310005,
         },
         0},
        {"ADDI 1+(-1) = 0 -> ZC", false, false, 1, 0, FLAG_Z | FLAG_C,
         (cua_t){REG_INIT, [1] = 1, [3] = 99}, (cua_t){REG_INIT, [1] = 1, [3] = 0},
         (cua_t){
             INSTR_INIT,
             [0] = 0x7531FFFF,
         },
         0},
        {"ADDI 7+(-2) = 5 -> C", false, false, 1, 0, FLAG_C,
         (cua_t){REG_INIT, [1] = 7}, (cua_t){REG_INIT, [1] = 7, [3] = 5},
         (cua_t){
             INSTR_INIT,
             [0] = 0x7531FFFE,
         },
         0},
        {"ADDI 2147483647+1 -> O (signed overflow)", false, false, 1, 0, FLAG_O,
         (cua_t){REG_INIT, [1] = 0x7FFFFFFF}, (cua_t){REG_INIT, [1] = 0x7FFFFFFF, [3] = 0x80000000},
         (cua_t){
             INSTR_INIT,
             [0] = 0x75310001,
         },
         0},
        {"ADDI 0+(-32768) = -32768 -> no flags", false, false, 1, 0, 0,
         (cua_t){REG_INIT}, (cua_t){REG_INIT, [3] = 0xFFFF8000},
         (cua_t){
             INSTR_INIT,
             [0] = 0x75318000,
         },
         0},
        {"ADDI 0+32767 = 32767 -> no flags", false, false, 1, 0, 0,
         (cua_t){REG_INIT}, (cua_t){REG_INIT, [3] = 32767},
         (cua_t){
             INSTR_INIT,
             [0] = 0x75317FFF,
         },
         0},
        {"ADDI -2147483648+(-1) -> CO (signed overflow)", false, false, 1, 0, FLAG_C | FLAG_O,
         (cua_t){REG_INIT, [1] = 0x80000000}, (cua_t){REG_INIT, [1] = 0x80000000, [3] = 0x7FFFFFFF},
         (cua_t){
             INSTR_INIT,
             [0] = 0x7531FFFF,
         },
         0},

        // Memory instructions keep flags, even when the copied value is zero.
        {"MOV R15=42 to itself -> flags kept", false, false, 1, ZCO, ZCO,
         (cua_t){REG_INIT, [15] = 42}, (cua_t){REG_INIT, [15] = 42},
         (cua_t){INSTR_INIT, [0] = 0x42FF0000}, 0},
        {"MOV R15=0 to R0=99 -> R0=0, C kept", false, false, 1, FLAG_C, FLAG_C,
         (cua_t){REG_INIT, [0] = 99}, (cua_t){REG_INIT, [0] = 0},
         (cua_t){INSTR_INIT, [0] = 0x420F0000}, 0},
        {"MOV 0xFFFFFFFF to R1 -> flags kept", false, false, 1, ZCO, ZCO,
         (cua_t){REG_INIT, [15] = 0xFFFFFFFF}, (cua_t){REG_INIT, [1] = 0xFFFFFFFF, [15] = 0xFFFFFFFF},
         (cua_t){INSTR_INIT, [0] = 0x421F0000}, 0},
        {"STORE/MOV/LOAD 5 at R2+3 -> R3=R4=5", false, false, 5, ZCO, ZCO,
         (cua_t){REG_INIT}, (cua_t){REG_INIT, [1] = 5, [2] = 100, [3] = 5, [4] = 5},
         (cua_t){INSTR_INIT,
                 [0] = 0x43100005,  // LI R1, 5
                 [1] = 0x43200064,  // LI R2, 100
                 [2] = 0x41210003,  // STORE 3(R2), R1
                 [3] = 0x42310000,  // MOV R3, R1
                 [4] = 0x40420003},
         0},  // LOAD R4, 3(R2)
        {"STORE/LOAD zero -> R3=0, no flags", false, false, 2, 0, 0,
         (cua_t){REG_INIT, [2] = 100, [3] = 99}, (cua_t){REG_INIT, [2] = 100, [3] = 0},
         (cua_t){INSTR_INIT, [0] = 0x41210000, [1] = 0x40320000}, 0},
        {"STORE/LOAD 6 then MUL -> R4=36, CO kept", false, false, 3, ZCO, FLAG_C | FLAG_O,
         (cua_t){REG_INIT, [1] = 6, [2] = 100}, (cua_t){REG_INIT, [1] = 6, [2] = 100, [3] = 6, [4] = 36},
         (cua_t){INSTR_INIT, [0] = 0x41210000, [1] = 0x40320000, [2] = 0x73413000}, 0},
        {"STORE/LOAD then BEQ skips R4=0xBAD", false, false, 5, FLAG_C | FLAG_O, ZCO,
         (cua_t){REG_INIT, [1] = 7, [2] = 100, [4] = 7}, (cua_t){REG_INIT, [1] = 7, [2] = 100, [3] = 7, [4] = 7},
         (cua_t){INSTR_INIT,
                 [0] = 0x41210000, [1] = 0x40320000,  // STORE 0(R2), R1; LOAD R3, 0(R2)
                 [2] = 0xF0130004,                    // BEQ R1, R3, 4
                 [3] = 0x43400BAD, [4] = 0x01000000},
         0},
        {"STORE then JUMP skips R3=0xBAD", false, false, 4, ZCO, ZCO,
         (cua_t){REG_INIT, [1] = 42, [2] = 100, [3] = 7}, (cua_t){REG_INIT, [1] = 42, [2] = 100, [3] = 7},
         (cua_t){INSTR_INIT,
                 [0] = 0x41210000, [1] = 0xA0000003,  // STORE 0(R2), R1; JUMP 3
                 [2] = 0x43300BAD, [3] = 0x01000000},
         0},

        // JUMP - Address into PC
        {"JUMP", false, false, 4, nZnCnO, nZnCnO,
         (cua_t){REG_INIT},
         (cua_t){REG_INIT, [1] = 0x1111},  // R1 = 0x1111 means the 0xBAD was skipped
         (cua_t){
             INSTR_INIT,
             [0] = 0x43101111,  // LI R1, 0x1111
             [1] = 0xA0000003,  // JUMP 0x3
             [2] = 0x43100BAD,  // LI R1, 0xBAD
             [3] = 0x01000000   // HALT
         },
         0},
        // JR - RD into PC
        {"JR", false, false, 5, nZnCnO, nZnCnO,
         (cua_t){REG_INIT},
         (cua_t){REG_INIT, [1] = 0x1111, [5] = 0x4},  // R1 = 0x1111 means the 0xBAD was skipped, R5 = target
         (cua_t){
             INSTR_INIT,
             [0] = 0x43101111,  // LI R1, 0x1111
             [1] = 0x43500004,  // LI R5, 0x4
             [2] = 0xA1500000,  // JR R5
             [3] = 0x43100BAD,  // LI R1, 0xBAD
             [4] = 0x01000000   // HALT
         },
         0},
        // CALL - PC into LR, Address into PC
        {"CALL", false, false, 4, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [14] = 0xBAD},              // LR starts as 0xBAD so CALL has to change it
         (cua_t){REG_INIT, [1] = 0x1111, [14] = 0x2},  // R1 = 0x1111 means the 0xBAD was skipped, LR = return address
         (cua_t){
             INSTR_INIT,
             [0] = 0x43101111,  // LI R1, 0x1111
             [1] = 0xA2000003,  // CALL 0x3
             [2] = 0x43100BAD,  // LI R1, 0xBAD
             [3] = 0x01000000   // HALT
         },
         0},
        // RET - LR into PC
        {"RET", false, false, 4, nZnCnO, nZnCnO,
         (cua_t){REG_INIT, [14] = 0x3},                // LR set up front so RET doesn't depend on CALL
         (cua_t){REG_INIT, [1] = 0x1111, [14] = 0x3},  // R1 = 0x1111 means the 0xBAD was skipped, LR unchanged
         (cua_t){
             INSTR_INIT,
             [0] = 0x43101111,  // LI R1, 0x1111
             [1] = 0x80000000,  // RET
             [2] = 0x43100BAD,  // LI R1, 0xBAD
             [3] = 0x01000000   // HALT
         },
         0},
    };

    // setup
    core_setup();
    size_t TEST_PROGRAM_COUNT = sizeof(tps) / sizeof(tps[0]);
    // pad every name to the longest one so PASS lines up in a column
    int name_width = 0;
    for (size_t i = 0; i < TEST_PROGRAM_COUNT; i++) {
        int n = (int)strlen(tps[i].program_name);
        if (n > name_width)
            name_width = n;
    }
    for (size_t i = 0; i < TEST_PROGRAM_COUNT; i++) {
        const test_program* tp = tps + i;
        fprintf(stdout, "  [%3zu/%zu]  %-*s  ", i + 1, TEST_PROGRAM_COUNT, name_width, tp->program_name);
        if (tp->dump_final_clock || tp->dump_every_clock) fprintf(stdout, "\n");  // core dump goes below the name
        fflush(stdout);                                                           // if the test fails, its error message prints right after this name
        load_run_test(tp);
        fprintf(stdout, "PASS\n");
    }
    test_instruction_errors();
    test_memory_access();
    test_memory_errors();
    printf("  Memory-mapped output (expected A -1 -2147483648 2147483647): ");
    test_output_store(MMIO_PUTCHAR, 0x141);  // only the low byte: A
    printf(" ");
    test_output_store(MMIO_PUTINT, UINT32_MAX);
    printf(" ");
    test_output_store(MMIO_PUTINT, 0x80000000);
    printf(" ");
    test_output_store(MMIO_PUTINT, 0x7FFFFFFF);
    printf("\n");
    // teardown
    core_teardown();

    printf("PASSED all %zu test programs!\n", TEST_PROGRAM_COUNT);
    return EXIT_SUCCESS;
}
