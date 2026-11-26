#ifndef REGISTER_H
#define REGISTER_H

#include <stdint.h>

#define REG_NUM 32

/* Special register indices */
#define REG_ZERO 0
#define REG_AT   1
#define REG_V0   2
#define REG_V1   3
#define REG_A0   4
#define REG_A1   5
#define REG_A2   6
#define REG_A3   7
#define REG_GP   28
#define REG_SP   29
#define REG_FP   30
#define REG_RA   31

/**
 * @brief Represents a single MIPS32 general-purpose register.
 */
typedef struct Register {
    char name[8];
    int32_t number;
    int32_t value;
} Register;

extern Register r_array[REG_NUM];
extern uint32_t pc;
extern int32_t reg_hi;
extern int32_t reg_lo;

/**
 * @brief Initializes all 32 general-purpose registers, HI/LO, and PC.
 */
void init_registers(void);

/**
 * @brief Reads a register value (returns 0 for $zero or invalid index).
 */
int32_t get_register(int index);

/**
 * @brief Writes a register value (writes to $zero are ignored).
 */
void set_register(int index, int32_t value);

/**
 * @brief Looks up a register index (0..31) by name ($t0, $zero, $fp, $s8, $0..$31).
 * @return Register index 0..31, or -1 if invalid.
 */
int get_register_index(const char *reg);

/**
 * @brief Prints a formatted table of all registers (decimal and hex), PC, HI, and LO.
 */
void print_reg_table(void);

#endif /* REGISTER_H */
