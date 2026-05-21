#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h> 
#include <readline/readline.h> 
#include <readline/history.h>  

#define MAX_INPUT 1024
#define MAX_ARGS 100

// --- CLI Color Codes (Standard) ---
#define COLOR_RESET   "\033[0m"
#define COLOR_ERROR   "\033[1;31m" 
#define COLOR_HELP    "\033[1;36m" 
#define COLOR_INFO    "\033[1;33m" 
#define RL_COLOR_RESET   "\001\033[0m\002"
#define RL_COLOR_PROMPT  "\001\033[1;32m\002" 
#define RL_COLOR_DIR     "\001\033[1;34m\002" 

/* =========================================
   BUILT-IN COMMAND IMPLEMENTATIONS
   ========================================= */

int builtin_cd(char **args) {
    if (args[1] == NULL) {
        fprintf(stderr, COLOR_ERROR "Chill-Shell: expected argument to \"cd\"\n" COLOR_RESET);
    } else {
        if (chdir(args[1]) != 0) {
            perror(COLOR_ERROR "Chill-Shell cd failed" COLOR_RESET);
        }
    }
    return 1;
}

int builtin_kill(char **args) {
    if (args[1] == NULL) {
        fprintf(stderr, COLOR_ERROR "Chill-Shell: kill requires a PID (e.g., kill 1234)\n" COLOR_RESET);
        return 1;
    }

    int pid;
    int sig = SIGTERM; // 15 

    // Check if the user provided a specific signal
    if (args[1][0] == '-') {
        sig = atoi(&args[1][1]); 
        
        if (args[2] == NULL) {
            fprintf(stderr, COLOR_ERROR "Chill-Shell: kill requires a PID\n" COLOR_RESET);
            return 1;
        }
        pid = atoi(args[2]);
    } else {
        // No signal specified
        pid = atoi(args[1]);
    }

    
    if (kill(pid, sig) == 0) {
        printf(COLOR_INFO "Sent signal %d to process %d\n" COLOR_RESET, sig, pid);
    } else {
        perror(COLOR_ERROR "Chill-Shell kill failed" COLOR_RESET);
    }
    
    return 1;
}

int builtin_help(char **args) {
    printf(COLOR_HELP "--- Chill-Shell Project ---\n" COLOR_RESET);
    printf("Built-in commands:\n");
    printf(COLOR_INFO "  cd <dir>   " COLOR_RESET ": Change directory\n");
    printf(COLOR_INFO "  kill <pid> " COLOR_RESET ": Send a signal to a process (supports -9)\n");
    printf(COLOR_INFO "  type <cmd> " COLOR_RESET ": Tell if command is built-in or external\n");
    printf(COLOR_INFO "  help       " COLOR_RESET ": Show this message\n");
    printf(COLOR_INFO "  exit       " COLOR_RESET ": Close the shell\n\n");
    printf("External commands supported natively: cp, mv, rm, cat, which, ls, ps, etc.\n");
    printf("Features: Piping (|), Redirection (>, >>, <), Background (&), Auto-Complete (Tab)\n");
    return 1;
}

int builtin_exit(char **args) {
    return 0; 
}

int builtin_type(char **args) {
    if (args[1] == NULL) {
        printf(COLOR_ERROR "type: missing argument\n" COLOR_RESET);
        return 1;
    }
    
    char *builtins[] = {"cd", "help", "exit", "type", "kill"};
    for (int i = 0; i < 5; i++) {
        if (strcmp(args[1], builtins[i]) == 0) {
            printf(COLOR_INFO "%s is a shell builtin\n" COLOR_RESET, args[1]);
            return 1;
        }
    }

    pid_t pid = fork();
    if (pid == 0) {
        signal(SIGINT, SIG_DFL);
        execlp("which", "which", args[1], NULL);
        exit(1);
    }
    wait(NULL);
    return 1;
}

/* =========================================
   EXECUTION & REDIRECTION LOGIC
   ========================================= */

void execute_single_command(char **args) {
    int i = 0;
    int fd;

    while (args[i] != NULL) {
        if (strcmp(args[i], ">") == 0) {
            if (args[i+1] == NULL) {
                fprintf(stderr, COLOR_ERROR "Chill-Shell: syntax error near unexpected token `newline'\n" COLOR_RESET);
                exit(1);
            }
            fd = open(args[i+1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            dup2(fd, STDOUT_FILENO);
            close(fd);
            args[i] = NULL;
            break;
        } 
        else if (strcmp(args[i], ">>") == 0) {
            if (args[i+1] == NULL) {
                fprintf(stderr, COLOR_ERROR "Chill-Shell: syntax error near unexpected token `newline'\n" COLOR_RESET);
                exit(1);
            }
            fd = open(args[i+1], O_WRONLY | O_CREAT | O_APPEND, 0644);
            dup2(fd, STDOUT_FILENO);
            close(fd);
            args[i] = NULL;
            break;
        } 
        else if (strcmp(args[i], "<") == 0) {
            if (args[i+1] == NULL) {
                fprintf(stderr, COLOR_ERROR "Chill-Shell: syntax error near unexpected token `newline'\n" COLOR_RESET);
                exit(1);
            }
            fd = open(args[i+1], O_RDONLY);
            if (fd < 0) {
                perror(COLOR_ERROR "Chill-Shell: input file not found" COLOR_RESET);
                exit(1);
            }
            dup2(fd, STDIN_FILENO);
            close(fd);
            args[i] = NULL;
            break;
        }
        i++;
    }

    if (execvp(args[0], args) == -1) {
        perror(COLOR_ERROR "Chill-Shell" COLOR_RESET);
    }
    exit(EXIT_FAILURE);
}

/* =========================================
   MAIN SHELL LOOP
   ========================================= */

int main() {
    char input[MAX_INPUT];
    char *args[MAX_ARGS];
    char *args_pipe[MAX_ARGS]; 
    
    // Ignore Ctrl+C in the parent shell
    signal(SIGINT, SIG_IGN);

    printf(COLOR_HELP "Starting Chill-Shell ... Type 'help' for info.\n" COLOR_RESET);

    while(1) {
        // --- 0. ZOMBIE REAPER ---
        while (waitpid(-1, NULL, WNOHANG) > 0);

        // --- 1. PROMPT & INPUT (WITH READLINE) ---
        char cwd[1024];
        char prompt_str[2048];
        
        if (getcwd(cwd, sizeof(cwd)) != NULL) {
            sprintf(prompt_str, RL_COLOR_PROMPT "Chill-Shell" RL_COLOR_RESET ":" RL_COLOR_DIR "%s" RL_COLOR_RESET "$ ", cwd);
        } else {
            sprintf(prompt_str, RL_COLOR_PROMPT "Chill-Shell" RL_COLOR_RESET "$ ");
        }

        
        char *raw_input = readline(prompt_str);

        if (raw_input == NULL) {
            printf("\n");
            break; 
        }

        if (strlen(raw_input) == 0) {
            free(raw_input); 
            continue;
        }
      
        add_history(raw_input);

        strncpy(input, raw_input, MAX_INPUT - 1);
        input[MAX_INPUT - 1] = '\0';
        free(raw_input); 

        // --- 2. PARSE ARGUMENTS ---
        int i = 0;
        int is_background = 0;
        int pipe_index = -1;

        args[i] = strtok(input, " ");
        while (args[i] != NULL) {
            if (strcmp(args[i], "&") == 0) {
                is_background = 1;
                args[i] = NULL; 
                break;
            }
            if (strcmp(args[i], "|") == 0) {
                pipe_index = i;
                args[i] = NULL; 
            }
            i++;
            args[i] = strtok(NULL, " ");
        }

        // --- 3. HANDLE PIPES (|) ---
        if (pipe_index != -1) {
            int j = 0;
            int k = pipe_index + 1;
            while (args[k] != NULL) {
                args_pipe[j++] = args[k++];
            }
            args_pipe[j] = NULL;

            int pipefd[2];
            pipe(pipefd); 

            if (fork() == 0) {
                signal(SIGINT, SIG_DFL); 
                dup2(pipefd[1], STDOUT_FILENO); 
                close(pipefd[0]);
                close(pipefd[1]);
                execute_single_command(args);
            }
            if (fork() == 0) {
                signal(SIGINT, SIG_DFL); 
                dup2(pipefd[0], STDIN_FILENO); 
                close(pipefd[0]);
                close(pipefd[1]);
                execute_single_command(args_pipe);
            }
            close(pipefd[0]);
            close(pipefd[1]);
            wait(NULL);
            wait(NULL);
            continue;
        }

        // --- 4. HANDLE BUILT-INS ---
        if (args[0] == NULL) continue;
        
        if (strcmp(args[0], "cd") == 0) { builtin_cd(args); continue; }
        if (strcmp(args[0], "help") == 0) { builtin_help(args); continue; }
        if (strcmp(args[0], "type") == 0) { builtin_type(args); continue; }
        if (strcmp(args[0], "kill") == 0) { builtin_kill(args); continue; }
        if (strcmp(args[0], "exit") == 0) { break; }

        // --- 5. EXECUTE EXTERNAL COMMANDS ---
        pid_t pid = fork();

        if (pid == 0) {
            signal(SIGINT, SIG_DFL);
            execute_single_command(args);
        } 
        else if (pid > 0) {
            if (!is_background) {
                waitpid(pid, NULL, 0); 
                
                if (strcmp(args[0], "cat") == 0) {
                    printf("\n");
                }
            } else {
                printf(COLOR_INFO "[Started Background Process PID: %d]\n" COLOR_RESET, pid);
            }
        } else {
            perror(COLOR_ERROR "Fork failed" COLOR_RESET);
        }
    }

    printf(COLOR_HELP "Exiting Chill-Shell... Goodbye!\n" COLOR_RESET);
    return 0;
}