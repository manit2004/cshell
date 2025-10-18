#ifndef COMMANDS_H
#define COMMANDS_H

#include "shell_types.h"

// Built-in command handlers
int handle_hop_command(char *args[], int arg_count, ShellInfo *info);
int handle_reveal_command(char *args[], int arg_count, ShellInfo *info);
int handle_log_command(char *args[], int arg_count, ShellInfo *info);
int handle_activities_command(ShellInfo *info);
int handle_ping_command(char *args[], int arg_count);
int handle_fg_command(char *args[], int arg_count, ShellInfo *info);
int handle_bg_command(char *args[], int arg_count, ShellInfo *info);

#endif
