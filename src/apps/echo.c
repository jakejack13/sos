#include "apps/apps.h"

#include "stdlib/stdio.h"

int echo_main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (i > 1) prints(" ");
        prints(argv[i]);
    }
    prints("\n");
    return EXIT_SUCCESS;
}
