#ifndef SHELL_H
#define SHELL_H

#include <sys/types.h>

#define MAX_LOG_ENTRIES 15
#define MAX_CMD_LENGTH 1024
#define MAX_PIPE_COMMANDS 10
#define MAX_JOBS 32
#define MAX_ARGS 64

// Parser return codes
#define PARSER_SUCCESS 0
#define PARSER_INVALID -1

// Reveal flags
#define REVEAL_FLAG_A 1
#define REVEAL_FLAG_L 2

// Include all module headers
#include "shell_types.h"
#include "shell_core.h"
#include "commands.h"
#include "execution.h"
#include "parser.h"
#include "jobs.h"
#include "logger.h"
#include "signals.h"

// External global variable declaration
extern ShellInfo shell_info;

#endif
