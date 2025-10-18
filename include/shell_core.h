#ifndef SHELL_CORE_H
#define SHELL_CORE_H

#include "shell_types.h"

// Core shell functions
void initialize_shell_info(ShellInfo *info);
void update_current_dir(ShellInfo *info);
void display_prompt(ShellInfo *info);
void update_directories(ShellInfo *info, const char *new_dir);

// Utility functions
int is_valid_name(const char *str);
int is_valid_redirection(const char *str);

#endif
