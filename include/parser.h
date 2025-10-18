#ifndef PARSER_H
#define PARSER_H

// Parser functions
int parse_input(const char *input);
int parse_and_execute_pipeline(const char *command);
int parse_and_execute_with_redirections(const char *command);

#endif
