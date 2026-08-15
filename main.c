#include <stdio.h>
#include <stdlib.h>
#include "cpu.h"

int main(int argc, char **argv) {
    cpu_t *cpu = cpu_new();
    // load some program into memory
    // execute the program
    cpu_execute_loop(cpu, 0x1000);
    cpu_free(&cpu);
    return EXIT_SUCCESS;
}
