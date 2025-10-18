#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "../include/shell.h"

static int parse_atomic(const char *input) {
    char *str = strdup(input);
    char *saveptr;
    char *token = strtok_r(str, " \t\n\r", &saveptr);
    
    if (!token) {
        free(str);
        return PARSER_INVALID;
    }

    while (token) {
        if (token[0] == '>' || token[0] == '<') {
            char *next = strtok_r(NULL, " \t\n\r", &saveptr);
            if (!next || !is_valid_name(next)) {
                free(str);
                return PARSER_INVALID;
            }
        } else if (!is_valid_name(token)) {
            free(str);
            return PARSER_INVALID;
        }
        token = strtok_r(NULL, " \t\n\r", &saveptr);
    }
    
    free(str);
    return PARSER_SUCCESS;
}

static int parse_cmd_group(const char *input) {
    char *str = strdup(input);
    char *saveptr;
    char *ptr = str;
    int pipe_count = 0;
    
    // Count pipes and check for consecutive pipes
    while (*ptr) {
        if (*ptr == '|') {
            pipe_count++;
            if (*(ptr + 1) == '|') {
                free(str);
                return PARSER_INVALID;  // Detect double pipe ||
            }
        }
        ptr++;
    }

    char *token = strtok_r(str, "|", &saveptr);
    if (!token) {
        free(str);
        return PARSER_INVALID;
    }

    int cmd_count = 0;
    while (token) {
        // Skip whitespace
        while (isspace(*token)) token++;
        
        // Empty command between pipes
        if (!*token) {
            free(str);
            return PARSER_INVALID;
        }

        if (parse_atomic(token) == PARSER_INVALID) {
            free(str);
            return PARSER_INVALID;
        }

        cmd_count++;
        token = strtok_r(NULL, "|", &saveptr);
    }

    // Check if number of commands matches pipes + 1
    if (cmd_count != pipe_count + 1) {
        free(str);
        return PARSER_INVALID;
    }

    free(str);
    return PARSER_SUCCESS;
}

static int parse_shell_cmd(const char *input) {
    char *str = strdup(input);
    char *ptr = str;
    
    // Check for invalid operators && and ||
    while (*ptr) {
        if ((*ptr == '&' && *(ptr + 1) == '&') ||
            (*ptr == '|' && *(ptr + 1) == '|')) {
            free(str);
            return PARSER_INVALID;
        }
        ptr++;
    }

    char *saveptr;
    char *token = strtok_r(str, "&;", &saveptr);
    
    if (!token) {
        free(str);
        return PARSER_INVALID;
    }

    while (token) {
        while (isspace(*token)) token++;
        
        if (!*token || parse_cmd_group(token) == PARSER_INVALID) {
            free(str);
            return PARSER_INVALID;
        }

        token = strtok_r(NULL, "&;", &saveptr);
    }

    free(str);
    return PARSER_SUCCESS;
}

int parse_input(const char *input) {
    // Skip leading whitespace
    while (isspace(*input)) input++;
    
    // Empty input is valid
    if (!*input) return PARSER_SUCCESS;
    
    return parse_shell_cmd(input);
}
