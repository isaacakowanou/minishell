# MiniShell

Simple Unix shell written in C. Supports basic shell features like pipes, redirection, and background processes.

## What it does

Built a shell from scratch to understand how shells actually work under the hood. It's like a tiny version of bash.

## Features

**Built-in commands:**
- `cd` - change directory
- `pwd` - print working directory  
- `echo` - print text
- `clear` - clear screen
- `history` - show command history
- `help` - list commands
- `exit` - quit the shell

**Advanced stuff:**
- Input/output redirection (`>`, `<`)
- Piping (`|`)
- Background processes (`&`)
- Command history (stores last 100 commands)

## How to compile and run

```bash
# Compile
gcc -o minishell minishell.c -Wall

# Run
./minishell
```

Or just use the Makefile:
```bash
make
./minishell
```

## Example usage

```bash
# Basic commands
ls -la
cat file.txt

# Redirection
echo "hello world" > output.txt
cat < input.txt

# Piping
ls | grep .txt
ps aux | grep minishell

# Background process
sleep 10 &
```

## How it works

The shell runs a simple loop:
1. Display prompt
2. Read user input
3. Parse the command
4. Execute it (fork + exec for external commands)
5. Wait for completion (unless background)
6. Repeat

**For piping:** Creates a pipe, forks twice, connects stdout of first command to stdin of second command using `dup2()`.

**For redirection:** Opens the file, uses `dup2()` to redirect file descriptors, then executes the command.

**For background:** Forks but doesn't wait - just prints the PID and continues.

## Technical details

- ~540 lines of C
- Uses `fork()`, `execvp()`, `wait()`, `pipe()`, `dup2()`
- Stores history in a fixed-size array
- Built-in commands handled differently (no fork needed)

## What I learned

- How shells parse and execute commands
- Process creation and management in Unix
- File descriptor manipulation
- Inter-process communication with pipes
- Why memory management in C is a pain

## Known issues

- No support for quoted arguments (can't do `echo "hello world"`)
- No tab completion
- No arrow key history navigation  
- Ctrl+C kills the shell instead of just the current command
- Simple error messages
- Probably has memory leaks somewhere

## Future improvements

- Add signal handling for Ctrl+C
- Tab completion
- Arrow key support for history
- Environment variables
- Better error messages
- Fix any memory leaks (need to run valgrind)

## Why I built this

Wanted to understand how shells work instead of just using them. Building one from scratch taught me way more about Unix system calls than any tutorial could.

Also learned that parsing commands is harder than it looks.
