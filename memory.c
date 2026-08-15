#include "memory.h"
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

typedef struct memory_t {
    uint8_t mem[65536];
} memory_t;

uint8_t memory_get(memory_t *mem, uint16_t addr) {
    return mem->mem[addr];
}

void memory_put(memory_t *mem, uint16_t addr, uint8_t value) {
    mem->mem[addr] = value;
}

memory_t *memory_new(void) {
    memory_t *mem = malloc(sizeof(memory_t));
    memset(mem, 0, sizeof(memory_t));
    return mem;
}

void memory_free(memory_t **mem) {
    free(*mem);
    *mem = NULL;
}
