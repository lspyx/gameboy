#pragma once
#include <stdint.h>
#include "memory.h"
#include <stdbool.h>

typedef struct cpu_t {
    struct memory_t *memory;
    uint64_t cycles;
    uint16_t pc, sp;
    uint8_t a, b, c, d, e, f, h, l;
    uint8_t ir, ie;
    uint8_t play_flag;
} cpu_t;

cpu_t *cpu_new(void);
void cpu_execute_loop(cpu_t *cpu, uint16_t start_addr);
void cpu_free(cpu_t **cpu);

typedef enum cpu_r8_e {
    R8_B = 1,
    R8_C = 1 << 1,
    R8_D = 1 << 2,
    R8_E = 1 << 3,
    R8_H = 1 << 4,
    R8_L = 1 << 5,
    R8_MEM_HL = 1 << 6,
    R8_A = 1 << 7
} cpu_r8_e;

void cpu_set_af(cpu_t *cpu, uint16_t value);
void cpu_set_bc(cpu_t *cpu, uint16_t value);
void cpu_set_de(cpu_t *cpu, uint16_t value);
void cpu_set_hl(cpu_t *cpu, uint16_t value);
uint16_t cpu_get_af(cpu_t *cpu);
uint16_t cpu_get_bc(cpu_t *cpu);
uint16_t cpu_get_de(cpu_t *cpu);
uint16_t cpu_get_hl(cpu_t *cpu);

typedef enum cpu_flag_mask_e : uint8_t {
    FM_Z = 1 << 4,
    FM_N = 1 << 5,
    FM_H = 1 << 6 ,
    FM_C = 1 << 7
} cpu_flag_mask_e;

void cpu_set_flag(cpu_t *cpu, cpu_flag_mask_e mask, bool value);
bool cpu_get_flag(cpu_t *cpu, cpu_flag_mask_e mask);
