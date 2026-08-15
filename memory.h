#pragma once
#include <stdint.h>

typedef struct memory_t memory_t;

memory_t *memory_new(void);
void memory_free(memory_t **mem);

uint8_t memory_get(memory_t *mem, uint16_t addr);
void memory_put(memory_t *mem, uint16_t addr, uint8_t value);
