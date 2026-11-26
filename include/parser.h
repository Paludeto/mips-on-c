#ifndef PARSER_H
#define PARSER_H

#include <stdbool.h>

/**
 * @brief Strips comments (outside string/char literals) and trims whitespace in-place.
 */
void clean_line(char *line);

/**
 * @brief Loads, validates, and assembles a MIPS assembly source file (.s / .asm).
 * @return 0 on success, non-zero on error.
 */
int parse_file(const char *file_name);

/**
 * @brief Loads, validates, and assembles a MIPS assembly program from an in-memory string.
 * @return 0 on success, non-zero on error.
 */
int parse_string(const char *source);

#endif /* PARSER_H */
