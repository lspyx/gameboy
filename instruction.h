#pragma once
#include <stdint.h>

/**
 * A few keynotes:
 *  1) handlers update the PC within cpu_t
 *  2) handlers update the cycles within cpu_t
 */

#define PREFIX_INST 0xCB

struct cpu_t;
struct instruction_t;

typedef int (*instruction_handler_t)(struct cpu_t*, struct instruction_t *);

typedef struct instruction_info_t {
    const char *mnemonic;
} instruction_info_t;

typedef struct instruction_t {
    instruction_handler_t handler;
    uint8_t bytes;
    uint8_t cycles;
    uint8_t conditional_cycles;
    uint8_t opcode;
} instruction_t;

extern instruction_t instructions[256];
extern instruction_info_t instructions_info[256];

extern instruction_t prefix_instructions[256];
extern instruction_info_t prefix_instructions_info[256];

// 0x1
int nop_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int ld_handler(struct cpu_t *cpu, struct instruction_t *instruction);


int adc_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int add_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int and_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int bit_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int call_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int ccf_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int cp_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int cpl_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int daa_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int dec_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int di_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int ei_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int halt_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int illegal_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int inc_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int jp_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int jr_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int ldh_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int or_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int pop_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int prefix_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int push_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int res_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int ret_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int reti_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int rla_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int rlca_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int rlc_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int rl_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int rra_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int rrca_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int rrc_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int rr_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int rst_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int sbc_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int scf_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int set_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int sla_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int sra_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int srl_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int stop_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int sub_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int swap_handler(struct cpu_t *cpu, struct instruction_t *instruction);
int xor_handler(struct cpu_t *cpu, struct instruction_t *instruction);
