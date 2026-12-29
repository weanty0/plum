#define PLUM_IMPLEMENTATION
#define PLUM_STRIP_PREFIX
#include "plum.h"

int main(int argc, char **argv) {
    REBUILD(argc, argv);
    plum_cmd_t *cmd = new_cmd();

    arg_add(cmd, "echo");
    arg_add(cmd, "\"Hello, World!\"");
    cmd_run_and_reset(cmd);
    log(PLUM_INFO, "cmd reset");
    arg_add(cmd, "ip");
    arg_add(cmd, "a");
    cmd_run_and_reset(cmd);
    cmd_free(cmd);
    return 0;
}
