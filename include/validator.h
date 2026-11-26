#ifndef VALIDATOR_H
#define VALIDATOR_H

#include <stdbool.h>
#include <stdint.h>

#include "instructions.h"

/**
 * @brief Validates an instruction's operands and appends the assembled MIPS32
 *        instruction(s) into instruction memory.
 */
bool validate_and_assemble_inst(const char *instruction, char **operands, int operand_count, int line_num);

/**
 * @brief Validates operands against an instruction definition.
 */
bool validate_operands(const InstructionInfo *inst_def, char **operands, int operand_count, int line_num);

/**
 * @brief Returns how many real 32-bit MIPS32 instructions this statement expands into (1 or 2).
 *        Returns 0 if the instruction is unknown.
 */
uint32_t get_expanded_instruction_count(const char *instruction, char **operands, int operand_count);

/**
 * @brief Processes a .data directive (.word, .half, .byte, .asciiz, .ascii, .space, .align).
 *        Returns the byte alignment required before storing data via *out_align (if non-NULL).
 */
bool get_data_directive_alignment(const char *directive, char **args, int arg_count, uint32_t *out_align);

/**
 * @brief Validates and writes data directive contents into simulated data memory.
 */
bool validate_data_field(char **args, int arg_count, int line_num);

/* Parsing and token classification helpers */
bool parse_immediate(const char *token, int64_t *out_val);
bool parse_mem_operand(const char *operand, int *out_reg, int16_t *out_offset);

bool is_register(const char *token);
bool is_immediate(const char *token);
bool is_address(const char *token);
bool is_label(const char *token);
bool is_data_field(const char *token);
bool is_text_field(const char *token);
bool is_ignored_directive(const char *token);
bool is_directive(const char *token);

#endif /* VALIDATOR_H */
