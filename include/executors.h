#ifndef EXECUTORS_H
#define EXECUTORS_H

#include <stdbool.h>
#include <stdint.h>

#include "instructions.h"

#define DEFAULT_MAX_INSTRUCTIONS 10000000ULL

/**
 * @brief Runtime state of the MIPS32 execution engine.
 */
typedef struct SimState {
    bool halted;
    bool runtime_error;
    int exit_code;
    uint64_t instructions_executed;
    uint64_t max_instructions; /* 0 = unlimited */
} SimState;

extern SimState sim_state;

/**
 * @brief Resets execution state and registers (does not clear loaded program/data).
 */
void reset_simulator_state(void);

/**
 * @brief Executes a single instruction at the current PC.
 * @return true if an instruction was executed and execution may continue; false if halted/done/error.
 */
bool step_instruction(void);

/**
 * @brief Executes loaded instructions from current PC until halt, end of text, or error.
 * @return true if execution completed cleanly without runtime error.
 */
bool execute_instructions(void);

/* R-Type handlers */
void execute_add(Instruction inst);
void execute_addu(Instruction inst);
void execute_sub(Instruction inst);
void execute_subu(Instruction inst);
void execute_and(Instruction inst);
void execute_or(Instruction inst);
void execute_xor(Instruction inst);
void execute_nor(Instruction inst);
void execute_slt(Instruction inst);
void execute_sltu(Instruction inst);
void execute_sll(Instruction inst);
void execute_srl(Instruction inst);
void execute_sra(Instruction inst);
void execute_sllv(Instruction inst);
void execute_srlv(Instruction inst);
void execute_srav(Instruction inst);
void execute_mult(Instruction inst);
void execute_multu(Instruction inst);
void execute_div(Instruction inst);
void execute_divu(Instruction inst);
void execute_mfhi(Instruction inst);
void execute_mthi(Instruction inst);
void execute_mflo(Instruction inst);
void execute_mtlo(Instruction inst);
void execute_jr(Instruction inst);
void execute_jalr(Instruction inst);
void execute_syscall(Instruction inst);

/* SPECIAL2 handler */
void execute_mul(Instruction inst);

/* I-Type handlers */
void execute_addi(Instruction inst);
void execute_addiu(Instruction inst);
void execute_slti(Instruction inst);
void execute_sltiu(Instruction inst);
void execute_andi(Instruction inst);
void execute_ori(Instruction inst);
void execute_xori(Instruction inst);
void execute_lui(Instruction inst);
void execute_beq(Instruction inst);
void execute_bne(Instruction inst);
void execute_blez(Instruction inst);
void execute_bgtz(Instruction inst);
void execute_regimm(Instruction inst);
void execute_lb(Instruction inst);
void execute_lh(Instruction inst);
void execute_lw(Instruction inst);
void execute_lbu(Instruction inst);
void execute_lhu(Instruction inst);
void execute_sb(Instruction inst);
void execute_sh(Instruction inst);
void execute_sw(Instruction inst);

/* J-Type handlers */
void execute_j(Instruction inst);
void execute_jal(Instruction inst);

#endif /* EXECUTORS_H */
