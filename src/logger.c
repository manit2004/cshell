#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <limits.h>
#include "../include/shell.h"

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

void initialize_log(ShellInfo *info) {
    info->cmd_log.count = 0;
    load_log(info);
}

void save_log(ShellInfo *info) {
    char log_path[PATH_MAX];
    char history_file[] = "/.shell_history";
    
    // Safe string concatenation
    if (strlen(info->home_dir) + strlen(history_file) + 1 > PATH_MAX) {
        fprintf(stderr, "Path too long\n");
        return;
    }
    
    strcpy(log_path, info->home_dir);
    strcat(log_path, history_file);
    
    int fd = open(log_path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) {
        perror("Error opening log file");
        return;
    }

    for (int i = 0; i < info->cmd_log.count; i++) {
        if (write(fd, info->cmd_log.commands[i], strlen(info->cmd_log.commands[i])) < 0 ||
            write(fd, "\n", 1) < 0) {
            perror("Error writing to log file");
            close(fd);
            return;
        }
    }
    
    close(fd);
}

void load_log(ShellInfo *info) {
    char log_path[PATH_MAX];
    char history_file[] = "/.shell_history";
    
    // Safe string concatenation
    if (strlen(info->home_dir) + strlen(history_file) + 1 > PATH_MAX) {
        fprintf(stderr, "Path too long\n");
        return;
    }
    
    strcpy(log_path, info->home_dir);
    strcat(log_path, history_file);
    
    FILE *fp = fopen(log_path, "r");
    if (!fp) return;

    info->cmd_log.count = 0;
    while (fgets(info->cmd_log.commands[info->cmd_log.count], MAX_CMD_LENGTH, fp)) {
        // Remove trailing newline
        size_t len = strlen(info->cmd_log.commands[info->cmd_log.count]);
        if (len > 0 && info->cmd_log.commands[info->cmd_log.count][len-1] == '\n') {
            info->cmd_log.commands[info->cmd_log.count][len-1] = '\0';
        }
        info->cmd_log.count++;
        if (info->cmd_log.count >= MAX_LOG_ENTRIES) break;
    }
    
    fclose(fp);
}

void add_to_log(ShellInfo *info, const char *command) {
    // Don't log empty commands or 'log' commands
    if (!command || !*command || strncmp(command, "log", 3) == 0) return;

    // Don't log if identical to last command
    if (info->cmd_log.count > 0 && 
        strcmp(info->cmd_log.commands[info->cmd_log.count-1], command) == 0) {
        return;
    }

    // Shift commands if log is full
    if (info->cmd_log.count == MAX_LOG_ENTRIES) {
        for (int i = 0; i < MAX_LOG_ENTRIES - 1; i++) {
            strcpy(info->cmd_log.commands[i], info->cmd_log.commands[i + 1]);
        }
        info->cmd_log.count--;
    }

    // Add new command
    strncpy(info->cmd_log.commands[info->cmd_log.count], command, MAX_CMD_LENGTH - 1);
    info->cmd_log.count++;
    save_log(info);
}
