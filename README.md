[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/NwRY1vBU)
# Mini Shell - Operating Systems Lab 3

A Unix-like shell implementation in C++ with support for command execution, pipes, I/O redirection, background processes, and wildcard expansion.

## Features

### Core Functionality
- ✅ Command execution with arguments
- ✅ Pipe chains (`|`) for connecting multiple commands
- ✅ Input/Output redirection (`<`, `>`, `>>`)
- ✅ Error redirection (`2>`, `>>&`)
- ✅ Background process execution (`&`)
- ✅ Built-in commands (`exit`, `cd`, `pwd`)
- ✅ Signal handling (Ctrl-C ignored in shell)
- ✅ Process logging to `log.txt`

### Bonus Features
- ✅ Wildcard expansion (`*`, `?`)
  - `echo *` - lists all files in current directory
  - `echo *.cc` - lists all .cc files
  - `ls /tmp/*` - lists all files in /tmp directory

## Building the Project

### Prerequisites
- g++ compiler with C++11 support
- Make utility
- Unix/Linux environment

### Compilation
```bash
make
```

### Clean Build
```bash
make clean
make
```

## Usage

### Running the Shell
```bash
./myshell
```

### Example Commands

**Basic commands:**
```bash
ls -al
pwd
cd ..
```

**Output redirection:**
```bash
ls -al > output.txt
echo "Hello" >> output.txt
cat < input.txt
```

**Error redirection:**
```bash
cat nonexistent.txt 2> error.txt
```

**Pipes:**
```bash
ls -al | grep command
cat file.txt | grep "search" | wc -l
```

**Background processes:**
```bash
sleep 10 &
```

**Wildcards:**
```bash
echo *
echo *.cc
ls *.h
```

**Exit shell:**
```bash
exit
```

## Project Structure

```
.
├── command.cc          # Main command execution logic
├── command.h           # Command structures and declarations
├── tokenizer.cc        # Token parsing implementation
├── tokenizer.h         # Token type definitions
├── Makefile           # Build configuration
├── log.txt            # Process execution log (generated)
└── testcases/         # Test scripts
    ├── run_all_and_sum.sh
    └── *.sh           # Individual test cases
```

## Architecture

### Components

1. **Tokenizer** - Parses input into tokens (commands, arguments, operators)
2. **Parser** - Builds command structures from tokens
3. **Executor** - Handles process creation, pipes, and redirection
4. **Signal Handlers** - Manages SIGINT and SIGCHLD signals

### Data Structures

**SimpleCommand**
- Stores command and its arguments
- Dynamic array of argument strings

**Command**
- Array of SimpleCommand objects (for pipes)
- I/O redirection file names
- Background execution flag
- Append mode flag

## Testing

### Run All Tests
```bash
make test
```

### Run Individual Test
```bash
cd testcases
bash basic_ls_al.sh
```

### Test Coverage
- Basic command execution
- Echo functionality
- Output redirection and append
- Input redirection
- Pipe operations
- Background processes
- Directory navigation
- Error redirection
- Process logging

## Implementation Details

### Process Creation
- Uses `fork()` to create child processes
- Uses `execvp()` to execute commands
- Parent waits with `waitpid()` for foreground processes

### Pipe Implementation
- Creates pipe for each intermediate command
- Chains stdin/stdout between processes
- Properly closes unused file descriptors

### I/O Redirection
- Uses `open()` with appropriate flags
- Uses `dup2()` to redirect file descriptors
- Supports truncate (`>`) and append (`>>`) modes

### Signal Handling
- **SIGINT** - Shell ignores Ctrl-C
- **SIGCHLD** - Logs child process termination

### Wildcard Expansion
- Uses `glob()` system call
- Expands `*` and `?` patterns
- Sorts results alphabetically
- Preserves pattern if no matches

## Built-in Commands

### exit
Terminates the shell gracefully.
```bash
exit
```

### cd [directory]
Changes current working directory.
```bash
cd /tmp
cd ..
cd          # Goes to HOME directory
```

### pwd
Prints current working directory (via system command).

## Log File

The shell maintains a `log.txt` file that records:
- Each command execution
- Child process terminations
- Timestamps for process events

## Scoring

Each test case awards **2 points** when passed. Total possible score: **22 points**

## Known Limitations

- Wildcard expansion happens before redirection token processing
- No support for environment variable expansion
- No command history or line editing features
- Limited error recovery for malformed commands

## Authors

Operating Systems Lab - CC373
Faculty of Engineering, Alexandria University

## License

This project is part of an academic assignment for educational purposes.
