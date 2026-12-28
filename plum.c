#define PLUM_IMPLEMENTATION
#include "plum.h"

int main() {
    plum_job_t *p = plum_new_job();
    if (!p) return 1;

    p->capture_f = 2;
    plum_capture(p);
    return 0;
}
