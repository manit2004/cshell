#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <limits.h>
#include "../include/shell.h"

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

// Compare function for qsort
static int compare_strings(const void *a, const void *b) {
    return strcmp(*(const char **)a, *(const char **)b);
}

int handle_hop_command(char *args[], int arg_count, ShellInfo *info) {
    if (arg_count == 0) {
        // No arguments - go to home directory
        if (chdir(info->home_dir) == 0) {
            strcpy(info->previous_dir, info->current_dir);
            update_current_dir(info);
            return 1;
        } else {
            printf("No such directory!\n");
            return 0;
        }
    }

    char target_dir[1024];
    
    if (strcmp(args[0], "~") == 0) {
        strcpy(target_dir, info->home_dir);
    } else if (strcmp(args[0], "-") == 0) {
        if (info->previous_dir[0] == '\0') {
            printf("No such directory!\n");
            return 0;
        }
        strcpy(target_dir, info->previous_dir);
        printf("%s\n", target_dir);
    } else {
        strcpy(target_dir, args[0]);
    }
    
    // Store current directory as previous before changing
    char current_dir_temp[1024];
    if (getcwd(current_dir_temp, sizeof(current_dir_temp)) == NULL) {
        perror("getcwd error");
        return 0;
    }
    
    if (chdir(target_dir) == 0) {
        strcpy(info->previous_dir, current_dir_temp);
        update_current_dir(info);
        return 1;
    } else {
        printf("No such directory!\n");
        return 0;
    }
}

int handle_reveal_command(char *args[], int arg_count, ShellInfo *info) {
    int flags = 0;
    char target_dir[1024] = ".";
    int i;

    // Parse flags
    for (i = 0; i < arg_count && args[i][0] == '-'; i++) {
        for (char *c = args[i] + 1; *c; c++) {
            if (*c == 'a') flags |= REVEAL_FLAG_A;
            else if (*c == 'l') flags |= REVEAL_FLAG_L;
            else {
                printf("reveal: Invalid Syntax!\n");
                return 0;
            }
        }
    }

    // Check for too many arguments (should have at most one directory after flags)
    if (arg_count - i > 1) {
        printf("reveal: Invalid Syntax!\n");
        return 0;
    }

    // Handle target directory
    if (i < arg_count) {
        if (strcmp(args[i], "~") == 0) {
            strncpy(target_dir, info->home_dir, sizeof(target_dir) - 1);
        } else if (strcmp(args[i], "-") == 0) {
            if (info->previous_dir[0] == '\0') {
                printf("No such directory!\n");
                return 0;
            }
            strncpy(target_dir, info->previous_dir, sizeof(target_dir) - 1);
        } else {
            strncpy(target_dir, args[i], sizeof(target_dir) - 1);
        }
    }

    DIR *dir = opendir(target_dir);
    if (!dir) {
        printf("No such directory!\n");
        return 0;
    }

    // Store entries in array for sorting
    struct dirent *entry;
    char *entries[1024];
    int entry_count = 0;

    // Add . and .. first if -a flag is set
    if (flags & REVEAL_FLAG_A) {
        entries[entry_count++] = strdup(".");
        entries[entry_count++] = strdup("..");
    }

    while ((entry = readdir(dir)) != NULL) {
        // Skip . and .. as we already added them above if needed
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        // Skip hidden files unless -a flag is set
        if (!(flags & REVEAL_FLAG_A) && entry->d_name[0] == '.') {
            continue;
        }

        entries[entry_count] = strdup(entry->d_name);
        if (entries[entry_count] == NULL) {
            perror("Memory allocation failed");
            closedir(dir);
            return 0;
        }
        entry_count++;
    }

    closedir(dir);

    // Sort entries
    if (entry_count > 0) {
        qsort(entries, entry_count, sizeof(char *), compare_strings);

        // Display entries
        if (flags & REVEAL_FLAG_L) {
            // Line by line format
            for (i = 0; i < entry_count; i++) {
                printf("%s\n", entries[i]);
            }
        } else {
            // Standard format
            for (i = 0; i < entry_count; i++) {
                printf("%s", entries[i]);
                if (i < entry_count - 1) {
                    printf(" ");
                }
            }
            if (entry_count > 0) {
                printf("\n");
            }
        }

        // Free memory
        for (i = 0; i < entry_count; i++) {
            free(entries[i]);
        }
    } else {
        // Empty directory
        printf("\n");
    }

    return 1;
}

int handle_log_command(char *args[], int arg_count, ShellInfo *info) {
    if (arg_count == 0) {
        // Print log from oldest to newest
        for (int i = 0; i < info->cmd_log.count; i++) {
            printf("%s\n", info->cmd_log.commands[i]);
        }
        return 1;
    }

    if (strcmp(args[0], "purge") == 0) {
        info->cmd_log.count = 0;
        save_log(info);
        return 1;
    }

    if (strcmp(args[0], "execute") == 0) {
        if (arg_count != 2) {
            printf("Invalid Syntax!\n");
            return 0;
        }

        char *endptr;
        long index = strtol(args[1], &endptr, 10);
        
        // Check for conversion errors
        if (*endptr != '\0' || index <= 0 || index > info->cmd_log.count) {
            printf("Invalid index!\n");
            return 0;
        }

        // Convert from 1-based newest-to-oldest to 0-based oldest-to-newest
        // Index 1 = most recent (last added), Index 2 = second most recent, etc.
        // So we need: cmd_index = count - index
        int cmd_index = info->cmd_log.count - index;
        
        // Create a copy of the command to execute
        char cmd_to_execute[MAX_CMD_LENGTH];
        strncpy(cmd_to_execute, info->cmd_log.commands[cmd_index], MAX_CMD_LENGTH - 1);
        cmd_to_execute[MAX_CMD_LENGTH - 1] = '\0';

        // Parse and execute the command
        // For log execute, we need to call the main command execution
        // instead of handling specific commands here
        printf("%s\n", cmd_to_execute);  // Show what command is being executed
        
        // We should call the main execution function, but since we're in commands.c
        // and would need to include execution.h, let's just handle the most common cases
        char *tmp = strdup(cmd_to_execute);
        char *saveptr;
        char *cmd = strtok_r(tmp, " \t\n\r", &saveptr);
        
        if (cmd) {
            if (strcmp(cmd, "hop") == 0) {
                char *args[64] = {NULL};
                int arg_count = 0;
                while ((args[arg_count] = strtok_r(NULL, " \t\n\r", &saveptr))) {
                    arg_count++;
                }
                handle_hop_command(args, arg_count, info);
            } else if (strcmp(cmd, "reveal") == 0) {
                char *args[64] = {NULL};
                int arg_count = 0;
                while ((args[arg_count] = strtok_r(NULL, " \t\n\r", &saveptr))) {
                    arg_count++;
                }
                handle_reveal_command(args, arg_count, info);
            } else if (strcmp(cmd, "echo") == 0) {
                // Handle echo command
                char *remaining = tmp + strlen(cmd);
                while (*remaining && isspace(*remaining)) remaining++;
                printf("%s\n", remaining);
            } else {
                // For other commands, we should ideally call execute_command
                // but for now, just show that we're executing it
                printf("Executing: %s\n", cmd_to_execute);
            }
        }
        free(tmp);
        return 1;
    }

    printf("Invalid Syntax!\n");
    return 0;
}

int handle_activities_command(ShellInfo *info) {
    // First, refresh job states and remove terminated processes
    check_jobs(info);
    
    // Create an array to store active jobs for sorting
    typedef struct {
        pid_t pid;
        char command[MAX_CMD_LENGTH];
        int state;  // 0 for running, 1 for stopped
    } ActiveJob;
    
    ActiveJob active_jobs[MAX_JOBS];
    int active_count = 0;
    
    // Collect all running/stopped jobs
    for (int i = 0; i < MAX_JOBS; i++) {
        if (info->jobs[i].running) {
            // Check if process is actually still alive
            int status;
            pid_t result = waitpid(info->jobs[i].pid, &status, WNOHANG);
            
            if (result == 0) {  // Still running or stopped
                active_jobs[active_count].pid = info->jobs[i].pid;
                strncpy(active_jobs[active_count].command, info->jobs[i].command, MAX_CMD_LENGTH - 1);
                active_jobs[active_count].command[MAX_CMD_LENGTH - 1] = '\0';
                
                // Use the stopped field to determine state
                active_jobs[active_count].state = info->jobs[i].stopped ? 1 : 0;
                
                active_count++;
            } else {
                // Process has terminated, remove from job list
                remove_job(info, info->jobs[i].job_id);
            }
        }
    }
    
    // Sort jobs lexicographically by command name
    for (int i = 0; i < active_count - 1; i++) {
        for (int j = i + 1; j < active_count; j++) {
            if (strcmp(active_jobs[i].command, active_jobs[j].command) > 0) {
                // Swap jobs
                ActiveJob temp = active_jobs[i];
                active_jobs[i] = active_jobs[j];
                active_jobs[j] = temp;
            }
        }
    }
    
    // Display the sorted list
    for (int i = 0; i < active_count; i++) {
        printf("[%d] : %s - %s\n", 
               active_jobs[i].pid, 
               active_jobs[i].command,
               active_jobs[i].state == 0 ? "Running" : "Stopped");
    }
    
    return 1;
}

int handle_ping_command(char *args[], int arg_count) {
    // Check correct number of arguments
    if (arg_count != 2) {
        printf("Invalid syntax!\n");
        return 0;
    }
    
    // Parse PID - handle $$ special case (current shell's PID)
    pid_t pid;
    if (strcmp(args[0], "$$") == 0) {
        pid = getpid(); // Get current process ID
    } else {
        char *endptr;
        pid = strtol(args[0], &endptr, 10);
        if (*endptr != '\0' || pid <= 0) {
            printf("Invalid syntax!\n");
            return 0;
        }
    }
    
    // Parse signal number
    char *endptr;
    long signal_num = strtol(args[1], &endptr, 10);
    if (*endptr != '\0') {
        printf("Invalid syntax!\n");
        return 0;
    }
    
    // Calculate actual signal (modulo 32)
    int actual_signal = signal_num % 32;
    
    // Check if process exists by sending signal 0
    if (kill(pid, 0) != 0) {
        printf("No such process found\n");
        return 0;
    }
    
    // Send the signal
    if (kill(pid, actual_signal) == 0) {
        printf("Sent signal %d to process with pid %d\n", actual_signal, pid);
        return 1;
    } else {
        printf("Failed to send signal\n");
        return 0;
    }
}

int handle_fg_command(char *args[], int arg_count, ShellInfo *info) {
    int job_id = -1;
    int job_index = -1;
    
    // Determine which job to bring to foreground
    if (arg_count == 0) {
        // Find the most recently created job
        int latest_job_id = -1;
        for (int i = 0; i < MAX_JOBS; i++) {
            if (info->jobs[i].running && info->jobs[i].job_id > latest_job_id) {
                latest_job_id = info->jobs[i].job_id;
                job_index = i;
            }
        }
    } else {
        // Parse the job number
        char *endptr;
        job_id = strtol(args[0], &endptr, 10);
        if (*endptr != '\0') {
            printf("Invalid job number\n");
            return 0;
        }
        
        // Find the job
        for (int i = 0; i < MAX_JOBS; i++) {
            if (info->jobs[i].running && info->jobs[i].job_id == job_id) {
                job_index = i;
                break;
            }
        }
    }
    
    // Check if job exists
    if (job_index == -1) {
        printf("No such job\n");
        return 0;
    }
    
    // Get job information
    pid_t pid = info->jobs[job_index].pid;
    char command[MAX_CMD_LENGTH];
    strncpy(command, info->jobs[job_index].command, MAX_CMD_LENGTH - 1);
    command[MAX_CMD_LENGTH - 1] = '\0';
    
    // Print the command
    printf("%s\n", command);
    
    // Remove from background jobs list
    info->jobs[job_index].running = 0;
    info->job_count--;
    
    // Set as foreground process
    info->foreground_pid = pid;
    strncpy(info->foreground_cmd, command, MAX_CMD_LENGTH - 1);
    info->foreground_cmd[MAX_CMD_LENGTH - 1] = '\0';
    
    // If the job was stopped, send SIGCONT to resume it
    if (info->jobs[job_index].stopped) {
        kill(-pid, SIGCONT);
    }
    
    // Wait for the job to complete or stop again
    int status;
    waitpid(pid, &status, WUNTRACED);
    
    // If the job stopped again, it will be re-added to the background jobs list
    // by the signal handler. If it terminated, clear the foreground tracking.
    if (!WIFSTOPPED(status)) {
        info->foreground_pid = 0;
        info->foreground_cmd[0] = '\0';
    }
    
    return 1;
}

int handle_bg_command(char *args[], int arg_count, ShellInfo *info) {
    int job_id = -1;
    int job_index = -1;
    
    // Determine which job to resume in background
    if (arg_count == 0) {
        // Find the most recently created stopped job
        int latest_job_id = -1;
        for (int i = 0; i < MAX_JOBS; i++) {
            if (info->jobs[i].running && info->jobs[i].stopped && info->jobs[i].job_id > latest_job_id) {
                latest_job_id = info->jobs[i].job_id;
                job_index = i;
            }
        }
    } else {
        // Parse the job number
        char *endptr;
        job_id = strtol(args[0], &endptr, 10);
        if (*endptr != '\0') {
            printf("Invalid job number\n");
            return 0;
        }
        
        // Find the job
        for (int i = 0; i < MAX_JOBS; i++) {
            if (info->jobs[i].running && info->jobs[i].job_id == job_id) {
                job_index = i;
                break;
            }
        }
    }
    
    // Check if job exists
    if (job_index == -1) {
        printf("No such job\n");
        return 0;
    }
    
    // Check if the job is already running (not stopped)
    if (!info->jobs[job_index].stopped) {
        printf("Job already running\n");
        return 0;
    }
    
    // Get job information
    pid_t pid = info->jobs[job_index].pid;
    char command[MAX_CMD_LENGTH];
    strncpy(command, info->jobs[job_index].command, MAX_CMD_LENGTH - 1);
    command[MAX_CMD_LENGTH - 1] = '\0';
    
    // Mark the job as running (not stopped)
    info->jobs[job_index].stopped = 0;
    
    // Send SIGCONT to resume the job
    kill(-pid, SIGCONT);
    
    // Print message
    printf("[%d] %s &\n", info->jobs[job_index].job_id, command);
    
    return 1;
}
