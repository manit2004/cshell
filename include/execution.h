#ifndef EXECUTION_H
#define EXECUTION_H

// Command execution functions
int execute_command(const char *command);
int execute_atomic_command(char *args[]);
int execute_command_background(const char *command);
int execute_command_sequence(const char *command);

#endif
