#include "cpu.h"
#include "instruction.h"
#include "memory.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static void cpu_handle_instruction_error(cpu_t *cpu, uint8_t is_prefix, uint8_t opcode, int res) {
    const char *mnemonic = is_prefix == 0
        ? instructions_info[opcode].mnemonic
        : prefix_instructions_info[opcode].mnemonic;
    fprintf(stderr, "ABORT: Execute loop received an error code (%d) "
            "at PC: %04hx `%s`", res, cpu->pc, mnemonic);
}

static void cpu_read_interreupts(cpu_t *cpu) {
    // TODO
}

cpu_t *cpu_new(void) {
    cpu_t *cpu = (cpu_t *)malloc(sizeof(cpu_t));
    memset(cpu, 0, sizeof(*cpu));
    cpu->memory = memory_new();
    return cpu;
}

void cpu_execute_loop(cpu_t *cpu, uint16_t start_addr) {
    memory_t * m = cpu->memory;
    memset(cpu, 0, sizeof(*cpu));
    cpu->memory = m;
    cpu->pc = start_addr;
    cpu->play_flag = 1;
    while (cpu->play_flag) {
        cpu_read_interreupts(cpu);
        // fetch
        uint8_t is_prefix = 0;
        uint8_t opcode = memory_get(cpu->memory, cpu->pc);
        // decode
        instruction_t *instruction = NULL;
        if (opcode == PREFIX_INST) {
            is_prefix = 1;
            instruction = &prefix_instructions[opcode];
            instruction->handler(cpu, instruction);
            opcode = memory_get(cpu->memory, cpu->pc);
            instruction = &prefix_instructions[opcode];
        } else {
            instruction = &instructions[opcode];
        }
        // execute
        printf("opcode: 0x%02x\n", opcode);
        int res = instruction->handler(cpu, instruction);
        if (res != 0) {
            cpu_handle_instruction_error(cpu, is_prefix, opcode, res);
            break;
        }
    }
}

void cpu_free(cpu_t **cpu) {
    memory_free(&(*cpu)->memory);
    free(*cpu);
    *cpu = NULL;
}

void cpu_set_af(cpu_t *cpu, uint16_t value) {
    cpu->a = (uint8_t)(value >> 8);
    cpu->f = (uint8_t)(value & 0xF0);
}

void cpu_set_bc(cpu_t *cpu, uint16_t value) {
    cpu->b = (uint8_t)(value >> 8);
    cpu->c = (uint8_t)(value);
}

void cpu_set_de(cpu_t *cpu, uint16_t value) {
    cpu->d = (uint8_t)(value >> 8);
    cpu->e = (uint8_t)(value);
}

void cpu_set_hl(cpu_t *cpu, uint16_t value) {
    cpu->h = (uint8_t)(value >> 8);
    cpu->l = (uint8_t)(value);
}

uint16_t cpu_get_af(cpu_t *cpu) {
    return (uint16_t)(cpu->a) << 8 | cpu->f;
}

uint16_t cpu_get_bc(cpu_t *cpu) {
    return (uint16_t)(cpu->b) << 8 | cpu->c;
}

uint16_t cpu_get_de(cpu_t *cpu) {
    return (uint16_t)(cpu->d) << 8 | cpu->e;
}

uint16_t cpu_get_hl(cpu_t *cpu) {
    return (uint16_t)(cpu->h) << 8 | cpu->l;
}

void cpu_set_flag(cpu_t *cpu, cpu_flag_mask_e mask, bool value) {
    if (value) {
        cpu->f |= mask;
    } else {
        cpu->f &= ~mask;
    }
}

bool cpu_get_flag(cpu_t *cpu, cpu_flag_mask_e mask) {
    return cpu->f & mask;
}
