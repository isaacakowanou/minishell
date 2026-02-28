/*
 * MiniShell - A simple Unix shell implementation in C
 * 
 * Features:
 * - Execute commands with arguments
 * - Built-in commands (cd, exit, help, pwd, echo, clear)
 * - Input/Output redirection (>, <)
 * - Piping (|)
 * - Background processes (&)
 * - Command history
 * 
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>

#define MAX_INPUT 1024
#define MAX_ARGS 64
#define MAX_HISTORY 100

// Colors for output
#define COLOR_RESET   "\x1b[0m"
#define COLOR_GREEN   "\x1b[32m"
#define COLOR_BLUE    "\x1b[34m"
#define COLOR_CYAN    "\x1b[36m"
#define COLOR_YELLOW  "\x1b[33m"

// Command history
char history[MAX_HISTORY][MAX_INPUT];
int history_count = 0;

// Function declarations
void print_prompt();
char* read_input();
char** parse_input(char* input);
int execute_command(char** args);
int execute_builtin(char** args);
int handle_redirection(char** args);
int handle_pipe(char* input);
void add_to_history(char* input);
void print_history();

// Built-in command functions
int shell_cd(char** args);
int shell_exit(char** args);
int shell_help(char** args);
int shell_pwd(char** args);
int shell_echo(char** args);
int shell_clear(char** args);
int shell_history(char** args);

// Built-in commands list
char* builtin_commands[] = {
    "cd",
    "exit",
    "help",
    "pwd",
    "echo",
    "clear",
    "history"
};

int (*builtin_functions[])(char**) = {
    &shell_cd,
    &shell_exit,
    &shell_help,
    &shell_pwd,
    &shell_echo,
    &shell_clear,
    &shell_history
};

int num_builtins() {
    return sizeof(builtin_commands) / sizeof(char*);
}

/*
 * Main shell loop
 */
int main() {
    char* input;
    char** args;
    int status = 1;

    // Welcome message
    printf("\n");
    printf(COLOR_CYAN "╔══════════════════════════════════════╗\n" COLOR_RESET);
    printf(COLOR_CYAN "║       " COLOR_YELLOW "Welcome to MiniShell" COLOR_CYAN "        ║\n" COLOR_RESET);
    printf(COLOR_CYAN "║   " COLOR_RESET "A simple Unix shell in C" COLOR_CYAN "      ║\n" COLOR_RESET);
    printf(COLOR_CYAN "║   " COLOR_RESET "Type 'help' for commands" COLOR_CYAN "       ║\n" COLOR_RESET);
    printf(COLOR_CYAN "╚══════════════════════════════════════╝\n" COLOR_RESET);
    printf("\n");

    // Main loop
    do {
        print_prompt();
        input = read_input();
        
        if (input == NULL || strlen(input) == 0) {
            free(input);
            continue;
        }

        add_to_history(input);

        // Check for pipes
        if (strchr(input, '|') != NULL) {
            status = handle_pipe(input);
        } else {
            args = parse_input(input);
            status = execute_command(args);
            free(args);
        }

        free(input);
    } while (status);

    return 0;
}

/*
 * Print the shell prompt
 */
void print_prompt() {
    char cwd[1024];
    char* user = getenv("USER");
    
    if (getcwd(cwd, sizeof(cwd)) != NULL) {
        printf(COLOR_GREEN "%s" COLOR_RESET ":" COLOR_BLUE "%s" COLOR_RESET "$ ", 
               user != NULL ? user : "minishell", cwd);
    } else {
        printf(COLOR_GREEN "minishell" COLOR_RESET "$ ");
    }
    fflush(stdout);
}

/*
 * Read input from user
 */
char* read_input() {
    char* input = malloc(MAX_INPUT * sizeof(char));
    if (!input) {
        fprintf(stderr, "minishell: allocation error\n");
        exit(EXIT_FAILURE);
    }

    if (fgets(input, MAX_INPUT, stdin) == NULL) {
        if (feof(stdin)) {
            printf("\n");
            exit(EXIT_SUCCESS);
        } else {
            perror("minishell: read error");
            exit(EXIT_FAILURE);
        }
    }

    // Remove newline
    input[strcspn(input, "\n")] = 0;
    return input;
}

/*
 * Parse input into arguments
 */
char** parse_input(char* input) {
    int position = 0;
    char** tokens = malloc(MAX_ARGS * sizeof(char*));
    char* token;

    if (!tokens) {
        fprintf(stderr, "minishell: allocation error\n");
        exit(EXIT_FAILURE);
    }

    token = strtok(input, " \t\r\n\a");
    while (token != NULL) {
        tokens[position] = token;
        position++;

        if (position >= MAX_ARGS) {
            fprintf(stderr, "minishell: too many arguments\n");
            break;
        }

        token = strtok(NULL, " \t\r\n\a");
    }
    tokens[position] = NULL;
    return tokens;
}

/*
 * Execute a command
 */
int execute_command(char** args) {
    if (args[0] == NULL) {
        return 1;
    }

    // Check for built-in commands
    if (execute_builtin(args) != -1) {
        return 1;
    }

    // Check for redirection
    if (handle_redirection(args) != -1) {
        return 1;
    }

    // Check for background process
    int background = 0;
    int i = 0;
    while (args[i] != NULL) {
        if (strcmp(args[i], "&") == 0) {
            background = 1;
            args[i] = NULL;
            break;
        }
        i++;
    }

    // Fork and execute
    pid_t pid = fork();
    
    if (pid == 0) {
        // Child process
        if (execvp(args[0], args) == -1) {
            fprintf(stderr, "minishell: command not found: %s\n", args[0]);
        }
        exit(EXIT_FAILURE);
    } else if (pid < 0) {
        perror("minishell: fork error");
    } else {
        // Parent process
        if (!background) {
            int status;
            waitpid(pid, &status, 0);
        } else {
            printf("[Background] PID: %d\n", pid);
        }
    }

    return 1;
}

/*
 * Execute built-in command
 */
int execute_builtin(char** args) {
    for (int i = 0; i < num_builtins(); i++) {
        if (strcmp(args[0], builtin_commands[i]) == 0) {
            return (*builtin_functions[i])(args);
        }
    }
    return -1;
}

/*
 * Handle input/output redirection
 */
int handle_redirection(char** args) {
    int i = 0;
    int fd;
    
    while (args[i] != NULL) {
        if (strcmp(args[i], ">") == 0) {
            // Output redirection
            if (args[i + 1] == NULL) {
                fprintf(stderr, "minishell: syntax error near '>'\n");
                return 0;
            }

            args[i] = NULL;
            
            pid_t pid = fork();
            if (pid == 0) {
                fd = open(args[i + 1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (fd < 0) {
                    perror("minishell: open error");
                    exit(EXIT_FAILURE);
                }
                
                dup2(fd, STDOUT_FILENO);
                close(fd);
                
                if (execvp(args[0], args) == -1) {
                    fprintf(stderr, "minishell: command not found: %s\n", args[0]);
                }
                exit(EXIT_FAILURE);
            } else if (pid > 0) {
                int status;
                waitpid(pid, &status, 0);
            }
            return 0;
        } 
        else if (strcmp(args[i], "<") == 0) {
            // Input redirection
            if (args[i + 1] == NULL) {
                fprintf(stderr, "minishell: syntax error near '<'\n");
                return 0;
            }

            args[i] = NULL;
            
            pid_t pid = fork();
            if (pid == 0) {
                fd = open(args[i + 1], O_RDONLY);
                if (fd < 0) {
                    perror("minishell: open error");
                    exit(EXIT_FAILURE);
                }
                
                dup2(fd, STDIN_FILENO);
                close(fd);
                
                if (execvp(args[0], args) == -1) {
                    fprintf(stderr, "minishell: command not found: %s\n", args[0]);
                }
                exit(EXIT_FAILURE);
            } else if (pid > 0) {
                int status;
                waitpid(pid, &status, 0);
            }
            return 0;
        }
        i++;
    }
    
    return -1;
}

/*
 * Handle piping between commands
 */
int handle_pipe(char* input) {
    char* commands[MAX_ARGS];
    int num_commands = 0;
    
    // Split by pipe
    char* token = strtok(input, "|");
    while (token != NULL && num_commands < MAX_ARGS) {
        commands[num_commands] = token;
        num_commands++;
        token = strtok(NULL, "|");
    }
    commands[num_commands] = NULL;
    
    if (num_commands < 2) {
        fprintf(stderr, "minishell: pipe error\n");
        return 1;
    }
    
    int pipes[num_commands - 1][2];
    
    // Create pipes
    for (int i = 0; i < num_commands - 1; i++) {
        if (pipe(pipes[i]) < 0) {
            perror("minishell: pipe error");
            return 1;
        }
    }
    
    // Execute commands
    for (int i = 0; i < num_commands; i++) {
        pid_t pid = fork();
        
        if (pid == 0) {
            // Not first command: read from previous pipe
            if (i > 0) {
                dup2(pipes[i - 1][0], STDIN_FILENO);
            }
            
            // Not last command: write to next pipe
            if (i < num_commands - 1) {
                dup2(pipes[i][1], STDOUT_FILENO);
            }
            
            // Close all pipe file descriptors
            for (int j = 0; j < num_commands - 1; j++) {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }
            
            // Execute command
            char** args = parse_input(commands[i]);
            if (execvp(args[0], args) == -1) {
                fprintf(stderr, "minishell: command not found: %s\n", args[0]);
            }
            exit(EXIT_FAILURE);
        } else if (pid < 0) {
            perror("minishell: fork error");
        }
    }
    
    // Close all pipes in parent
    for (int i = 0; i < num_commands - 1; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }
    
    // Wait for all children
    for (int i = 0; i < num_commands; i++) {
        wait(NULL);
    }
    
    return 1;
}

/*
 * Add command to history
 */
void add_to_history(char* input) {
    if (strlen(input) == 0) return;
    
    if (history_count < MAX_HISTORY) {
        strcpy(history[history_count], input);
        history_count++;
    } else {
        // Shift history
        for (int i = 0; i < MAX_HISTORY - 1; i++) {
            strcpy(history[i], history[i + 1]);
        }
        strcpy(history[MAX_HISTORY - 1], input);
    }
}

/*
 * Print command history
 */
void print_history() {
    for (int i = 0; i < history_count; i++) {
        printf("  %d  %s\n", i + 1, history[i]);
    }
}

// ============ BUILT-IN COMMANDS ============

/*
 * Change directory
 */
int shell_cd(char** args) {
    if (args[1] == NULL) {
        char* home = getenv("HOME");
        if (home != NULL) {
            chdir(home);
        }
    } else {
        if (chdir(args[1]) != 0) {
            perror("minishell: cd");
        }
    }
    return 1;
}

/*
 * Exit shell
 */
int shell_exit(char** args) {
    printf(COLOR_CYAN "Goodbye! 👋\n" COLOR_RESET);
    return 0;
}

/*
 * Print help information
 */
int shell_help(char** args) {
    printf("\n" COLOR_YELLOW "MiniShell - Available Commands:\n" COLOR_RESET);
    printf("═════════════════════════════════════\n\n");
    
    printf(COLOR_GREEN "Built-in Commands:\n" COLOR_RESET);
    printf("  cd [dir]      - Change directory\n");
    printf("  pwd           - Print working directory\n");
    printf("  echo [text]   - Print text to stdout\n");
    printf("  clear         - Clear the screen\n");
    printf("  history       - Show command history\n");
    printf("  help          - Show this help message\n");
    printf("  exit          - Exit the shell\n\n");
    
    printf(COLOR_GREEN "Features:\n" COLOR_RESET);
    printf("  Redirection:  > (output), < (input)\n");
    printf("  Piping:       | (connect commands)\n");
    printf("  Background:   & (run in background)\n\n");
    
    printf(COLOR_GREEN "Examples:\n" COLOR_RESET);
    printf("  ls -la\n");
    printf("  cat file.txt | grep hello\n");
    printf("  echo 'Hello World' > output.txt\n");
    printf("  sleep 10 &\n\n");
    
    return 1;
}

/*
 * Print working directory
 */
int shell_pwd(char** args) {
    char cwd[1024];
    if (getcwd(cwd, sizeof(cwd)) != NULL) {
        printf("%s\n", cwd);
    } else {
        perror("minishell: pwd");
    }
    return 1;
}

/*
 * Echo text to stdout
 */
int shell_echo(char** args) {
    for (int i = 1; args[i] != NULL; i++) {
        printf("%s", args[i]);
        if (args[i + 1] != NULL) {
            printf(" ");
        }
    }
    printf("\n");
    return 1;
}

/*
 * Clear the screen
 */
int shell_clear(char** args) {
    printf("\033[2J\033[H");
    return 1;
}

/*
 * Show command history
 */
int shell_history(char** args) {
    printf("\n" COLOR_YELLOW "Command History:\n" COLOR_RESET);
    printf("═════════════════\n");
    print_history();
    printf("\n");
    return 1;
}
