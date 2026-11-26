#include <stdio.h>
#include <string.h>

#include "label.h"
#include "memory.h"

Label label_arr[MAX_LABELS];
uint32_t curr_label = 0;

void reset_labels(void) {
    memset(label_arr, 0, sizeof(label_arr));
    curr_label = 0;
}

bool add_label(const char *name, uint32_t address) {
    if (name == NULL || name[0] == '\0') {
        return false;
    }

    uint32_t existing = 0;
    if (find_label_address(name, &existing)) {
        fprintf(stderr, "Error: Duplicate label '%s' (already defined at 0x%08X)\n", name, existing);
        return false;
    }

    if (curr_label >= MAX_LABELS) {
        fprintf(stderr, "Error: Maximum number of labels (%d) reached\n", MAX_LABELS);
        return false;
    }

    label_arr[curr_label].address = address;
    strncpy(label_arr[curr_label].name, name, MAX_LABEL_LEN - 1);
    label_arr[curr_label].name[MAX_LABEL_LEN - 1] = '\0';
    curr_label++;
    return true;
}

bool find_label_address(const char *name, uint32_t *out_address) {
    if (name == NULL) {
        return false;
    }

    for (uint32_t i = 0; i < curr_label; i++) {
        if (strcmp(name, label_arr[i].name) == 0) {
            if (out_address != NULL) {
                *out_address = label_arr[i].address;
            }
            return true;
        }
    }

    return false;
}

void print_label_list(void) {
    if (curr_label == 0) {
        printf("(No labels defined)\n");
        return;
    }

    printf("+--------------------------+------------+---------+\n");
    printf("| Label                    | Address    | Segment |\n");
    printf("+--------------------------+------------+---------+\n");

    for (uint32_t i = 0; i < curr_label; i++) {
        const char *seg = (label_arr[i].address >= DATA_BASE) ? ".data" : ".text";
        printf("| %-24s | 0x%08X | %-7s |\n",
               label_arr[i].name, label_arr[i].address, seg);
    }

    printf("+--------------------------+------------+---------+\n");
}
