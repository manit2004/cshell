#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include "../include/shell.h"

int main() {
    char input[1024];
    memset(&shell_info.previous_dir, 0, sizeof(shell_info.previous_dir));

    // Initialize shell information
    initialize_shell_info(&shell_info);
    initialize_log(&shell_info);
    
    // Set up signal handlers
    setup_signal_handlers();

    while (1) {
        // Check for completed background processes
        check_jobs(&shell_info);
        
        // Display prompt
        display_prompt(&shell_info);
        
        // Read user input
        if (fgets(input, sizeof(input), stdin) == NULL) {
            // Handle EOF (Ctrl+D)
            handle_eof();
            break; // This line won't be reached due to exit() in handle_eof()
        }
        
        // Remove trailing newline
        size_t len = strlen(input);
        if (len > 0 && input[len - 1] == '\n') {
            input[len - 1] = '\0';
        }
        
        // Skip empty input
        if (!input[0]) continue;
        
        // Check for exit command
        if (strcmp(input, "exit") == 0) {
            break;
        }
        
        // Log the command (except built-in commands which are handled separately)
        if (strncmp(input, "hop", 3) != 0 && 
            strncmp(input, "reveal", 6) != 0 &&
            strncmp(input, "log", 3) != 0) {
            add_to_log(&shell_info, input);
        }
        
        // Parse and execute the command
        if (parse_input(input) == PARSER_SUCCESS) {
            execute_command(input);
        } else {
            printf("Invalid Syntax!\n");
        }
    }

    // Send SIGKILL to all child processes before exiting
    for (int i = 0; i < MAX_JOBS; i++) {
        if (shell_info.jobs[i].running) {
            kill(shell_info.jobs[i].pid, SIGKILL);
        }
    }

    return 0;
}
