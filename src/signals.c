#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include "../include/shell.h"

void setup_signal_handlers() {
    // Set up signal handlers
    struct sigaction sa_int, sa_tstp;
    
    // Set up SIGINT handler (Ctrl-C)
    sa_int.sa_handler = handle_sigint;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = 0;
    sigaction(SIGINT, &sa_int, NULL);
    
    // Set up SIGTSTP handler (Ctrl-Z)
    sa_tstp.sa_handler = handle_sigtstp;
    sigemptyset(&sa_tstp.sa_mask);
    sa_tstp.sa_flags = 0;
    sigaction(SIGTSTP, &sa_tstp, NULL);
}

void handle_sigint(int sig) {
    (void)sig; // Suppress unused parameter warning
    // Print newline and prompt again
    printf("\n");
    fflush(stdout);
}

void handle_sigtstp(int sig) {
    (void)sig; // Suppress unused parameter warning
    // If there's a foreground process, send SIGTSTP and move to background
    if (shell_info.foreground_pid > 0) {
        // Send the signal to stop the process
        kill(-shell_info.foreground_pid, SIGTSTP);
        
        // Add it to the job list as stopped
        int job_id = add_job(&shell_info, shell_info.foreground_pid, shell_info.foreground_cmd);
        
        // Mark it as stopped
        for (int i = 0; i < MAX_JOBS; i++) {
            if (shell_info.jobs[i].running && shell_info.jobs[i].pid == shell_info.foreground_pid) {
                shell_info.jobs[i].stopped = 1;
                break;
            }
        }
        
        printf("\n[%d] Stopped %s\n", job_id, shell_info.foreground_cmd);
        
        // Reset foreground process tracking
        shell_info.foreground_pid = 0;
        shell_info.foreground_cmd[0] = '\0';
        
        // Return to shell prompt
        display_prompt(&shell_info);
        fflush(stdout);
    } else {
        // Just redisplay the prompt
        printf("\n");
        display_prompt(&shell_info);
        fflush(stdout);
    }
}

void handle_eof() {
    printf("logout\n");
    
    // Send SIGKILL to all child processes
    for (int i = 0; i < MAX_JOBS; i++) {
        if (shell_info.jobs[i].running) {
            kill(shell_info.jobs[i].pid, SIGKILL);
        }
    }
    
    // Exit the shell
    exit(0);
}
