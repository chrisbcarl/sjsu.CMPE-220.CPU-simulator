/*
jump.c: JUMP, JR, CALL, RET
2026-12-02 Mark Haiko - jump.c - JUMP, JR, CALL, RET implemented
*/

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "core.h"
#include "isa.h"

extern IF if_s; // Program Counter
extern ID id_s; // Registers, Flags

 /*
 
	If the IR is a JUMP, JR, CALL, or RET, jump, otherwise do nothing
	JUMP 0x7 - PC = 0x7
	JR R5 - PC = R5
	CALL 0x4 - R14 = PC, PC = 0x4
	RET - PC = R14
 
 */

int jump_decode(uint32_t ir) {
	
	uint8_t opcode = (ir >> ISA_OPCODE_SHIFT) & ISA_OPCODE_MASK; // choose instruction
	uint8_t reg_target = (ir >> ISA_RD_SHIFT) & ISA_REG_MASK; // rd for JR :)
    uint32_t addr = ir & ISA_ADDR_MASK; // Address for JUMP and CALL

    uint32_t target = 0;
    bool link = false; // for CALL to save a return
    switch (opcode) {
        case (OP_JUMP): target = addr; break; // Put address in PC
        case (OP_CALL): target = addr; link = true; break; // Put PC in LR and address in PC
        case (OP_JR): target = id_s.registers[reg_target]; break; // Put rd in PC
        case (OP_RET): target = id_s.registers[ISA_REG_LR]; break; // Put LR (R14) into PC
        default: return -1; // default doesn't jump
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


    if (link) id_s.registers[ISA_REG_LR] = if_s.pc; // fetch already moved PC past the CALL so this is the return address
    if_s.pc = target; // next fetch reads from here
    return 0;
	
}