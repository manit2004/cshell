#ifndef LOGGER_H
#define LOGGER_H

#include "shell_types.h"

// Logging functions
void initialize_log(ShellInfo *info);
void add_to_log(ShellInfo *info, const char *command);
void save_log(ShellInfo *info);
void load_log(ShellInfo *info);

#endif
