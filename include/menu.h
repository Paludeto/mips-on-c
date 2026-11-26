#ifndef MENU_H
#define MENU_H

#include <stdbool.h>

typedef enum UiLanguage {
    LANG_EN,
    LANG_PT
} UiLanguage;

/**
 * @brief Launches the interactive terminal menu.
 * @param initial_lang Initial UI language (LANG_PT or LANG_EN).
 * @return Process exit code.
 */
int menu(UiLanguage initial_lang);

/**
 * @brief Runs an interactive step-by-step debugger over the currently loaded program.
 */
void run_step_debugger(UiLanguage lang);

#endif /* MENU_H */
