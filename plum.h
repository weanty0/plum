#ifndef PLUM_H
#define PLUM_H

#include <stdio.h>
#include <stdlib.h>

typedef struct plum_cmd {
    char **argv;
    size_t argc;
} plum_cmd_t;

typedef struct plum_pipe plum_pipe_t;

// creates a new job and setting the default values
plum_pipe_t* plum_new_pipe(void);
int plum_cmd_add(plum_pipe_t *p, plum_cmd_t *cmd); 
void plum_capture(plum_pipe_t *p);
int plum_run_pipe(plum_pipe_t *p);
const char *plum_output(const plum_pipe_t *p);
void plum_free_pipe(plum_pipe_t *p);

plum_cmd_t* plum_new_cmd(void);
int plum_arg_add(plum_cmd_t *cmd, const char *arg);
int plum_cmd_run(plum_cmd_t *cmd);
int plum_cmd_reset(plum_cmd_t *cmd);
int plum_cmd_run_and_reset(plum_cmd_t *cmd);
void plum_cmd_free(plum_cmd_t *cmd);

#endif // PLUM_H

#ifdef PLUM_IMPLEMENTATION

struct plum_pipe {
    plum_cmd_t *cmds; // cmds
    size_t cmdc;  // cmds count
    int capture_f; // capture flag 0 is the default value -> 0(off) 1(on)
    char *output; // output from stdout & stder - only captured if p->capture_f == 1
    size_t output_len; // size of output
    int exit_code; // hopefully 0
    int error; // set to 1 if the process ran out of memory
};

//cmd sect
// allocating a new cmd
plum_cmd_t* plum_new_cmd(void) {
    return calloc(1, sizeof(plum_cmd_t));
}

int plum_cmd_reset(plum_cmd_t *cmd) {
    cmd->argc = 0;
    if (cmd->argv) cmd->argv[0] = NULL;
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
    return calloc(1, sizeof(plum_job_t));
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
            printf("[E] %d is not a valid value for p->capture_f!\n", p->capture_f);
        #endif // PLUM_NO_VERBOSE
    }
}

#endif // PLUM_IMPLEMENTATION

#ifdef PLUM_STRIP_PREFIX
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
#endif // PLUM_STRIP_PREFIX
