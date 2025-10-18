#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pwd.h>
#include <ctype.h>
#include <sys/types.h>
#include <limits.h>
#include "../include/shell.h"

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

ShellInfo shell_info;  // Global shell_info variable

void initialize_shell_info(ShellInfo *info) {
    // Get username
    struct passwd *pw = getpwuid(getuid());
    if (pw) {
        strncpy(info->username, pw->pw_name, sizeof(info->username) - 1);
    } else {
        strcpy(info->username, "unknown");
    }

    // Get hostname
    if (gethostname(info->hostname, sizeof(info->hostname)) != 0) {
        strcpy(info->hostname, "unknown");
    }

    // Get and store home directory
    if (getcwd(info->home_dir, sizeof(info->home_dir)) == NULL) {
        perror("getcwd error");
        exit(EXIT_FAILURE);
    }
    
    // Initialize previous directory as empty (no previous directory yet)
    info->previous_dir[0] = '\0';
    
    // Initialize the job tracking
    initialize_jobs(info);
}

void update_current_dir(ShellInfo *info) {
    char temp_path[1024];
    if (getcwd(temp_path, sizeof(temp_path)) == NULL) {
        perror("getcwd error");
        exit(EXIT_FAILURE);
    }

    // Check if current path starts with home directory
    if (strncmp(temp_path, info->home_dir, strlen(info->home_dir)) == 0) {
        // Replace home directory path with ~
        snprintf(info->current_dir, sizeof(info->current_dir), "~%s", 
                temp_path + strlen(info->home_dir));
    } else {
        strncpy(info->current_dir, temp_path, sizeof(info->current_dir) - 1);
    }
}

void display_prompt(ShellInfo *info) {
    update_current_dir(info);
    printf("<%s@%s:%s> ", info->username, info->hostname, info->current_dir);
    fflush(stdout);  // Ensure prompt is displayed immediately
}

void update_directories(ShellInfo *info, const char *new_dir) {
    // Store current directory as previous before changing
    if (getcwd(info->previous_dir, sizeof(info->previous_dir)) == NULL) {
        perror("getcwd error");
        return;
    }
    
    // Change to new directory
    if (chdir(new_dir) == 0) {
        update_current_dir(info);
    }
}

int is_valid_name(const char *str) {
    if (!str || !*str) return 0;
    
    // Skip leading whitespace
    while (isspace(*str)) str++;
    if (!*str) return 0;
    
    // Check each character
    while (*str) {
        if (*str == '|' || *str == '&' || *str == '>' || 
            *str == '<' || *str == ';' || isspace(*str))
            return 0;
        str++;
    }
    return 1;
}

int is_valid_redirection(const char *str) {
    if (!str || !*str) return 0;
    
    // Skip leading whitespace
    while (isspace(*str)) str++;
    
    // Check for input redirection
    if (*str == '<') {
        str++;
        while (isspace(*str)) str++;
        return is_valid_name(str);
    }
    
    // Check for output redirection
    if (*str == '>') {
        str++;
        if (*str == '>') str++; // Handle >>
        while (isspace(*str)) str++;
        return is_valid_name(str);
    }
    
    return 0;
}
