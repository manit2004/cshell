#ifndef SHELL_TYPES_H
#define SHELL_TYPES_H

#include <sys/types.h>

// Structure for command log
typedef struct {
    char commands[MAX_LOG_ENTRIES][MAX_CMD_LENGTH];
    int count;
} CommandLog;

// Structure for background jobs
typedef struct {
    int job_id;
    pid_t pid;
    char command[MAX_CMD_LENGTH];
    int running;
    int stopped;
} Job;

// Structure to store shell information
typedef struct {
    char username[256];
    char hostname[256];
    char home_dir[1024];
    char current_dir[1024];
    char previous_dir[1024];
    CommandLog cmd_log;
    Job jobs[MAX_JOBS];
    int job_count;
    int next_job_id;
    pid_t foreground_pid;
    char foreground_cmd[MAX_CMD_LENGTH];
} ShellInfo;

#endif
