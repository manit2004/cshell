# Modular C Shell (cshell)

A modular implementation of a custom shell with advanced features like job control, command logging, and pipeline execution.

## Project Structure

```
shell/
├── src/                    # Source files
│   ├── main.c             # Main entry point and shell loop
│   ├── shell_core.c       # Core shell functionality (initialization, prompt, etc.)
│   ├── commands.c         # Built-in command implementations
│   ├── execution.c        # Command execution engine
│   ├── parser.c           # Command parsing and validation
│   ├── jobs.c             # Background job management
│   ├── logger.c           # Command history logging
│   └── signals.c          # Signal handling (Ctrl+C, Ctrl+Z, etc.)
├── include/               # Header files
│   ├── shell.h           # Main header file (includes all modules)
│   ├── shell_types.h     # Data structure definitions
│   ├── shell_core.h      # Core function declarations
│   ├── commands.h        # Built-in command declarations
│   ├── execution.h       # Execution function declarations
│   ├── parser.h          # Parser function declarations
│   ├── jobs.h            # Job management declarations
│   ├── logger.h          # Logging function declarations
│   └── signals.h         # Signal handling declarations
├── obj/                  # Object files (generated during build)
├── bin/                  # Binary files (generated during build)
├── Makefile             # Build configuration
└── README.md            # This file
```

## Module Breakdown

### 1. Core Module (`shell_core.c`)
- **Purpose**: Fundamental shell operations
- **Functions**:
  - `initialize_shell_info()` - Initialize shell state
  - `display_prompt()` - Show shell prompt
  - `update_current_dir()` - Update directory tracking
  - `is_valid_name()` - Input validation utilities

### 2. Commands Module (`commands.c`)
- **Purpose**: Built-in command implementations
- **Commands Implemented**:
  - `hop` - Directory navigation
  - `reveal` - Directory listing with flags
  - `log` - Command history management
  - `activities` - Show running background jobs
  - `ping` - Send signals to processes
  - `fg` - Bring background job to foreground
  - `bg` - Resume stopped job in background

### 3. Execution Module (`execution.c`)
- **Purpose**: Command execution engine
- **Features**:
  - Pipeline execution (`|`)
  - Input/Output redirection (`<`, `>`, `>>`)
  - Background execution (`&`)
  - Command sequences (`;`)
  - External command execution

### 4. Parser Module (`parser.c`)
- **Purpose**: Input parsing and syntax validation
- **Functions**:
  - `parse_input()` - Main parsing entry point
  - `parse_atomic()` - Single command validation
  - `parse_cmd_group()` - Pipeline validation
  - `parse_shell_cmd()` - Complete command validation

### 5. Jobs Module (`jobs.c`)
- **Purpose**: Background job management
- **Features**:
  - Job creation and tracking
  - Process status monitoring
  - Job completion detection
  - Job control operations

### 6. Logger Module (`logger.c`)
- **Purpose**: Command history management
- **Features**:
  - Persistent command history
  - History file management
  - Command deduplication
  - History size limiting

### 7. Signals Module (`signals.c`)
- **Purpose**: Signal handling for process control
- **Signals Handled**:
  - `SIGINT` (Ctrl+C) - Interrupt foreground process
  - `SIGTSTP` (Ctrl+Z) - Stop foreground process
  - `EOF` (Ctrl+D) - Exit shell gracefully

## Building and Running

### Prerequisites
- GCC compiler
- Make utility
- POSIX-compliant system (Linux/Unix)

### Build Commands

```bash
# Standard build
make

# Debug build (with debug symbols)
make debug

# Release build (optimized)
make release

# Clean build artifacts
make clean

# Clean and rebuild
make rebuild

# Run the shell
make run

# Install system-wide
sudo make install

# Uninstall
sudo make uninstall
```

### Manual Build
```bash
# Create directories
mkdir -p obj bin

# Compile all source files
gcc -Wall -Wextra -std=c99 -Iinclude -c src/*.c
mv *.o obj/

# Link to create executable
gcc obj/*.o -o bin/shell

# Run
./bin/shell
```

## Features

### Built-in Commands
- **hop [directory]** - Change directory with `~` and `-` support
- **reveal [-a] [-l] [directory]** - List directory contents
- **log** - Show command history
- **log purge** - Clear command history
- **log execute <index>** - Execute command from history
- **activities** - Show background jobs
- **ping <pid> <signal>** - Send signal to process
- **fg [job_id]** - Bring job to foreground
- **bg [job_id]** - Resume job in background

### Advanced Features
- **Pipelines**: `command1 | command2 | command3`
- **Redirections**: 
  - Input: `command < file`
  - Output: `command > file`
  - Append: `command >> file`
- **Background execution**: `command &`
- **Command sequences**: `command1 ; command2 ; command3`
- **Job control**: Ctrl+Z to stop, fg/bg to manage
- **Signal handling**: Ctrl+C for interruption
- **Command history**: Persistent across sessions

### Error Handling
- Input validation and syntax checking
- Proper error messages for invalid commands
- Graceful handling of system call failures
- Memory management and leak prevention

## Design Benefits

### Modularity
- **Separation of Concerns**: Each module handles a specific aspect
- **Maintainability**: Easy to modify individual components
- **Testability**: Modules can be tested independently
- **Reusability**: Components can be reused in other projects

### Scalability
- **Easy Extension**: New commands can be added easily
- **Feature Addition**: New modules can be added without affecting existing code
- **Code Organization**: Clear structure makes navigation simple

### Code Quality
- **Clean Interfaces**: Well-defined header files
- **Consistent Style**: Uniform coding standards
- **Documentation**: Clear function and module documentation
- **Error Handling**: Robust error checking throughout

## Development

### Adding New Commands
1. Add function declaration to `include/commands.h`
2. Implement function in `src/commands.c`
3. Add command recognition in `execute_atomic_command()`
4. Update help documentation

### Adding New Features
1. Determine appropriate module (or create new one)
2. Add declarations to relevant header file
3. Implement functionality in source file
4. Update `include/shell.h` if needed
5. Test thoroughly

### Debugging
- Use `make debug` for debug build
- Enable additional logging with `-DDEBUG` flag
- Use tools like `gdb`, `valgrind` for memory debugging
- Check return values and error conditions

## License

This project is part of an operating systems course and is intended for educational purposes.

---

**Note**: This modular design provides a solid foundation for shell development and can be easily extended with additional features like command completion, aliases, scripting support, and more.
