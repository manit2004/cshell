#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include "../include/shell.h"

static int setup_input_redirection(const char *filename) {
    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        return -1;  // Just return error, don't print here
    }
    
    // Redirect stdin to the file
    if (dup2(fd, STDIN_FILENO) < 0) {
        close(fd);
        return -1;
    }
    
    close(fd);
    return 0;
}

static int setup_output_redirection(const char *filename, int append) {
    int flags = O_WRONLY | O_CREAT;
    flags |= (append ? O_APPEND : O_TRUNC);
    
    int fd = open(filename, flags, 0644);
    if (fd < 0) {
        printf("Unable to create file for writing\n");
        return -1;
    }
    
    if (dup2(fd, STDOUT_FILENO) < 0) {
        close(fd);
        return -1;
    }
    
    close(fd);
    return 0;
}

int execute_atomic_command(char *args[]) {
    if (!args[0]) return 0;

    // Handle built-in commands
    if (strcmp(args[0], "hop") == 0) {
        int arg_count = 0;
        while (args[++arg_count]); // Count arguments
        return handle_hop_command(args + 1, arg_count - 1, &shell_info);
    }
    if (strcmp(args[0], "reveal") == 0) {
        int arg_count = 0;
        while (args[++arg_count]); // Count arguments
        return handle_reveal_command(args + 1, arg_count - 1, &shell_info);
    }
    if (strcmp(args[0], "log") == 0) {
        int arg_count = 0;
        while (args[++arg_count]); // Count arguments
        return handle_log_command(args + 1, arg_count - 1, &shell_info);
    }
    if (strcmp(args[0], "activities") == 0) {
        return handle_activities_command(&shell_info);
    }
    if (strcmp(args[0], "ping") == 0) {
        int arg_count = 0;
        while (args[++arg_count]); // Count arguments
        return handle_ping_command(args + 1, arg_count - 1);
    }
    if (strcmp(args[0], "fg") == 0) {
        int arg_count = 0;
        while (args[++arg_count]); // Count arguments
        return handle_fg_command(args + 1, arg_count - 1, &shell_info);
    }
    if (strcmp(args[0], "bg") == 0) {
        int arg_count = 0;
        while (args[++arg_count]); // Count arguments
        return handle_bg_command(args + 1, arg_count - 1, &shell_info);
    }

    // Fork and execute external command
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork failed");
        return 0;
    }
    
    if (pid == 0) {  // Child process
        // Create a new process group with this process as leader
        setpgid(0, 0);
        
        // Try to execute the command
        execvp(args[0], args);
        // If execvp returns, command was not found
        printf("Command not found!\n");
        exit(EXIT_FAILURE);
    } else {  // Parent process
        // Track as foreground process
        shell_info.foreground_pid = pid;
        
        // Construct and store the command string
        char cmd_str[MAX_CMD_LENGTH] = {0};
        for (int i = 0; args[i] != NULL; i++) {
            if (i > 0) strcat(cmd_str, " ");
            strcat(cmd_str, args[i]);
        }
        strncpy(shell_info.foreground_cmd, cmd_str, MAX_CMD_LENGTH - 1);
        
        // Wait for the foreground process
        int status;
        waitpid(pid, &status, WUNTRACED);
        
        // Clear foreground tracking if process terminated normally
        // (if stopped by SIGTSTP, it's handled by the signal handler)
        if (!WIFSTOPPED(status)) {
            shell_info.foreground_pid = 0;
            shell_info.foreground_cmd[0] = '\0';
        }
        
        return WIFEXITED(status) && WEXITSTATUS(status) == 0;
    }
}

int parse_and_execute_with_redirections(const char *command) {
    char *cmd_copy = strdup(command);
    char *args[MAX_ARGS] = {NULL};
    char *input_file = NULL;
    char *output_file = NULL;
    int append_mode = 0;
    int arg_count = 0;
    
    // Parse command and find redirections
    char *token = strtok(cmd_copy, " \t\n\r");
    while (token && arg_count < MAX_ARGS - 1) {
        if (strcmp(token, "<") == 0) {
            token = strtok(NULL, " \t\n\r");
            if (!token) {
                free(cmd_copy);
                return 0;
            }
            input_file = strdup(token);
        } 
        else if (strcmp(token, ">") == 0 || strcmp(token, ">>") == 0) {
            append_mode = (token[1] == '>');
            token = strtok(NULL, " \t\n\r");
            if (!token) {
                free(cmd_copy);
                free(input_file);
                return 0;
            }
            // Free previous output file if it exists (for multiple redirections)
            if (output_file) {
                free(output_file);
            }
            output_file = strdup(token);
        }
        else {
            args[arg_count++] = strdup(token);
        }
        token = strtok(NULL, " \t\n\r");
    }
    args[arg_count] = NULL;

    // Check if this is a builtin command
    int is_builtin = 0;
    if (args[0] && (strcmp(args[0], "hop") == 0 || strcmp(args[0], "reveal") == 0 || 
                    strcmp(args[0], "log") == 0 || strcmp(args[0], "activities") == 0 ||
                    strcmp(args[0], "ping") == 0 || strcmp(args[0], "fg") == 0 || 
                    strcmp(args[0], "bg") == 0)) {
        is_builtin = 1;
    }

    if (is_builtin) {
        // Handle builtin commands with redirection in current process
        int saved_stdout = -1, saved_stdin = -1;
        
        // Save original stdout/stdin if we need to redirect
        if (output_file) {
            saved_stdout = dup(STDOUT_FILENO);
            if (setup_output_redirection(output_file, append_mode) < 0) {
                if (saved_stdout != -1) close(saved_stdout);
                goto cleanup;
            }
        }
        if (input_file) {
            saved_stdin = dup(STDIN_FILENO);
            if (setup_input_redirection(input_file) < 0) {
                printf("No such file or directory\n");
                if (saved_stdout != -1) {
                    dup2(saved_stdout, STDOUT_FILENO);
                    close(saved_stdout);
                }
                if (saved_stdin != -1) close(saved_stdin);
                goto cleanup;
            }
        }
        
        // Execute the builtin command
        execute_atomic_command(args);
        
        // Restore original stdout/stdin
        if (saved_stdout != -1) {
            dup2(saved_stdout, STDOUT_FILENO);
            close(saved_stdout);
        }
        if (saved_stdin != -1) {
            dup2(saved_stdin, STDIN_FILENO);
            close(saved_stdin);
        }
    } else {
        // Handle external commands with fork/exec
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork failed");
            goto cleanup;
        }
        
        if (pid == 0) {  // Child process
            // Set up input redirection first
            if (input_file && setup_input_redirection(input_file) < 0) {
                printf("No such file or directory\n");
                exit(EXIT_FAILURE);
            }
            
            // Set up output redirection
            if (output_file && setup_output_redirection(output_file, append_mode) < 0) {
                exit(EXIT_FAILURE);
            }
            
            execvp(args[0], args);
            printf("Command not found!\n");
            exit(EXIT_FAILURE);
        }
        
        // Parent process
        int status;
        waitpid(pid, &status, 0);
    }

cleanup:
    // Cleanup
    for (int i = 0; i < arg_count; i++) {
        free(args[i]);
    }
    free(input_file);
    free(output_file);
    free(cmd_copy);
    
    return 1; // Return success for now
}

static int execute_pipeline(char *commands[], int cmd_count) {
    int pipes[MAX_PIPE_COMMANDS - 1][2];
    pid_t pids[MAX_PIPE_COMMANDS];

    // Create pipes
    for (int i = 0; i < cmd_count - 1; i++) {
        if (pipe(pipes[i]) == -1) {
            perror("pipe failed");
            return 0;
        }
    }

    // Execute commands
    for (int i = 0; i < cmd_count; i++) {
        pids[i] = fork();
        
        if (pids[i] < 0) {
            perror("fork failed");
            return 0;
        }
        
        if (pids[i] == 0) {  // Child process
            // Set up input from previous pipe
            if (i > 0) {
                if (dup2(pipes[i-1][0], STDIN_FILENO) == -1) {
                    perror("dup2 failed");
                    exit(EXIT_FAILURE);
                }
            }
            
            // Set up output to next pipe
            if (i < cmd_count - 1) {
                if (dup2(pipes[i][1], STDOUT_FILENO) == -1) {
                    perror("dup2 failed");
                    exit(EXIT_FAILURE);
                }
            }

            // Close all pipe fds in child
            for (int j = 0; j < cmd_count - 1; j++) {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }

            // Parse and execute the command
            char *args[MAX_ARGS] = {NULL};
            char *input_file = NULL;
            char *output_file = NULL;
            int append_mode = 0;
            int arg_count = 0;

            // Parse command with potential redirections
            char *token = strtok(commands[i], " \t\n\r");
            while (token && arg_count < MAX_ARGS - 1) {
                if (strcmp(token, "<") == 0 && i == 0) {  // Input redirection only for first command
                    token = strtok(NULL, " \t\n\r");
                    if (token) input_file = token;
                }
                else if ((strcmp(token, ">") == 0 || strcmp(token, ">>") == 0) && i == cmd_count - 1) {  // Output redirection only for last command
                    append_mode = (token[1] == '>');
                    token = strtok(NULL, " \t\n\r");
                    if (token) output_file = token;
                }
                else {
                    args[arg_count++] = token;
                }
                token = strtok(NULL, " \t\n\r");
            }
            args[arg_count] = NULL;

            // Set up redirections if present
            if (input_file && setup_input_redirection(input_file) < 0) {
                printf("No such file or directory\n");
                exit(EXIT_FAILURE);
            }
            if (output_file && setup_output_redirection(output_file, append_mode) < 0) {
                exit(EXIT_FAILURE);
            }

            // Execute command
            execvp(args[0], args);
            printf("Command not found!\n");
            exit(EXIT_FAILURE);
        }
    }

    // Parent process: close all pipe fds
    for (int i = 0; i < cmd_count - 1; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }

    // Wait for all children
    for (int i = 0; i < cmd_count; i++) {
        int status;
        waitpid(pids[i], &status, 0);
    }

    return 1;
}

int parse_and_execute_pipeline(const char *command) {
    char *cmd_copy = strdup(command);
    char *commands[MAX_PIPE_COMMANDS];
    int cmd_count = 0;

    // Split command by pipes
    char *token = strtok(cmd_copy, "|");
    while (token && cmd_count < MAX_PIPE_COMMANDS) {
        // Trim whitespace
        while (*token && isspace(*token)) token++;
        
        // Skip empty commands
        if (*token) {
            commands[cmd_count] = strdup(token);
            cmd_count++;
        }
        token = strtok(NULL, "|");
    }

    if (cmd_count == 0) {
        free(cmd_copy);
        return 0;
    }

    int result = execute_pipeline(commands, cmd_count);

    // Cleanup
    for (int i = 0; i < cmd_count; i++) {
        free(commands[i]);
    }
    free(cmd_copy);

    return result;
}

int execute_command_background(const char *command) {
    // Remove the trailing &
    char *cmd_copy = strdup(command);
    size_t len = strlen(cmd_copy);
    if (len > 0 && cmd_copy[len - 1] == '&') {
        cmd_copy[len - 1] = '\0';
        // Remove any trailing whitespace
        len = strlen(cmd_copy);
        while (len > 0 && isspace(cmd_copy[len - 1])) {
            cmd_copy[len - 1] = '\0';
            len--;
        }
    }
    
    // Fork a child process
    pid_t pid = fork();
    
    if (pid < 0) {
        perror("fork failed");
        free(cmd_copy);
        return 0;
    }
    
    if (pid == 0) {  // Child process
        // Redirect stdin to /dev/null to prevent background process from reading from terminal
        int fd = open("/dev/null", O_RDONLY);
        if (fd >= 0) {
            dup2(fd, STDIN_FILENO);
            close(fd);
        }
        
        // Execute the command - check for pipe, redirection, or simple command
        if (strchr(cmd_copy, '|')) {
            parse_and_execute_pipeline(cmd_copy);
        } else if (strchr(cmd_copy, '<') || strchr(cmd_copy, '>')) {
            parse_and_execute_with_redirections(cmd_copy);
        } else {
            // Parse command into arguments
            char *args[64] = {NULL};
            char *saveptr;
            int arg_count = 0;
            
            char *token = strtok_r(cmd_copy, " \t\n\r", &saveptr);
            while (token && arg_count < 63) {
                args[arg_count++] = token;
                token = strtok_r(NULL, " \t\n\r", &saveptr);
            }
            args[arg_count] = NULL;
            
            execvp(args[0], args);
            printf("Command not found!\n");
        }
        
        exit(EXIT_FAILURE);
    } else {  // Parent process
        // Add to job list
        int job_id = add_job(&shell_info, pid, cmd_copy);
        printf("[%d] %d\n", job_id, pid);
        
        // Don't wait for the process to complete
        free(cmd_copy);
        return 1;
    }
}

int execute_command_sequence(const char *command) {
    char *cmd_copy = strdup(command);
    char *saveptr;
    int last_result = 1;

    // Split and execute commands one by one
    char *cmd = strtok_r(cmd_copy, ";", &saveptr);
    while (cmd) {
        // Trim whitespace
        while (isspace(*cmd)) cmd++;
        char *end = cmd + strlen(cmd) - 1;
        while (end > cmd && isspace(*end)) end--;
        *(end + 1) = '\0';

        if (*cmd) {  // Skip empty commands
            // Execute based on first token
            char *tmp = strdup(cmd);
            char *cmd_saveptr;
            char *first_token = strtok_r(tmp, " \t\n\r", &cmd_saveptr);
            
            if (first_token) {
                // Handle built-in commands
                if (strcmp(first_token, "hop") == 0 ||
                    strcmp(first_token, "reveal") == 0 ||
                    strcmp(first_token, "log") == 0 ||
                    strcmp(first_token, "activities") == 0 ||
                    strcmp(first_token, "ping") == 0 ||
                    strcmp(first_token, "fg") == 0 ||
                    strcmp(first_token, "bg") == 0) {
                    
                    // Parse arguments
                    char **args = malloc(64 * sizeof(char *));
                    int arg_count = 0;
                    args[arg_count++] = first_token;
                    
                    char *token;
                    while ((token = strtok_r(NULL, " \t\n\r", &cmd_saveptr)) != NULL) {
                        args[arg_count++] = strdup(token);
                    }
                    args[arg_count] = NULL;
                    
                    // Execute the built-in command
                    last_result = execute_atomic_command(args);
                    
                    // Clean up argument memory
                    for (int i = 1; i < arg_count; i++) {
                        free(args[i]);
                    }
                    free(args);
                }
                else {
                    // Non-built-in commands (pipes, redirections, regular commands)
                    if (strchr(cmd, '|')) {
                        last_result = parse_and_execute_pipeline(cmd);
                    } 
                    else if (strchr(cmd, '<') || strchr(cmd, '>')) {
                        last_result = parse_and_execute_with_redirections(cmd);
                    }
                    else {
                        // Regular command
                        char *args[64] = {NULL};
                        int arg_count = 0;
                        
                        // Reset tokenization
                        free(tmp);
                        tmp = strdup(cmd);
                        char *token = strtok_r(tmp, " \t\n\r", &cmd_saveptr);
                        
                        while (token && arg_count < 63) {
                            args[arg_count++] = token;
                            token = strtok_r(NULL, " \t\n\r", &cmd_saveptr);
                        }
                        args[arg_count] = NULL;
                        
                        last_result = execute_atomic_command(args);
                    }
                    
                    // Add non-built-in commands to log
                    add_to_log(&shell_info, cmd);
                }
            }
            free(tmp);
        }
        cmd = strtok_r(NULL, ";", &saveptr);
    }

    free(cmd_copy);
    return last_result;
}

int execute_command(const char *command) {
    // Check if the command ends with & (background execution)
    size_t len = strlen(command);
    if (len > 0 && command[len - 1] == '&') {
        return execute_command_background(command);
    }
    
    // Check for command sequences
    if (strchr(command, ';')) {
        return execute_command_sequence(command);
    }
    
    // Check for pipes
    if (strchr(command, '|')) {
        return parse_and_execute_pipeline(command);
    }
    
    // Check for redirections
    if (strchr(command, '<') || strchr(command, '>')) {
        return parse_and_execute_with_redirections(command);
    }
    
    // Simple command without pipes or redirections
    char *cmd_copy = strdup(command);
    char *args[64] = {NULL};
    char *saveptr;
    int arg_count = 0;

    char *token = strtok_r(cmd_copy, " \t\n\r", &saveptr);
    while (token && arg_count < 63) {
        args[arg_count++] = token;
        token = strtok_r(NULL, " \t\n\r", &saveptr);
    }
    args[arg_count] = NULL;

    int result = execute_atomic_command(args);
    free(cmd_copy);
    return result;
}
