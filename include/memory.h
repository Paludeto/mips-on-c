#ifndef MEMORY_H
#define MEMORY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "instructions.h"

/* Standard MIPS32 virtual address layout (MARS/SPIM convention) */
#define TEXT_BASE       0x00400000u
#define DATA_BASE       0x10010000u
#define DATA_MEM_SIZE   0x00200000u /* 2 MB data + stack region */
#define INST_MEM_SIZE   0x00040000u /* 262,144 instructions (1 MB text) */
#define STACK_INIT_ADDR (DATA_BASE + DATA_MEM_SIZE)

extern uint8_t data_memory[DATA_MEM_SIZE];
extern Instruction inst_memory[INST_MEM_SIZE];

extern uint32_t instruction_count;
extern uint32_t current_data_address;

/**
 * @brief Zeroes data and instruction memory and resets segment pointers.
 */
void initialize_memory(void);

/* Big-endian memory accessors (addresses in [DATA_BASE, DATA_BASE + DATA_MEM_SIZE)) */
bool load_word_from_memory(uint32_t address, int32_t *value);
bool store_word_to_memory(uint32_t address, int32_t value);

bool load_half_from_memory(uint32_t address, int16_t *value);
bool store_half_to_memory(uint32_t address, int16_t value);

bool load_byte_from_memory(uint32_t address, uint8_t *value);
bool store_byte_to_memory(uint32_t address, uint8_t value);

/**
 * @brief Stores a string into simulated data memory.
 * @param null_terminate When true (.asciiz), also stores the trailing '\0'.
 */
bool store_string_to_memory(uint32_t address, const char *str, bool null_terminate);

/**
 * @brief Returns a safe read-only pointer into data memory and remaining byte count.
 */
const char *get_memory_pointer(uint32_t address, size_t *max_len);

/**
 * @brief Returns a safe mutable pointer into data memory and remaining byte count.
 */
char *get_memory_mut_pointer(uint32_t address, size_t *max_len);

/**
 * @brief Stores an assembled instruction at the given instruction index.
 */
bool store_instruction_to_memory(uint32_t index, Instruction instruction);

/**
 * @brief Prints a hex + ASCII dump of data memory starting at start_address.
 */
void print_data_memory(uint32_t start_address, uint32_t byte_count);

#endif /* MEMORY_H */
