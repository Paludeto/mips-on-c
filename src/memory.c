#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "memory.h"

uint8_t data_memory[DATA_MEM_SIZE];
Instruction inst_memory[INST_MEM_SIZE];

uint32_t instruction_count = 0;
uint32_t current_data_address = DATA_BASE;

static bool translate_data_address(uint32_t address, uint32_t size, uint32_t *offset) {
    if (address < DATA_BASE) {
        return false;
    }
    uint32_t rel = address - DATA_BASE;
    if (size > DATA_MEM_SIZE || rel > DATA_MEM_SIZE - size) {
        return false;
    }
    *offset = rel;
    return true;
}

void initialize_memory(void) {
    memset(data_memory, 0, sizeof(data_memory));
    memset(inst_memory, 0, sizeof(inst_memory));
    instruction_count = 0;
    current_data_address = DATA_BASE;
}

bool load_word_from_memory(uint32_t address, int32_t *value) {
    if (value == NULL) {
        return false;
    }
    if ((address & 3u) != 0u) {
        fprintf(stderr, "Error: Unaligned word load at address 0x%08X\n", address);
        return false;
    }

    uint32_t offset = 0;
    if (!translate_data_address(address, 4u, &offset)) {
        fprintf(stderr, "Error: Memory access violation on word load at 0x%08X\n", address);
        return false;
    }

    uint32_t word = ((uint32_t)data_memory[offset] << 24) |
                    ((uint32_t)data_memory[offset + 1] << 16) |
                    ((uint32_t)data_memory[offset + 2] << 8) |
                    ((uint32_t)data_memory[offset + 3]);
    *value = (int32_t)word;
    return true;
}

bool store_word_to_memory(uint32_t address, int32_t value) {
    if ((address & 3u) != 0u) {
        fprintf(stderr, "Error: Unaligned word store at address 0x%08X\n", address);
        return false;
    }

    uint32_t offset = 0;
    if (!translate_data_address(address, 4u, &offset)) {
        fprintf(stderr, "Error: Memory access violation on word store at 0x%08X\n", address);
        return false;
    }

    uint32_t word = (uint32_t)value;
    data_memory[offset]     = (uint8_t)((word >> 24) & 0xFFu);
    data_memory[offset + 1] = (uint8_t)((word >> 16) & 0xFFu);
    data_memory[offset + 2] = (uint8_t)((word >> 8) & 0xFFu);
    data_memory[offset + 3] = (uint8_t)(word & 0xFFu);
    return true;
}

bool load_half_from_memory(uint32_t address, int16_t *value) {
    if (value == NULL) {
        return false;
    }
    if ((address & 1u) != 0u) {
        fprintf(stderr, "Error: Unaligned halfword load at address 0x%08X\n", address);
        return false;
    }

    uint32_t offset = 0;
    if (!translate_data_address(address, 2u, &offset)) {
        fprintf(stderr, "Error: Memory access violation on halfword load at 0x%08X\n", address);
        return false;
    }

    uint16_t half = (uint16_t)(((uint16_t)data_memory[offset] << 8) |
                               (uint16_t)data_memory[offset + 1]);
    *value = (int16_t)half;
    return true;
}

bool store_half_to_memory(uint32_t address, int16_t value) {
    if ((address & 1u) != 0u) {
        fprintf(stderr, "Error: Unaligned halfword store at address 0x%08X\n", address);
        return false;
    }

    uint32_t offset = 0;
    if (!translate_data_address(address, 2u, &offset)) {
        fprintf(stderr, "Error: Memory access violation on halfword store at 0x%08X\n", address);
        return false;
    }

    uint16_t half = (uint16_t)value;
    data_memory[offset]     = (uint8_t)((half >> 8) & 0xFFu);
    data_memory[offset + 1] = (uint8_t)(half & 0xFFu);
    return true;
}

bool load_byte_from_memory(uint32_t address, uint8_t *value) {
    if (value == NULL) {
        return false;
    }

    uint32_t offset = 0;
    if (!translate_data_address(address, 1u, &offset)) {
        fprintf(stderr, "Error: Memory access violation on byte load at 0x%08X\n", address);
        return false;
    }

    *value = data_memory[offset];
    return true;
}

bool store_byte_to_memory(uint32_t address, uint8_t value) {
    uint32_t offset = 0;
    if (!translate_data_address(address, 1u, &offset)) {
        fprintf(stderr, "Error: Memory access violation on byte store at 0x%08X\n", address);
        return false;
    }

    data_memory[offset] = value;
    return true;
}

bool store_string_to_memory(uint32_t address, const char *str, bool null_terminate) {
    if (str == NULL) {
        return false;
    }

    size_t len = strlen(str) + (null_terminate ? 1u : 0u);
    uint32_t offset = 0;
    if (len > DATA_MEM_SIZE || !translate_data_address(address, (uint32_t)len, &offset)) {
        fprintf(stderr, "Error: Memory access violation storing string at 0x%08X\n", address);
        return false;
    }

    memcpy(&data_memory[offset], str, len);
    return true;
}

const char *get_memory_pointer(uint32_t address, size_t *max_len) {
    uint32_t offset = 0;
    if (!translate_data_address(address, 1u, &offset)) {
        return NULL;
    }
    if (max_len != NULL) {
        *max_len = (size_t)(DATA_MEM_SIZE - offset);
    }
    return (const char *)&data_memory[offset];
}

char *get_memory_mut_pointer(uint32_t address, size_t *max_len) {
    uint32_t offset = 0;
    if (!translate_data_address(address, 1u, &offset)) {
        return NULL;
    }
    if (max_len != NULL) {
        *max_len = (size_t)(DATA_MEM_SIZE - offset);
    }
    return (char *)&data_memory[offset];
}

bool store_instruction_to_memory(uint32_t index, Instruction instruction) {
    if (index >= INST_MEM_SIZE) {
        fprintf(stderr, "Error: Instruction memory capacity exceeded (%u max)\n", INST_MEM_SIZE);
        return false;
    }

    inst_memory[index] = instruction;
    return true;
}

void print_data_memory(uint32_t start_address, uint32_t byte_count) {
    if (start_address < DATA_BASE || start_address >= DATA_BASE + DATA_MEM_SIZE) {
        printf("Address 0x%08X is outside the data segment [0x%08X, 0x%08X).\n",
               start_address, DATA_BASE, DATA_BASE + DATA_MEM_SIZE);
        return;
    }

    uint32_t offset = start_address - DATA_BASE;
    if (byte_count == 0) {
        byte_count = (current_data_address > start_address)
                         ? (current_data_address - start_address)
                         : 64u;
    }
    if (offset + byte_count > DATA_MEM_SIZE) {
        byte_count = DATA_MEM_SIZE - offset;
    }
    if (byte_count == 0) {
        printf("(Data segment is empty)\n");
        return;
    }

    /* Round up to 16-byte rows */
    uint32_t rows = (byte_count + 15u) / 16u;
    printf("Address     00 01 02 03 04 05 06 07  08 09 0A 0B 0C 0D 0E 0F  |ASCII           |\n");
    printf("----------  -----------------------  -----------------------  +----------------+\n");

    for (uint32_t r = 0; r < rows; r++) {
        uint32_t row_off = offset + r * 16u;
        if (row_off >= DATA_MEM_SIZE) {
            break;
        }
        printf("0x%08X  ", DATA_BASE + row_off);

        for (uint32_t c = 0; c < 16u; c++) {
            if (c == 8u) {
                printf(" ");
            }
            if (row_off + c < offset + byte_count && row_off + c < DATA_MEM_SIZE) {
                printf("%02X ", data_memory[row_off + c]);
            } else {
                printf("   ");
            }
        }

        printf(" |");
        for (uint32_t c = 0; c < 16u; c++) {
            if (row_off + c < offset + byte_count && row_off + c < DATA_MEM_SIZE) {
                uint8_t b = data_memory[row_off + c];
                putchar(isprint((unsigned char)b) ? (char)b : '.');
            } else {
                putchar(' ');
            }
        }
        printf("|\n");
    }
}
