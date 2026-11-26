#ifndef ENCODER_H
#define ENCODER_H

#include <stddef.h>
#include <stdint.h>

#include "instructions.h"

/**
 * @brief Encodes an assembled MIPS32 instruction into its 32-bit machine word.
 */
uint32_t encode_instruction(Instruction inst);

/**
 * @brief Formats an assembled MIPS32 instruction back into human-readable assembly.
 */
void format_instruction(Instruction inst, uint32_t pc_addr, char *buf, size_t buf_size);

/**
 * @brief Prints the 32-bit binary representation of a machine word.
 */
void print_binary(uint32_t word);

/**
 * @brief Prints address, hex, binary, and disassembly for all loaded instructions.
 */
void encode_inst_arr(const Instruction *inst_arr, uint32_t count);

#endif /* ENCODER_H */
