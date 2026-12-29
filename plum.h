/*
 * plum.h
 * A header only library for some ppl i guess.
 *
 * Use cases:
 * - a no build style build system
 * - working with pipes / forks
 *
 * Example:
 * ```c
 * #define PLUM_IMPLEMENTATION
 * #include "plum.h"
 *
 * int main(int argc, char **argv) {
 *      PLUM_REBUILD(argc, argv);
 *
 *      plum_cmd_t *cmd = plum_new_cmd();
 *      arg_add(cmd, "cc");
 *      arg_add(cmd, "-o");
 *      arg_add(cmd, "bah");
 *      arg_add(cmd, "main.c");
 *      if(!cmd_run(cmd)) return 1;
 *      return 0;
 * }
 * ```
*/

#ifndef PLUM_H
#define PLUM_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

typedef struct plum_cmd {
    char **argv;
    size_t argc, cap;
} plum_cmd_t;

typedef struct plum_pipe plum_pipe_t;

typedef enum {
    PLUM_INFO,
    PLUM_WARN,
    PLUM_ERROR,
    PLUM_FATAL,
    PLUM_ARG,
} plum_loglvl_t;

// creates a new pipe and setting the default values
plum_pipe_t* plum_new_pipe(void);
int plum_cmd_add(plum_pipe_t *p, plum_cmd_t *cmd); //TODO: implemenation
void plum_capture(plum_pipe_t *p);
int plum_run_pipe(plum_pipe_t *p); //TODO: implementation
const char *plum_output(const plum_pipe_t *p); //TODO: implementation
void plum_free_pipe(plum_pipe_t *p);

plum_cmd_t* plum_new_cmd(void);
int plum_arg_add(plum_cmd_t *cmd, const char *arg);
int plum_cmd_run(plum_cmd_t *cmd);
int plum_cmd_reset(plum_cmd_t *cmd);
int plum_cmd_run_and_reset(plum_cmd_t *cmd);
void plum_cmd_free(plum_cmd_t *cmd);

// misc
void plum_log(plum_loglvl_t lvl, const char *fmt, ...);

// PLUM_REBUILD
void plum_rebuild(int argc, char **argv, char *src);
#define PLUM_REBUILD(argc, argv) plum_rebuild(argc, argv, __FILE__);

#endif // PLUM_H

#ifdef PLUM_IMPLEMENTATION

#if defined(_WIN32)
#   error "plum: window support is still todo!"
#elif defined(__unix__) || defined(__APPLE__)
#   include <errno.h>
#   include <sys/types.h>
#   include <sys/wait.h>
#   include <sys/stat.h>
#   include <unistd.h>
#else
#   error "plum: unsupported target, open an issue on gh and i might implement it"
#endif 

struct plum_pipe {
    plum_cmd_t *cmds; // cmds
    size_t cmdc;  // cmds count
    int capture_f; // capture flag 0 is the default value -> 0(off) 1(on)
    char *output; // output from stdout & stder - only captured if p->capture_f == 1
    size_t output_len; // size of output
    int exit_code; // hopefully 0
    int error; // set to 1 if the process ran out of memory
};

// misc
void plum_log(plum_loglvl_t lvl, const char *fmt, ...) {
    const char *lvls[] = {"INFO", "WARN", "ERROR", "FATAL","CMD"};
    fprintf(stderr, "[%s] ", lvls[lvl]);
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fputc('\n', stderr);
}

//cmd sect
// allocating a new cmd
plum_cmd_t* plum_new_cmd(void) {
    return calloc(1, sizeof(plum_cmd_t));
}

int plum_arg_add(plum_cmd_t *cmd, const char *arg) {
    //TODO:support multiple arguments at once.
    if (cmd->argc + 2 > cmd->cap) {
        size_t cap = cmd->cap ? cmd->cap * 2 : 8;
        char **argv = realloc(cmd->argv, cap * sizeof *argv);
        if (!argv) return 1;
        cmd->argv = argv;
        cmd->cap = cap;
    }
    char *copy = strdup(arg);
    if (!copy) return 1;
    cmd->argv[cmd->argc++] = copy;
    cmd->argv[cmd->argc] = NULL;
    return 0;
}

int plum_cmd_run(plum_cmd_t *cmd) {
    if(!cmd || cmd->argc == 0) {
#ifndef PLUM_NO_VERBOSE
        plum_log(PLUM_ERROR, "empty or non initialized command passed to cmd_run");
#endif // PLUM_NO_VERBOSE
        return 1;
    }
#ifndef PLUM_NO_VERBOSE
    fprintf(stderr, "[CMD]");
    for (size_t i = 0; i < cmd->argc; ++i) fprintf(stderr, " %s", cmd->argv[i]);
    fputc('\n', stderr);
#endif // PLUM_NO_VERBOSE

    pid_t pid = fork();
    if(pid<0) return -1;
    if(pid == 0) {
        execvp(cmd->argv[0], cmd->argv);
        _exit(127);
    }
    int s;
    while(waitpid(pid, &s, 0) < 0) {
        if(errno != EINTR) return -1;
    }
    if(WIFEXITED(s)) return WEXITSTATUS(s);
    if(WIFSIGNALED(s)) return 128 + WTERMSIG(s);
#ifndef PLUM_NO_VERBOSE
    plum_log(PLUM_FATAL, "even god doesn't understand what went wrong.");
#endif
    return -1;
}

int plum_cmd_reset(plum_cmd_t *cmd) {
    cmd->argc = 0;
    if (cmd->argv) cmd->argv[0] = NULL;
    return 0;
}

int plum_cmd_run_and_reset(plum_cmd_t *cmd) {
    if (plum_cmd_run(cmd) != 0) return 1;
    plum_cmd_reset(cmd);
    return 0;
}

// freeing the cmd
void plum_cmd_free(plum_cmd_t *cmd) {
    if (!cmd) return;
    plum_cmd_reset(cmd);
    free(cmd->argv);
    free(cmd);
} 

//pipe sect
// allocating a new pipe
plum_pipe_t* plum_new_pipe(void) {
    return calloc(1, sizeof(plum_pipe_t));
}

// freeing up the pipe
void plum_free_pipe(plum_pipe_t *p) {
    if (!p) return;
    free(p->cmds);
    free(p->output);
    free(p);
}

// capture flag toggle
void plum_capture(plum_pipe_t *p) {
    if (p->capture_f == 0) {
        p->capture_f = 1;
    } else if (p->capture_f == 1) {
        p->capture_f = 0;
    } else {
#ifndef PLUM_NO_VERBOSE
        plum_log(PLUM_ERROR, "%d is not a valid value for capture_f", p->capture_f);
#endif // PLUM_NO_VERBOSE
    }
}

#ifndef PLUM_NO_REBUILD

void plum_rebuild(int argc, char **argv, char *src) {
    struct stat s, b;
    if (stat(src, &s) != 0 || stat(argv[0], &b) != 0) return;
    if (s.st_mtime <= b.st_mtime) return;
    char old[4096];
    snprintf(old, sizeof old, "%s.old", argv[0]);
    if(rename(argv[0], old) != 0) exit(1);
    
    plum_cmd_t *cmd = plum_new_cmd();
    if(!cmd || plum_arg_add(cmd, "cc") || plum_arg_add(cmd, "-o") || plum_arg_add(cmd, argv[0]) || plum_arg_add(cmd, src) || plum_cmd_run(cmd) != 0) {
        rename(old, argv[0]); // restore if oopsie
#ifndef PLUM_NO_VERBOSE
        plum_log(PLUM_FATAL, "recompilation failed!");
#endif // PLUM_NO_VERBOSE
        exit(1);
    }
    plum_cmd_reset(cmd);
    for(int i = 0; i < argc; ++i) {
        if(plum_arg_add(cmd, argv[i])) exit(1);
    }
    //finally running this cheese
    int code = plum_cmd_run(cmd);
    plum_cmd_free(cmd);
    exit(code < 0 ? 1 : code);
}

#endif // PLUM_NO_REBUILD


#endif // PLUM_IMPLEMENTATION

#ifdef PLUM_STRIP_PREFIX
#   define pipe_t plum_pipe_t
#   define cmd_t plum_cmd_t
#   define loglvl_t plum_loglvl_t

#   define new_pipe plum_new_pipe
#   define cmd_add plum_cmd_add
#   define arg_add plum_arg_add
#   define capture plum_capture
#   define run_pipe plum_run_pipe
#   define output plum_output
#   define free_pipe plum_free_pipe
#   define new_cmd plum_new_cmd
#   define cmd_run plum_cmd_run
#   define cmd_reset plum_cmd_reset
#   define cmd_run_and_reset plum_cmd_run_and_reset
#   define cmd_free plum_cmd_free
#   define log plum_log

#   define REBUILD PLUM_REBUILD
#   define rebuild plum_rebuild
#endif // PLUM_STRIP_PREFIX

/*
 * LICENSE - MIT License
 *
 * Copyright © 2026 <weanty0>
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the “Software”), 
 * to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, 
 * and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:
 * 
 * The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.
 * 
 * THE SOFTWARE IS PROVIDED “AS IS”, WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, 
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, 
 * WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
*/
