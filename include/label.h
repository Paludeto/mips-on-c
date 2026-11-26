#ifndef LABEL_H
#define LABEL_H

#include <stdbool.h>
#include <stdint.h>

#define MAX_LABELS    1024
#define MAX_LABEL_LEN 128

typedef struct Label {
    char name[MAX_LABEL_LEN];
    uint32_t address;
} Label;

extern Label label_arr[MAX_LABELS];
extern uint32_t curr_label;

/**
 * @brief Clears the symbol table.
 */
void reset_labels(void);

/**
 * @brief Adds a label to the symbol table. Returns false on duplicate or overflow.
 */
bool add_label(const char *name, uint32_t address);

/**
 * @brief Looks up a label's address. Returns true if found, false otherwise.
 */
bool find_label_address(const char *name, uint32_t *out_address);

/**
 * @brief Prints all registered labels and their addresses.
 */
void print_label_list(void);

#endif /* LABEL_H */
