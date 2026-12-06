/*
 *  Author: Donovan Burk
 *  2026-12-05 - Chris Carl - core.c - added stack printing to core_dump
 *  2026-12-05 - Donovan Burk - core.c - Logical operations added
 *  2026-12-04 - Sriharsha Edukulla - core.c - LOAD, STORE and MOV (#46)
 *  2026-12-04 - Jehu Zepeda-Silva - core.c - CMP via compare_execute(); branch_execute() calls it for the shared compare
 *  2026-12-04 - Jehu Zepeda-Silva - core.c - LI/LUI no longer change flags (ISA: flags '-'); decode always carries current flags
 *  2026-12-02 - Jehu Zepeda-Silva - core.c - BEQ/BNQ/BLT/BGT/BLE/BGE (decode, branch_execute, writeBack PC write)
 *  2026-12-04 - Jehu Zepeda-Silva - core.c - core_dump register names padded so columns line up
 *  2026-12-04 - Mark Haiko - core.h added jump_decode
 *  2026-12-03 - Donovan Burk - modified halt behavior and hadling, added runaway check for unhalted programs
 *  2026-12-01 - Chris Carl - core.c - NEG/NOT
 *  2026-12-01 - Sriharsha Edukulla - SUB, MUL, DIV and ADDI (#40)
 *  2026-11-25 - Chris Carl - core.c - closer in line with electrical reality rather than using functions, added reset, get/set register values, get/set flags
 *  2026-11-23 - Chris Carl - core.c - fetch "errors" if pc >= RAMSIZE, added get_register_value, get_flags, run
 *  2026-11-22 - Chris Carl - core.c - dummy implementation for fetch/decode/execute/mem/wb (not so dummy)
 *  2026-11-19 - Donovan Burk - core.c - structs, basic implement, compile, temps
 *  high level cycle() is repeat entry point after core_setup(), call core_teardown() to be nice :)
 *  each step has a function inside cycle()
 *  struct core holds everything? <-- unsure, might just have globals for each step
 *  Need structs for each steps bus and registers
 *  WB struct holds pointers to the registers is changes
 *  IF and MEM need to call mem_access() after filling the MEM bus
 */
#include "core.h"

#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "common.h"
#include "isa.h"

// not externed, private
IF if_s;
ID id_s;
EX ex_s;
MEM mem_s;
WB wb_s;

// externed, public
uint32_t* RAM;  // L1 "RAM"

F_D_bus FDbus;
D_E_bus DEbus;
E_M_bus EMbus;
M_W_bus MWbus;

MEM_bus MEMbus;

int core_setup() {
    /**
     * @authors Donovan Burk, Chris Carl
     *
     * Allocate memory for the core object.
     * NOTE: must be called first! Please call core_teardown() later?
     *
     * @return int - Whether core allocated or not. Would only fail in extreme OS circumstances.
     */

    id_s.registers = calloc(ISA_NUM_GPRS, sizeof(uint32_t));
    if (id_s.registers == NULL)
        return EXIT_FAILURE;

    RAM = calloc(RAMSIZE, sizeof(uint32_t));
    if (RAM == NULL)
        return EXIT_FAILURE;

    core_reset();
    return 0;
}

void core_reset() {
    /**
     * @authors Chris Carl, Harsha Krishnaswamy
     *
     * Set all values to 0 except the ones necessary to get the core running
     *      pc_inc needs to be high so pc can increment at all
     *      everything else is 0'd
     */

    // stage reset
    if_s.pc = 0x0;
    id_s.flags = 0;
    for (size_t i = 0; i < ISA_NUM_GPRS; i++) {
        id_s.registers[i] = 0;
    }

    id_s.registers[ISA_REG_LR] = 0;        // explicitly, make main entry point the current link register
    id_s.registers[ISA_REG_SP] = RAMSIZE;  // SP always incremented, THEN populated, so start just outside of it

    ex_s.temp = 0;
    mem_s.temp = 0;
    wb_s.pc = &if_s.pc;
    wb_s.registers = &id_s.registers;

    for (size_t i = 0; i < RAMSIZE; i++) {
        RAM[i] = 0;
    }

    // bus reset
    FDbus.ir = 0x0;

    DEbus.ex_ctrl.alu = false;
    DEbus.ex_ctrl.bypass = false;
    DEbus.ex_ctrl.ops = 0;
    DEbus.ex_ctrl.ins = 0;
    DEbus.mem_ctrl.write = false;
    DEbus.mem_ctrl.read = false;
    DEbus.mem_ctrl.bypass = false;
    DEbus.wb_ctrl.reg_wr = false;
    DEbus.wb_ctrl.reg_target = 0;
    DEbus.wb_ctrl.pc_inc = true;  // we want the pc to increment after reset
    DEbus.wb_ctrl.pc_wr = false;
    DEbus.wb_ctrl.branch = false;
    DEbus.wb_ctrl.jump = false;
    DEbus.dataA = 0;
    DEbus.dataB = 0;
    DEbus.imm = 0;
    DEbus.flags = 0;

    EMbus.ex_ctrl = DEbus.ex_ctrl;
    EMbus.mem_ctrl = DEbus.mem_ctrl;
    EMbus.wb_ctrl = DEbus.wb_ctrl;
    EMbus.dataA = 0;
    EMbus.dataB = 0;
    EMbus.dataC = 0;
    EMbus.flags = 0;

    MEMbus.mem_ctrl = EMbus.mem_ctrl;
    MEMbus.wb_ctrl = EMbus.wb_ctrl;
    MEMbus.rd = false;
    MEMbus.wr = false;
    MEMbus.addr = 0x0;
    MEMbus.wr_data = 0;
    MEMbus.rd_data = 0;
    MEMbus.flags = 0;

    MWbus.mem_ctrl = MEMbus.mem_ctrl;
    MWbus.wb_ctrl = MEMbus.wb_ctrl;
    MWbus.dataC = 0;
    MWbus.flags = 0;
}

int core_cycle() {
    /**
     * @authors Donovan Burk, Chris Carl
     *
     * Canonical fetch-decode-execute cycle.
     *      Should a stage fail, the return value is that stage's index. ex) return 3 -> execute()
     * failed
     *
     * @return int - Whether a core_cycle successfully executed all stages. If not, the stage number
     * from 1-5
     */
    int err = 0;
    ;
    if (fetch()) return 1;
    if ((err = decode())) {
        if (err == -1) return err;
        return 2;
    }
    if (execute()) return 3;
    if (memory()) return 4;
    if (writeBack()) return 5;
    return 0;
}

int core_teardown() {
    /**
     * @authors Donovan Burk, Chris Carl
     *
     * De-allocate the core object.
     *
     * @return int - Whether teardown successful or not
     */

    free(id_s.registers);
    free(RAM);
    return 0;
}

int fetch() {
    /**
     * @authors Donovan Burk, Chris Carl
     *
     * "Fetch memory at PC, load to IR, increment PC"
     *
     * @return int - Whether this stage was successful or not
     */

    FDbus.ir = RAM[if_s.pc];
    // Fetch already reads RAM here; don't repeat the last data-memory request.
    // BUG: once turned off, you can't un-halt...
    if (MWbus.wb_ctrl.pc_inc) {
        if_s.pc += 1;  // 4 byte increment since +(1 x 32 bits)
        if (if_s.pc == RAMSIZE) {
            // if_s.pc = 0;  // or just loopback
            fprintf(stderr, "ERROR: pc incremented above RAMSIZE! pc = 0x%x\n", if_s.pc);
            return 1;
        }
    }
    return 0;
}

int decode() {
    /**
     * @authors Donovan Burk, Chris Carl, Harsha Krishnaswamy
     *
     * Decode the IR's opcode, set control signals
     *      If an instruction can set dataA or dataB already, do so
     *      If an instruction needs shifted data, do so.
     *      Set bypasses on the stages that wont contribute to the instruction's goals
     *
     * @return int - Whether this stage was successful or not
     *      Return -1 if Halted (expected)
     */

    uint8_t opcode = (FDbus.ir >> ISA_OPCODE_SHIFT) & ISA_OPCODE_MASK;
    uint8_t jmp = ISA_OP_JMP(opcode);
    uint8_t ops = ISA_OP_OPS(opcode);
    uint8_t alu = ISA_OP_ALU(opcode);
    uint8_t ins = ISA_OP_INS(opcode);
    uint8_t reg_target = (FDbus.ir >> ISA_RD_SHIFT) & ISA_REG_MASK;
    uint8_t reg_rs1 = (FDbus.ir >> ISA_RS1_SHIFT) & ISA_REG_MASK;
    uint8_t reg_rs2 = (FDbus.ir >> ISA_RS2_SHIFT) & ISA_REG_MASK;
    uint16_t imm = (FDbus.ir & ISA_IMM_MASK);
    // uint32_t addr = FDbus.ir & ISA_ADDR_MASK;

    if (opcode == OP_HALT) {
        return -1;
    }

    // data from previous stage (none, gotta init)
    DEbus.flags =
        id_s.flags;  // carry the current flags; only instructions that change flags overwrite them
    DEbus.wb_ctrl.reg_wr = false;
    DEbus.wb_ctrl.reg_target = reg_target;
    DEbus.wb_ctrl.branch = jmp && (ops == 3) && alu;
    DEbus.wb_ctrl.jump = jmp;
    DEbus.wb_ctrl.pc_inc = true;  // only turned off for HALT
    DEbus.wb_ctrl.pc_wr = DEbus.wb_ctrl.jump | DEbus.wb_ctrl.branch;

    DEbus.ex_ctrl.alu = alu;
    DEbus.ex_ctrl.bypass = false;
    DEbus.ex_ctrl.ops = ops;
    DEbus.ex_ctrl.ins = ins;

    // Memory controls and inputs belong to this instruction, not the previous one.
    DEbus.mem_ctrl.read = false;
    DEbus.mem_ctrl.write = false;
    DEbus.mem_ctrl.bypass = true;
    DEbus.dataA = 0;
    DEbus.dataB = 0;

    int jump_result = jump_decode(FDbus.ir);
    if (jump_result != -1)
        return jump_result;

    if (opcode == OP_PUSH || opcode == OP_POP) {
        uint32_t sp = id_s.registers[ISA_REG_SP];
        bool push = opcode == OP_PUSH;

        if (sp > RAMSIZE || (push && sp == 0) ||
            (!push && (sp == RAMSIZE || reg_target == ISA_REG_SP))) {
            return 1;
        }

        DEbus.ex_ctrl.bypass = true;
        DEbus.mem_ctrl.bypass = false;
        DEbus.mem_ctrl.read = !push;
        DEbus.mem_ctrl.write = push;
        DEbus.wb_ctrl.reg_wr = !push;
        DEbus.dataA = push ? sp - 1 : sp;
        DEbus.dataB = push ? id_s.registers[reg_target] : 0;

        return 0;
    }

    if (DEbus.wb_ctrl.jump == 0 && DEbus.ex_ctrl.ops == 0 && DEbus.ex_ctrl.alu == 0) {
        // HALT 0x00, NOP 0x01
        DEbus.ex_ctrl.bypass = true;
        DEbus.mem_ctrl.bypass = true;
        DEbus.wb_ctrl.reg_wr = false;
        DEbus.wb_ctrl.pc_inc = (DEbus.ex_ctrl.ins == 0) ? false : true;  // HALT if ins 0, NOP if ins 1
    } else if (DEbus.wb_ctrl.branch) {                                   // if branch is set
        // BEQ/BNQ/BLT/BGT/BLE/BGE rd, rs1, target: compare R[rd] with R[rs1], PC <- imm if true
        DEbus.dataA = id_s.registers[reg_target];  // rd is a source
        DEbus.dataB = id_s.registers[reg_rs1];
        DEbus.imm = imm;  // absolute target address (zero-extended by C)
        DEbus.flags = id_s.flags;
        DEbus.mem_ctrl.bypass = true;  // no memory access
        DEbus.wb_ctrl.reg_wr = false;  // no register write; pc_wr is decided in execute
    } else if (DEbus.ex_ctrl.alu) {
        // Other opcode groups reuse these instruction numbers.
        if (jmp || ops <= 1) return 1;  // allow only arithmetic, logic, branch, and NEG/NOT, nothing else
        DEbus.wb_ctrl.reg_wr = true;

        DEbus.dataA = id_s.registers[reg_rs1];
        DEbus.dataB = (DEbus.ex_ctrl.ops == 3) ? id_s.registers[reg_rs2]
                                               : 0;  // 3 operands, load rs2, else its a 0
        if (opcode == OP_ADDI) {
            // The low 16 bits are a signed number, not a second register.
            DEbus.dataB = imm;
            if (imm & 0x8000u) DEbus.dataB |= 0xFFFF0000u;
        }
        DEbus.flags = id_s.flags;
    } else {
        if (DEbus.ex_ctrl.ops == 2) {
            // LOAD, STORE, MOV, LI, LUI
            switch (DEbus.ex_ctrl.ins) {
                case (INS_LOAD):
                case (INS_STORE): {
                    bool store = ins == INS_STORE;
                    uint32_t base = id_s.registers[store ? reg_target : reg_rs1];
                    if (base > UINT32_MAX - (uint32_t)imm) return 1;

                    DEbus.dataA = base + imm;
                    DEbus.dataB = store ? id_s.registers[reg_rs1] : 0;
                    DEbus.ex_ctrl.bypass = true;
                    DEbus.mem_ctrl.bypass = false;
                    DEbus.mem_ctrl.read = !store;
                    DEbus.mem_ctrl.write = store;
                    DEbus.wb_ctrl.reg_wr = !store;
                    break;
                }
                case (INS_MOV): {
                    DEbus.dataB = id_s.registers[reg_rs1];
                    DEbus.ex_ctrl.ins = INS_ADD;  // copy with 0 + source
                    DEbus.ex_ctrl.ops = 3;
                    DEbus.wb_ctrl.reg_wr = true;
                    break;
                }
                default: {
                    // LI, LUI
                    DEbus.dataA = 0;
                    DEbus.dataB = (INS_LI == DEbus.ex_ctrl.ins) ? imm : imm << 16;
                    DEbus.ex_ctrl.bypass = false;           // i need the ALU
                    DEbus.ex_ctrl.ins = INS_ADD;            // i need to add 0 + imm
                    DEbus.ex_ctrl.ops = 3;                  // pretend like its a 3 op ADD
                    DEbus.mem_ctrl.bypass = true;           // dont need mem
                    DEbus.wb_ctrl.reg_wr = true;            // need to write back
                    DEbus.wb_ctrl.reg_target = reg_target;  // to this register
                    break;
                }
            }
        }
    }

    return 0;
}

int jump_decode(uint32_t ir) {
    /**
     * @author Mark Haiko
     *
     * If it's a jump type, modifies registers and bypasses by side effect
     *  Test if jump target is past RAM size
     * 2026-12-02 Mark Haiko - jump.c - JUMP, JR, CALL, RET implemented
     * If the IR is a JUMP, JR, CALL, or RET, jump, otherwise do nothing
     * JUMP 0x7 - PC = 0x7
     * JR R5 - PC = R5
     * CALL 0x4 - R14 = PC, PC = 0x4
     * RET - PC = R14
     *
     * @param ir uint32_t instruction register contents, also just a 32-bit word
     * @return int - -1 if it's not a jump type
     */

    uint8_t opcode = (ir >> ISA_OPCODE_SHIFT) & ISA_OPCODE_MASK;  // choose instruction
    uint8_t reg_target = (ir >> ISA_RD_SHIFT) & ISA_REG_MASK;     // rd for JR :)
    uint32_t addr = ir & ISA_ADDR_MASK;                           // Address for JUMP and CALL

    uint32_t target = 0;
    bool link = false;  // for CALL to save a return
    switch (opcode) {
        case (OP_JUMP):
            target = addr;
            break;  // Put address in PC
        case (OP_CALL):
            target = addr;
            link = true;
            break;  // Put PC in LR and address in PC
        case (OP_JR):
            target = id_s.registers[reg_target];
            break;  // Put rd in PC
        case (OP_RET):
            target = id_s.registers[ISA_REG_LR];
            break;  // Put LR (R14) into PC
        default:
            return -1;  // default doesn't jump
    }

    // don't jump if it's past the RAM :)
    if (target >= RAMSIZE) {
        fprintf(stderr, "ERROR: %s target 0x%x is outside RAM (RAMSIZE = 0x%x)!\n", isa_mnemonic(opcode), target, RAMSIZE);
        return 1;
    }

    // it's a jump, leave most things be lmao
    DEbus.dataA = 0;
    DEbus.dataB = 0;
    DEbus.flags = id_s.flags;
    DEbus.ex_ctrl.bypass = true;
    DEbus.mem_ctrl.bypass = true;
    DEbus.mem_ctrl.read = false;
    DEbus.mem_ctrl.write = false;
    DEbus.wb_ctrl.reg_wr = false;
    DEbus.wb_ctrl.pc_wr = false;
    DEbus.wb_ctrl.pc_inc = true;

    if (link) id_s.registers[ISA_REG_LR] = if_s.pc;  // fetch already moved PC past the CALL so this is the return address
    if_s.pc = target;                                // next fetch reads from here
    return 0;
}

int execute() {
    /**
     * @authors Donovan Burk, Chris Carl
     *
     * ALU needed for this? Do the specific ALU instruction
     *      Bypassable!
     *
     * @return int - Whether this stage was successful or not
     */

    // data from previous stage
    EMbus.ex_ctrl = DEbus.ex_ctrl;
    EMbus.mem_ctrl = DEbus.mem_ctrl;
    EMbus.wb_ctrl = DEbus.wb_ctrl;
    EMbus.dataA = DEbus.dataA;
    EMbus.dataB = DEbus.dataB;
    EMbus.dataC = 0;
    EMbus.flags = DEbus.flags;

    if (EMbus.ex_ctrl.bypass) return 0;  // do nothing!
    // CMP shares ins 0 with BEQ and NOT, so it is picked out by its whole opcode group (no jump, ALU, 3 operands)
    bool is_cmp = !EMbus.wb_ctrl.jump && EMbus.ex_ctrl.alu && EMbus.ex_ctrl.ops == 3 && EMbus.ex_ctrl.ins == INS_CMP;
    if (EMbus.wb_ctrl.branch) return branch_execute();  // compare + target
    if (is_cmp) return compare_execute();               // compare, result to rd

    // ONLY ALU operations in this switch!!!
    if (EMbus.ex_ctrl.ops == 3) {
        if (EMbus.ex_ctrl.ins >= INS_SL && EMbus.ex_ctrl.ins <= INS_SRA) {
            if (EMbus.dataB >= 32) return 1;  // Fault on large shift values, undefined behavior
        }
        switch (EMbus.ex_ctrl.ins) {
            /* ----- arithmetic: 3 operands ----- */
            case (INS_ADD):
            case (INS_ADDI):
                EMbus.dataC = EMbus.dataA + EMbus.dataB;
                break;
            case (INS_SUB):
                EMbus.dataC = EMbus.dataA - EMbus.dataB;
                break;
            case (INS_MUL):
                EMbus.dataC = EMbus.dataA * EMbus.dataB;
                break;
            case (INS_DIV):
                if (EMbus.dataB == 0) return 1;
                EMbus.dataC = EMbus.dataA / EMbus.dataB;
                break;
            /* ----- logic: 3 operands ----- */
            case (INS_AND):
                EMbus.dataC = EMbus.dataA & EMbus.dataB;
                break;
            case (INS_OR):
                EMbus.dataC = EMbus.dataA | EMbus.dataB;
                break;
            case (INS_XOR):
                EMbus.dataC = EMbus.dataA ^ EMbus.dataB;
                break;
            case (INS_SL):
            case (INS_SLA):
                EMbus.dataC = EMbus.dataA << EMbus.dataB;
                break;
            case (INS_SR):
                EMbus.dataC = EMbus.dataA >> EMbus.dataB;
                break;
            case (INS_SRA):
                EMbus.dataC = (uint32_t)((int32_t)EMbus.dataA >> (int32_t)EMbus.dataB);
                break;
            default:
                return 1;
        }
    } else {
        switch (EMbus.ex_ctrl.ins) {
            /* ----- arithmetic: 2 operands ----- */
            case (INS_NOT): {
                // setting dataB is a bit jank, but this way the flags trip correctly
                EMbus.dataB =
                    EMbus.dataA;  // NOTE: setting in this order makes the flags work correctly
                EMbus.dataA = ~EMbus.dataA;
                EMbus.dataC = EMbus.dataA;
                break;
            }
            case (INS_NEG): {
                // setting dataB is a bit jank, but this way the flags trip correctly
                EMbus.dataA = ~EMbus.dataA;
                EMbus.dataB = 1;
                EMbus.dataC = EMbus.dataA + EMbus.dataB;  // 2's complement
                break;
            }
            default:
                break;  // shouldn't happen
        }
    }

    // MOV/LI/LUI borrow the ADD path but keep alu = 0, so their flags stay unchanged.
    if (!EMbus.ex_ctrl.alu) return 0;

    if (EMbus.ex_ctrl.ins == INS_MUL ||
        EMbus.ex_ctrl.ins == INS_DIV ||
        (EMbus.ex_ctrl.ops == 3 &&
         EMbus.ex_ctrl.ins >= INS_AND &&
         EMbus.ex_ctrl.ins <= INS_SRA)) {
        // MUL, DIV and logic instructions update only Z.
        EMbus.flags &= ~FLAG_Z;
        if (EMbus.dataC == 0) EMbus.flags |= FLAG_Z;
    } else if (EMbus.ex_ctrl.ins == INS_SUB) {
        EMbus.flags = alu_flags_deassert(EMbus.flags);
        if (EMbus.dataC == 0) EMbus.flags |= FLAG_Z;
        if (EMbus.dataA < EMbus.dataB) EMbus.flags |= FLAG_C;  // borrow
        if (((EMbus.dataA ^ EMbus.dataB) & (EMbus.dataA ^ EMbus.dataC)) & 0x80000000u) {
            EMbus.flags |= FLAG_O;
        }
    } else {
        EMbus.flags = alu_flags_assert(EMbus.dataC, EMbus.dataA, EMbus.dataB,
                                       alu_flags_deassert(EMbus.flags));
    }

    return 0;
}

uint8_t alu_flags_deassert(uint8_t flags) {
    /**
     * @authors Chris Carl
     *
     * Set arithmetic flags are low
     *
     * @param flags uint8_t - any 8-bit number
     * @return uint8_t - new flags value
     */

    return flags & ~(FLAG_Z | FLAG_C | FLAG_O);
}

uint8_t alu_flags_assert(uint32_t rd, uint32_t rs1, uint32_t rs2, uint8_t flags) {
    /**
     * @authors Chris Carl
     *
     * If rd's value was due to what rs1 and rs2 were, Zero, Carry, or Overflow might have happend.
     *      Detect and mark it so.
     * NOTE: not the real rd, rs1, rs2 or flags, could be any numbers (and pointers wouldnt be
     * faster, these are small things anyway)
     *
     * @param rd uint32_t - any 32-bit number
     * @param rs1 uint32_t - any 32-bit number
     * @param rs2 uint32_t - any 32-bit number
     * @param flags uint8_t - any 8-bit number
     * @return uint8_t - new flags value
     */

    // ZERO - high if rd is zero.
    if (rd == 0)
        flags |= FLAG_Z;

    // CARRY - unsigned, high if went above 0xFFFF, direction upwards
    // in unsigned, if rs2 is bigger than rs1 enough to go over 0xF...F, then carry happened
    // printf("rs2 0x%x, 0xFFFFFFFF - rs1 0x%x, condition %d\n", rs2, 0xFFFFFFFF - rs1, rs2 >
    // (0xFFFFFFFF - rs1));
    if (rs2 > (0xFFFFFFFF - rs1))
        flags |= FLAG_C;  // in hardware this is handled instantly due to full adder's C output

    // OVERFLOW - signed, two negatives should be negative, two positives should be positive,
    // otherwise overflow in signed, two negs equals neg, two pos equals pos, opposite can't
    // overflow 1 + 1 = 1, 0 + 0 = 0, 0 + 1 = X, anything else is bad....
    bool rs1_sign = (rs1 >> 31) & 1;
    bool rs2_sign = (rs2 >> 31) & 1;
    bool rd_sign = (rd >> 31) & 1;
    // printf("rs1_sign %d | rs2_sign %d | rd_sign %d\n", rs1_sign, rs2_sign, rd_sign);
    if (rs1_sign == rs2_sign) {
        if (rd_sign != rs1_sign) flags |= FLAG_O;
    }
    return flags;
}

int compare_execute() {
    /**
     * @authors Jehu Zepeda-Silva
     * Execute stage for CMP rd, rs1, rs2, and the shared "compare" step of every branch.
     *      dataA and dataB are the two values (CMP: R[rs1], R[rs2] | branches: R[rd], R[rs1])
     *      dataC = (dataA - dataB != 0) ? 1 : 0, written to rd for CMP (decode already set reg_wr)
     *      Flags: only Z changes (Z = values are equal); C and O are kept as they were
     *
     * @return int - Whether this stage was successful or not
     */

    EMbus.flags &= ~FLAG_Z;                                 // clear Z flag leave others as is
    if (EMbus.dataA == EMbus.dataB) EMbus.flags |= FLAG_Z;  // set Z if equal

    EMbus.dataC = (EMbus.dataA != EMbus.dataB) ? 1 : 0;
    return 0;
}

int branch_execute() {
    /**
     * @authors Jehu Zepeda-Silva
     * Execute stage for BEQ/BNQ/BLT/BGT/BLE/BGE: a compare, then maybe a jump.
     *      1. compare_execute() compares dataA (R[rd]) with dataB (R[rs1]) and sets Z
     *      2. the branch condition is checked as SIGNED 32-bit numbers
     *      Taken     -> pc_wr stays high and dataC carries the target to writeBack
     *      Not taken -> pc_wr is dropped, so writeBack leaves the PC alone
     *      (dataC from the compare is replaced by the target; branches never write a register)
     *
     * @return int - Whether this stage was successful or not
     */

    // for now, cmompare never returns 1, left to protect if this changes in the future
    if (compare_execute()) return 1;  // shared compare: sets Z

    int32_t a = (int32_t)EMbus.dataA;
    int32_t b = (int32_t)EMbus.dataB;
    bool taken = false;
    switch (EMbus.ex_ctrl.ins) {
        case (INS_BEQ):
            taken = (a == b);
            break;
        case (INS_BNQ):
            taken = (a != b);
            break;
        case (INS_BLT):
            taken = (a < b);
            break;
        case (INS_BGT):
            taken = (a > b);
            break;
        case (INS_BLE):
            taken = (a <= b);
            break;
        case (INS_BGE):
            taken = (a >= b);
            break;
        default:
            return 1;  // branch bits set, but not a branch we have
    }

    EMbus.wb_ctrl.pc_wr = taken;  // pass forward to writeback
    EMbus.dataC = DEbus.imm;      // target address
    return 0;
}

int memory() {
    /**
     * @authors Donovan Burk, Chris Carl, Harsha Krishnaswamy
     *
     * Alter the memory with data
     *      Bypassable!
     *
     * @return int - Whether this stage was successful or not
     */

    // data from previous stage
    MEMbus.mem_ctrl = EMbus.mem_ctrl;
    MEMbus.wb_ctrl = EMbus.wb_ctrl;
    MEMbus.rd = EMbus.mem_ctrl.read;
    MEMbus.wr = EMbus.mem_ctrl.write;
    MEMbus.addr = EMbus.dataA;
    MEMbus.wr_data = EMbus.dataB;
    MEMbus.rd_data = 0;
    MEMbus.flags = EMbus.flags;

    if (MEMbus.mem_ctrl.bypass) {
        return 0;  // do nothing!
    }

    return mem_access();
}

int writeBack() {
    /**
     * @authors Donovan Burk, Chris Carl, Harsha Krishnaswamy
     *
     * If the computed data is supposed to go to a register, write it back
     *      Is the PC supposed to be altered?
     *      Bypassable!
     *
     * @return int - Whether this stage was successful or not
     */

    MWbus.mem_ctrl = MEMbus.mem_ctrl;
    MWbus.wb_ctrl = MEMbus.wb_ctrl;
    MWbus.dataC = MEMbus.rd ? MEMbus.rd_data : EMbus.dataC;
    MWbus.flags = MEMbus.flags;

    uint8_t opcode = (FDbus.ir >> ISA_OPCODE_SHIFT) & ISA_OPCODE_MASK;

    if (opcode == OP_PUSH) {
        (*wb_s.registers)[ISA_REG_SP] = MEMbus.addr;
    } else if (opcode == OP_POP) {
        (*wb_s.registers)[ISA_REG_SP] = MEMbus.addr + 1;
    }

    id_s.flags = MWbus.flags;
    if (MWbus.wb_ctrl.reg_wr) {
        (*wb_s.registers)[MWbus.wb_ctrl.reg_target] = MWbus.dataC;
    } else if (MWbus.wb_ctrl.pc_wr && MWbus.wb_ctrl.branch) {
        // taken branch: execute put the target in dataC, next fetch reads RAM[target]
        // TODO: JUMP/JR/CALL/RET - drop "&& branch" once they also put their target in dataC
        *(wb_s.pc) = MWbus.dataC;  // update pointer to PC with new address
    }
    return 0;
}

int mem_access() {
    if (!MEMbus.rd && !MEMbus.wr) return 0;

    // These two addresses are output devices, not slots in the RAM array.
    if (MEMbus.wr && MEMbus.addr == MMIO_PUTCHAR) {
        printf("%c", (unsigned char)MEMbus.wr_data);
        return 0;
    }
    if (MEMbus.wr && MEMbus.addr == MMIO_PUTINT) {
        int64_t value = MEMbus.wr_data;
        if (value > INT32_MAX) value -= INT64_C(0x100000000);
        printf("%" PRId64, value);
        return 0;
    }

    if (MEMbus.addr >= RAMSIZE) return 1;
    if (MEMbus.rd) MEMbus.rd_data = RAM[MEMbus.addr];
    if (MEMbus.wr) RAM[MEMbus.addr] = MEMbus.wr_data;
    return 0;
}

void mem_dump(uint32_t begin_address, uint32_t total_addresses) {
    uint32_t start = 0, end = 0;
    if (!(begin_address < total_addresses) && !(begin_address > (RAMSIZE - (total_addresses - 1)))) {  // most common
        // say total is 5, PC = 10 | dumping 0x7 - 0xB
        start = begin_address - total_addresses / 2;
        end = begin_address + total_addresses / 2;
        // printf("if:      start %u, end %u\n", start, end);
    } else if (begin_address < total_addresses) {  // early game
        // say total is 5, PC = -3 | dumping 0xFFFF FFFA - 0xFFFF FFFF
        start = begin_address - total_addresses / 2;
        if (start > total_addresses) start = 0;  // overflow
        end = start + (total_addresses - 1);
        // printf("else if: start %u, end %u\n", start, end);
    } else {  // endgame (begin_address > (RAMSIZE - (total_addresses - 1)))
        // say total is 5, PC = 3 | dumping 0x0 - 0x5
        start = RAMSIZE - total_addresses;
        end = RAMSIZE - 1;
        // printf("else:    start %u, end %u\n", start, end);
    }
    printf("        addr        contents  \n");
    while (end != start) {
        // descending address order
        printf("        0x%08x  0x%08x\n", end, RAM[end]);
        end -= 1;
    }
    printf("        0x%08x  0x%08x", start, RAM[start]);
}

void core_dump(uint32_t clock, uint32_t total_addresses) {
    /**
     * @authors Chris Carl
     *
     * Basic dump of core register and memory contents.
     * NOTE: i'm sure I did the sliding window poorly, but hey, math ain't my strong suit
     *
     * @param clock uint32_t - the clock number, entirely arbitrary
     * @param total_addresses uint32_t - how much around the PC would you like to see? 5 address
     * around the PC makes sense
     */

    // mnemonic operands dump
    printf("    CLK %u\n", clock);
    isa_disassemble_2(FDbus.ir, COMMON_BUFFER_0, COMMON_BUFFER_LEN);
    printf("    \"%s\"\n", COMMON_BUFFER_0);

    // register dump
    printf("    GPRS: ");
    for (size_t i = 0; i < ISA_NUM_GPRS / 2; i++) {
        printf("R%-2zu: 0x%08x | ", i, id_s.registers[i]);
    }
    printf("\n          ");
    for (size_t i = ISA_NUM_GPRS / 2; i < ISA_NUM_GPRS; i++) {
        printf("R%-2zu: 0x%08x | ", i, id_s.registers[i]);
    }
    printf("\n    SPRS: PC : 0x%08x | IR : 0x%08x | SP : 0x%08x | LR : 0x%08x |", if_s.pc, FDbus.ir, id_s.registers[ISA_REG_SP], id_s.registers[ISA_REG_LR]);
    printf("\n    FLAG:      0x%02x       |   Z: %01d          |   C: %01d          |   O: %01d          |", id_s.flags, FLAG_Z_OF(id_s.flags), FLAG_C_OF(id_s.flags), FLAG_O_OF(id_s.flags));

    // memory dump (sliding window of total_addresses around PC)
    uint32_t pc = if_s.pc - 1;  // by now, the clock has already advanced the PC += 1 already, so
                                // backup once to get the original memory location
    printf("\n    MEM (%u ~[PC-1]@0x%x):", total_addresses, pc);
    mem_dump(pc, total_addresses);

    total_addresses += total_addresses / 2;  // add some more for memory
    uint32_t sp = id_s.registers[ISA_REG_SP];
    printf("\n    MEM (%u ~[SP]@0x%x):", total_addresses, sp);
    mem_dump(sp, total_addresses);

    printf("\n");
}

const char* STAGES[] = {
    [1] = "fetch",
    [2] = "decode",
    [3] = "execute",
    [4] = "memory",
    [5] = "writeBack",
};

int core_run(uint32_t clocks, bool dump_final_clock, bool dump_every_clock, bool break_on_halt,
             uint32_t addresses_around_pc) {
    /**
     * @authors Chris Carl, Donovan Burk
     * Actually run this simulated core that can execute our ISA if stuff is in RAM!
     * NOTE: must have run core_setup() first! please run core_teardown() after?
     *
     *
     * @param clocks uint32_t - how many clocks do you want to run for?
     * @param dump_final_clock bool - want the last dump?
     * @param dump_every_clock bool - want a core dump printed every clock?
     * @param break_on_halt bool - if you see HALT instruction, should we return from core_run?
     * treats halt as a valid exit
     * @param addresses_around_pc uint32_t - in the RAM portion of core_dump, how many addresses
     * around PC to print?
     * @return int - EXIT_SUCCESS or the stage it failed on
     */

    uint32_t clk = 0;
    int res = 0;
    while (res == 0 && clk < clocks) {
        int res = core_cycle();
        if (dump_every_clock) core_dump(clk, addresses_around_pc);
        if (res == -1) {
            fprintf(stderr, "WARN: HALT encountered at addr '%u', clock %u!\n", if_s.pc - 1, clk);
            core_dump(clk, addresses_around_pc);
            return res;
        } else if (res != 0) {
            fprintf(stderr, "ERROR: failed at stage '%s', clock %u!\n", STAGES[res], clk);
            core_dump(clk, addresses_around_pc);
            return res;
        }
        clk += 1;
        if (((RAM[if_s.pc] >> ISA_OPCODE_SHIFT) & ISA_OPCODE_MASK) == (uint32_t)(OP_HALT) && break_on_halt) break;

        // We want to check to see if the program running is about to exit the program space of instructions
        // most likely at the end where it will never stop on its own, so we stop it ourselves before simulator errors
        // checks if instruction that just ran was NOP, because PC is already incremented
        if (RAM[if_s.pc - 1] == 0) {
#if RUNAWAY_DEBUG
            fprintf(stderr, "WARN: RUNAWAY starting at %u\n", RAM[if_s.pc]);
#endif
            int real_instructions = 0;
            for (int i = -1; i < 20; ++i) {
                if (RAM[if_s.pc + i] != 0)
                    real_instructions++;
#if RUNAWAY_DEBUG
                fprintf(stderr, "WARN: RUNAWAY %u, %u\n", if_s.pc + i, RAM[if_s.pc + i]);
#endif
            }
            if (real_instructions == 0) {
                fprintf(stderr, "WARN: RUNAWAY detected, program stopped\n");
                return -2;
            }
        }
    };
    if (dump_final_clock && !dump_every_clock)
        core_dump(clk, addresses_around_pc);
    return EXIT_SUCCESS;
}

uint32_t get_register_value(uint8_t reg_target) {
    /**
     * @authors Chris Carl
     *
     * Core registers are "private", so this func allows you to get values.
     *
     * @param reg_target uint8_t - registers [0, 15]
     * @return uint32_t - R[reg_target]'s value
     */

    return id_s.registers[reg_target];
}

uint8_t get_flags() {
    /**
     * @authors Chris Carl
     *
     * Core flags are "private", so this func allows you to get values.
     *
     * @return uint8_t - flag's value
     */

    return id_s.flags;
}

void set_register_value(uint8_t reg_target, uint32_t value) {
    /**
     * @authors Chris Carl
     *
     * Core registers are "private", so this func allows you to set values.
     *
     * @param reg_target uint8_t - registers [0, 15]
     * @param value uint32_t - value
     */

    id_s.registers[reg_target] = value;
}

void set_flags(uint8_t value) {
    /**
     * @authors Chris Carl
     *
     * Core flags are "private", so this func allows you to set values.
     *
     * @param value uint8_t - value
     */

    id_s.flags = value;
}
