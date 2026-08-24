#include "instruction.h"
#include "cpu.h"

/**
	     0	1	2	3	4	5	6	 7
r8	     b	c	d	e	h	l	[hl] a
r16	    bc	de	hl	sp
r16stk	bc	de	hl	af
r16mem	bc	de	hl+	hl-
cond	nz	z	nc	c
b3	    A 3-bit bit index
tgt3	rst's target address, divided by 8
imm8	The following byte
imm16	The following two bytes, in little-endian order
*/

typedef enum eInstructionMask {
    IM_LD_R16_IMM16 = 0b0000'0001,
    IM_LD_MEMR16_A = 0b0000'0010,
    IM_LD_A_MEMR16 = 0b0000'1010,
    IM_LD_MEMIMM16_SP = 0b0000'1000,
    IM_LD_R8_IMM8 = 0b0000'0110,
} eInstructionMask;

int nop_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    cpu->cycles += instruction->cycles;
    cpu->pc += instruction->bytes;
    return 0;
}

inline
void core_ld8(uint8_t *dest, uint8_t const *src) {
    *dest = *src;
}

int ld_0x01(struct cpu_t *cpu, struct instruction_t *instruction) {
    // ld bc, imm16
    uint8_t low_byte = memory_get(cpu->memory, cpu->pc + 1);
    uint8_t high_byte = memory_get(cpu->memory, cpu->pc + 2);
    cpu->b = high_byte;
    cpu->c = low_byte;
    cpu->cycles += instruction->cycles;
    cpu->pc += instruction->bytes;
    return 0;
}

int ld_0x02(struct cpu_t *cpu, struct instruction_t *instruction) {
    // ld [bc], a
    uint16_t addr = cpu_get_bc(cpu);
    memory_put(cpu->memory, addr, cpu->a);
    cpu->cycles += instruction->cycles;
    cpu->pc += instruction->bytes;
    return 0;
}

    /* [0x03] = { .handler = inc_0x03, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x03 }, */
    /* [0x04] = { .handler = inc_0x04, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x04 }, */

int inc_0x03(struct cpu_t *cpu, struct instruction_t *instruction) {
    // inc bc
    uint16_t value = ((uint16_t)cpu->b << 8) | cpu->c;
    cpu_set_bc(cpu, value + 1);
    cpu->cycles += instruction->cycles;
    cpu->pc += instruction->bytes;
    return 0;
}

int inc_0x04(struct cpu_t *cpu, struct instruction_t *instruction) {
    // inc b
    uint8_t value = cpu->b + 1;
    cpu->b = value;
    cpu_set_flag(cpu, FM_Z, value == 0 ? true : false);
    cpu_set_flag(cpu, FM_N, false);
    cpu_set_flag(cpu, FM_H, (value & 0x0F) == 0x0F ? true : false);
    cpu->cycles += instruction->cycles;
    cpu->pc += instruction->bytes;
    return 0;
}

int dec_0x05(struct cpu_t *cpu, struct instruction_t *instruction) {
    // dec b
    uint8_t value = cpu->b - 1;
    cpu->b = value;
    cpu_set_flag(cpu, FM_Z, value == 0);
    cpu_set_flag(cpu, FM_N, true);
    cpu_set_flag(cpu, FM_H, (value & 0x0F) == 0x00);
    cpu->cycles += instruction->cycles;
    cpu->pc += instruction->bytes;
    return 0;
}

int ld_0x06(struct cpu_t *cpu, struct instruction_t *instruction) {
    // ld b, imm8
    uint8_t imm = memory_get(cpu->memory, cpu->pc + 1);
    cpu->b = imm;
    cpu->cycles += instruction->cycles;
    cpu->pc += instruction->bytes;
    return 0;
}

int rlca_0x07(struct cpu_t *cpu, struct instruction_t *instruction) {
    // rotate register a left
    uint8_t a = cpu->a;
    int bit_7 = (a >> 7) & 0x01;
    cpu_set_flag(cpu, FM_C, new_c);
    cpu_set_flag(cpu, FM_Z, false);
    cpu_set_flag(cpu, FM_N, false);
    cpu_set_flag(cpu, FM_H, false);
    cpu->a = (old_a << 1) | bit_7;
    cpu->cycles += instruction->cycles;
    cpu->pc += instruction->bytes;
    return 0;
}

int ld_0x08(struct cpu_t *cpu, struct instruction_t *instruction) {
    // ld [a16], sp
    uint16_t low_byte = memory_get(cpu->memory, cpu->pc + 1);
    uint16_t high_byte = memory_get(cpu->memory, cpu->pc + 2);
    uint16_t addr = (high_byte << 8) | low_byte;
    memory_put(cpu->memory, addr, cpu->p);
    memory_put(cpu->memory, addr + 1, cpu->s);
    cpu->cycles += instruction->cycles;
    cpu->pc += instruction->bytes;
    return 0;
}

int add_0x09(struct cpu_t *cpu, struct instruction_t *instruction) {
    // add hl, bc
    uint16_t hl = cpu_get_hl(cpu);
    uint16_t bc = cpu_get_bc(cpu);
    uint32_t result = bc + hl;
    cpu_set_flag(cpu, FM_N, false);
    cpu_set_flag(cpu, FM_H, ((hl & 0x0fff) + (bc & 0x0fff)) > 0x0fff);
    cpu_set_flag(cpu, FM_C, result > 0xffff);
    cpu_set_hl(cpu, (uint16_t)result);
    cpu->cycles += instruction->cycles;
    cpu->pc += instruction->bytes;
    return 0;
}

int ld_0x0a(struct cpu_t *cpu, struct instruction_t *instruction) {
    // ld a, [bc]
    uint16_t addr = cpu_get_bc(cpu);
    cpu->a = memory_get(cpu->memory, addr);
    cpu->cycles += instruction->cycles;
    cpu->pc += instruction->bytes;
}

int dec_0x0b(struct cpu_t *cpu, struct instruction_t *instruction) {
    // dec bc
    uint16_t bc = cpu_get_bc(cpu);
    cpu_set_bc(cpu, bc - 1);
    cpu->cycles += instruction->cycles;
    cpu->pc += instruction->bytes;
    return 0;
}

int inc_0x0c(struct cpu_t *cpu, struct instruction_t *instruction) {
    // inc c
    uint8_t value = cpu->c + 1;
    cpu->c = value;
    cpu_set_flag(cpu, FM_Z, value == 0 ? true : false);
    cpu_set_flag(cpu, FM_N, false);
    cpu_set_flag(cpu, FM_H, (value & 0x0F) == 0x0F ? true : false);
    cpu->cycles += instruction->cycles;
    cpu->pc += instruction->bytes;
    return 0;
}

int dec_0x0d(struct cpu_t *cpu, struct instruction_t *instruction) {
    // dec c
    uint8_t value = cpu->c - 1;
    cpu->c = value;
    cpu_set_flag(cpu, FM_Z, value == 0 ? true : false);
    cpu_set_flag(cpu, FM_N, true);
    cpu_set_flag(cpu, FM_H, (value & 0x0F) == 0x00 ? true : false);
    cpu->cycles += instruction->cycles;
    cpu->pc += instruction->bytes;
    return 0;
}

int ld_0x0e(struct cpu_t *cpu, struct instruction_t *instruction) {
    // ld c, imm8
    uint8_t imm = memory_get(cpu->memory, cpu->pc + 1);
    cpu->c = imm;
    cpu->cycles += instruction->cycles;
    cpu->pc += instruction->bytes;
    return 0;
}

int rrca_0x0f(struct cpu_t *cpu, struct instruction_t *instruction) {
    // rotate register a left
    uint8_t a = cpu->a;
    int bit_0 = a & 0x01;
    cpu_set_flag(cpu, FM_C, new_c);
    cpu_set_flag(cpu, FM_Z, false);
    cpu_set_flag(cpu, FM_N, false);
    cpu_set_flag(cpu, FM_H, false);
    cpu->a = (a >> 1) | (bit_0 << 7);
    cpu->cycles += instruction->cycles;
    cpu->pc += instruction->bytes;
    return 0;
}

int ld_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    const uint8_t opc = instruction->opcode;
    if (0 == (opc >> 6)) { // block 0 loads
        uint8_t ld16_op = opc & 0x0F;
        switch (ld16_op) {
        case IM_LD_R16_IMM16: {
            uint8_t low_byte = memory_get(cpu->memory, cpu->pc + 1);
            uint8_t high_byte = memory_get(cpu->memory, cpu->pc + 2);
            uint8_t destination = (opc >> 4) & 0b0000'0011;
            switch (destination) {
            case 0b00: {
                cpu->b = high_byte;
                cpu->c = low_byte;
            } break;
            case 0b01: {
                cpu->d = high_byte;
                cpu->e = low_byte;
            } break;
            case 0b10: {
                cpu->h = high_byte;
                cpu->l = low_byte;
            } break;
            case 0b11: {
                cpu->s = high_byte;
                cpu->p = low_byte;
            } break;
            }
            cpu->cycles += instruction->cycles;
            cpu->pc += instruction->bytes;
        } break;
        case IM_LD_MEMR16_A: {
            uint8_t destination = (opc >> 4) & 0b0000'0011;
            uint16_t addr = 0;
            switch (destination) {
                case 0b00: {
                    addr = (cpu->b << 8) | cpu->c;
                } break;
                case 0b01: {
                    addr = (cpu->d << 8) | cpu->e;
                } break;
                case 0b10: {
                    addr = (cpu->h << 8) | cpu->l;
                    uint16_t hl_new = addr + 1;
                    cpu->h = (hl_new >> 8) & 0xFF;
                    cpu->l = hl_new & 0xFF;
                } break;
                case 0b11: {
                    addr = (cpu->h << 8) | cpu->l;
                    uint16_t hl_new = addr - 1;
                    cpu->h = (hl_new >> 8) & 0xFF;
                    cpu->l = hl_new & 0xFF;
                } break;
            }
            memory_put(cpu->memory, addr, cpu->a);
            cpu->cycles += instruction->cycles;
            cpu->pc += instruction->bytes;
        } break;
        case IM_LD_A_MEMR16: {
            uint8_t source = (opc >> 4) & 0b0000'0011;
            uint16_t addr = 0;
            switch (source) {
                case 0b00: {
                    addr = (cpu->b << 8) | cpu->c;
                } break;
                case 0b01: {
                    addr = (cpu->d << 8) | cpu->e;
                } break;
                case 0b10: {
                    addr = (cpu->h << 8) | cpu->l;
                    uint16_t hl_new = addr + 1;
                    cpu->h = (hl_new >> 8) & 0xFF;
                    cpu->l = hl_new & 0xFF;
                } break;
                case 0b11: {
                    addr = (cpu->h << 8) | cpu->l;
                    uint16_t hl_new = addr - 1;
                    cpu->h = (hl_new >> 8) & 0xFF;
                    cpu->l = hl_new & 0xFF;
                } break;
            }
            cpu->a = memory_get(cpu->memory, addr);
            cpu->cycles += instruction->cycles;
            cpu->pc += instruction->bytes;
        } break;
        case IM_LD_MEMIMM16_SP: {
            uint16_t low_byte = memory_get(cpu->memory, cpu->pc + 1);
            uint16_t high_byte = memory_get(cpu->memory, cpu->pc + 2);
            uint16_t addr = (high_byte << 8) | low_byte;
            memory_put(cpu->memory, addr, cpu->p);
            memory_put(cpu->memory, addr + 1, cpu->s);
            cpu->cycles += instruction->cycles;
            cpu->pc += instruction->bytes;
        } break;
        case IM_LD_R8_IMM8: {
            uint8_t destination = (opc >> 3) & 0b0000'0111;
            uint8_t imm = memory_get(cpu->memory, cpu->pc + 1);
            switch (destination) {
                case R8_B: cpu->b = imm; break;
                case R8_C: cpu->c = imm; break;
                case R8_D: cpu->d = imm; break;
                case R8_E: cpu->e = imm; break;
                case R8_H: cpu->h = imm; break;
                case R8_L: cpu->l = imm; break;
                case R8_HL: {
                    uint16_t addr = (cpu->h << 8) | cpu->l;
                    memory_put(cpu->memory, addr, imm);
                } break;
                case R8_A: cpu->a = imm; break;
            }
            cpu->cycles += instruction->cycles;
            cpu->pc += instruction->bytes;
        } break;
        default: {
            fprintf(stderr, "Not implemented ld opcode: (0x%x)\n", opc);
        } break;
        }
    }
    return 0;
}

int adc_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int add_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int and_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int bit_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int call_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int ccf_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int cp_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int cpl_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int daa_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int dec_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int di_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int ei_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int halt_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int illegal_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int inc_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    uint8_t opc = instruction->opcode;
    if (0 == (opc >> 6)) { // block 0 incs
        if ((opc >> 2) & 1) { // inc r8
            uint8_t destination = (opc >> 3) & 0b0000'0111;
            switch (destination) {
                case R8_B: cpu->b++; break;
                case R8_C: cpu->c++; break;
                case R8_D: cpu->d++; break;
                case R8_E: cpu->e++; break;
                case R8_H: cpu->h++; break;
                case R8_L: cpu->l++; break;
                case R8_HL: {
                    uint16_t addr = (cpu->h << 8) | cpu->l;
                    uint8_t value = memory_get(cpu->memory, addr);
                    memory_put(cpu->memory, addr, value + 1);
                } break;
                case R8_A: cpu->a++; break;
            }
            cpu->cycles += instruction->cycles;
            cpu->pc += instruction->bytes;
        } else if ((opc & 0b00000011) == 0b00000011) { // inc r16

        }
    }
    return 0;
}

int jp_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int jr_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int ldh_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int or_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int pop_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int prefix_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int push_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int res_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int ret_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int reti_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int rla_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int rlca_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int rlc_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int rl_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int rra_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int rrca_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int rrc_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int rr_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int rst_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int sbc_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int scf_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int set_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int sla_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int sra_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int srl_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int stop_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int sub_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int swap_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

int xor_handler(struct cpu_t *cpu, struct instruction_t *instruction) {
    return 0;
}

instruction_t instructions[256] = {
    [0x00] = { .handler = nop_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x01] = { .handler = ld_0x01, .bytes = 3, .cycles = 12, .conditional_cycles = 12, .opcode = 0x01 },
    [0x02] = { .handler = ld_0x02, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x02 },
    [0x03] = { .handler = inc_0x03, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x03 },
    [0x04] = { .handler = inc_0x04, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x04 },
    [0x05] = { .handler = dec_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x06] = { .handler = ld_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x07] = { .handler = rlca_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x08] = { .handler = ld_handler, .bytes = 3, .cycles = 20, .conditional_cycles = 20, .opcode = 0x00 },
    [0x09] = { .handler = add_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x0A] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x0B] = { .handler = dec_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x0C] = { .handler = inc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x0D] = { .handler = dec_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x0E] = { .handler = ld_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x0F] = { .handler = rrca_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x10] = { .handler = stop_handler, .bytes = 2, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x11] = { .handler = ld_handler, .bytes = 3, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0x12] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x13] = { .handler = inc_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x14] = { .handler = inc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x15] = { .handler = dec_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x16] = { .handler = ld_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x17] = { .handler = rla_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x18] = { .handler = jr_handler, .bytes = 2, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0x19] = { .handler = add_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x1A] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x1B] = { .handler = dec_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x1C] = { .handler = inc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x1D] = { .handler = dec_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x1E] = { .handler = ld_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x1F] = { .handler = rra_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x20] = { .handler = jr_handler, .bytes = 2, .cycles = 12, .conditional_cycles = 8, .opcode = 0x00 },
    [0x21] = { .handler = ld_handler, .bytes = 3, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0x22] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x23] = { .handler = inc_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x24] = { .handler = inc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x25] = { .handler = dec_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x26] = { .handler = ld_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x27] = { .handler = daa_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x28] = { .handler = jr_handler, .bytes = 2, .cycles = 12, .conditional_cycles = 8, .opcode = 0x00 },
    [0x29] = { .handler = add_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x2A] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x2B] = { .handler = dec_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x2C] = { .handler = inc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x2D] = { .handler = dec_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x2E] = { .handler = ld_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x2F] = { .handler = cpl_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x30] = { .handler = jr_handler, .bytes = 2, .cycles = 12, .conditional_cycles = 8, .opcode = 0x00 },
    [0x31] = { .handler = ld_handler, .bytes = 3, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0x32] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x33] = { .handler = inc_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x34] = { .handler = inc_handler, .bytes = 1, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0x35] = { .handler = dec_handler, .bytes = 1, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0x36] = { .handler = ld_handler, .bytes = 2, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0x37] = { .handler = scf_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x38] = { .handler = jr_handler, .bytes = 2, .cycles = 12, .conditional_cycles = 8, .opcode = 0x00 },
    [0x39] = { .handler = add_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x3A] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x3B] = { .handler = dec_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x3C] = { .handler = inc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x3D] = { .handler = dec_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x3E] = { .handler = ld_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x3F] = { .handler = ccf_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x40] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x41] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x42] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x43] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x44] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x45] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x46] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x47] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x48] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x49] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x4A] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x4B] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x4C] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x4D] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x4E] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x4F] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x50] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x51] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x52] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x53] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x54] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x55] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x56] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x57] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x58] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x59] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x5A] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x5B] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x5C] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x5D] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x5E] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x5F] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x60] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x61] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x62] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x63] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x64] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x65] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x66] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x67] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x68] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x69] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x6A] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x6B] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x6C] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x6D] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x6E] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x6F] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x70] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x71] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x72] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x73] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x74] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x75] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x76] = { .handler = halt_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x77] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x78] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x79] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x7A] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x7B] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x7C] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x7D] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x7E] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x7F] = { .handler = ld_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x80] = { .handler = add_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x81] = { .handler = add_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x82] = { .handler = add_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x83] = { .handler = add_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x84] = { .handler = add_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x85] = { .handler = add_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x86] = { .handler = add_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x87] = { .handler = add_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x88] = { .handler = adc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x89] = { .handler = adc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x8A] = { .handler = adc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x8B] = { .handler = adc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x8C] = { .handler = adc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x8D] = { .handler = adc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x8E] = { .handler = adc_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x8F] = { .handler = adc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x90] = { .handler = sub_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x91] = { .handler = sub_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x92] = { .handler = sub_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x93] = { .handler = sub_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x94] = { .handler = sub_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x95] = { .handler = sub_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x96] = { .handler = sub_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x97] = { .handler = sub_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x98] = { .handler = sbc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x99] = { .handler = sbc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x9A] = { .handler = sbc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x9B] = { .handler = sbc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x9C] = { .handler = sbc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x9D] = { .handler = sbc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0x9E] = { .handler = sbc_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x9F] = { .handler = sbc_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xA0] = { .handler = and_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xA1] = { .handler = and_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xA2] = { .handler = and_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xA3] = { .handler = and_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xA4] = { .handler = and_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xA5] = { .handler = and_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xA6] = { .handler = and_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xA7] = { .handler = and_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xA8] = { .handler = xor_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xA9] = { .handler = xor_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xAA] = { .handler = xor_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xAB] = { .handler = xor_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xAC] = { .handler = xor_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xAD] = { .handler = xor_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xAE] = { .handler = xor_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xAF] = { .handler = xor_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xB0] = { .handler = or_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xB1] = { .handler = or_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xB2] = { .handler = or_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xB3] = { .handler = or_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xB4] = { .handler = or_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xB5] = { .handler = or_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xB6] = { .handler = or_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xB7] = { .handler = or_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xB8] = { .handler = cp_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xB9] = { .handler = cp_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xBA] = { .handler = cp_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xBB] = { .handler = cp_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xBC] = { .handler = cp_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xBD] = { .handler = cp_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xBE] = { .handler = cp_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xBF] = { .handler = cp_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xC0] = { .handler = ret_handler, .bytes = 1, .cycles = 20, .conditional_cycles = 8, .opcode = 0x00 },
    [0xC1] = { .handler = pop_handler, .bytes = 1, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0xC2] = { .handler = jp_handler, .bytes = 3, .cycles = 16, .conditional_cycles = 12, .opcode = 0x00 },
    [0xC3] = { .handler = jp_handler, .bytes = 3, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xC4] = { .handler = call_handler, .bytes = 3, .cycles = 24, .conditional_cycles = 12, .opcode = 0x00 },
    [0xC5] = { .handler = push_handler, .bytes = 1, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xC6] = { .handler = add_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xC7] = { .handler = rst_handler, .bytes = 1, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xC8] = { .handler = ret_handler, .bytes = 1, .cycles = 20, .conditional_cycles = 8, .opcode = 0x00 },
    [0xC9] = { .handler = ret_handler, .bytes = 1, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xCA] = { .handler = jp_handler, .bytes = 3, .cycles = 16, .conditional_cycles = 12, .opcode = 0x00 },
    [0xCB] = { .handler = prefix_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xCC] = { .handler = call_handler, .bytes = 3, .cycles = 24, .conditional_cycles = 12, .opcode = 0x00 },
    [0xCD] = { .handler = call_handler, .bytes = 3, .cycles = 24, .conditional_cycles = 24, .opcode = 0x00 },
    [0xCE] = { .handler = adc_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xCF] = { .handler = rst_handler, .bytes = 1, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xD0] = { .handler = ret_handler, .bytes = 1, .cycles = 20, .conditional_cycles = 8, .opcode = 0x00 },
    [0xD1] = { .handler = pop_handler, .bytes = 1, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0xD2] = { .handler = jp_handler, .bytes = 3, .cycles = 16, .conditional_cycles = 12, .opcode = 0x00 },
    [0xD3] = { .handler = illegal_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xD4] = { .handler = call_handler, .bytes = 3, .cycles = 24, .conditional_cycles = 12, .opcode = 0x00 },
    [0xD5] = { .handler = push_handler, .bytes = 1, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xD6] = { .handler = sub_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xD7] = { .handler = rst_handler, .bytes = 1, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xD8] = { .handler = ret_handler, .bytes = 1, .cycles = 20, .conditional_cycles = 8, .opcode = 0x00 },
    [0xD9] = { .handler = reti_handler, .bytes = 1, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xDA] = { .handler = jp_handler, .bytes = 3, .cycles = 16, .conditional_cycles = 12, .opcode = 0x00 },
    [0xDB] = { .handler = illegal_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xDC] = { .handler = call_handler, .bytes = 3, .cycles = 24, .conditional_cycles = 12, .opcode = 0x00 },
    [0xDD] = { .handler = illegal_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xDE] = { .handler = sbc_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xDF] = { .handler = rst_handler, .bytes = 1, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xE0] = { .handler = ldh_handler, .bytes = 2, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0xE1] = { .handler = pop_handler, .bytes = 1, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0xE2] = { .handler = ldh_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xE3] = { .handler = illegal_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xE4] = { .handler = illegal_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xE5] = { .handler = push_handler, .bytes = 1, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xE6] = { .handler = and_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xE7] = { .handler = rst_handler, .bytes = 1, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xE8] = { .handler = add_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xE9] = { .handler = jp_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xEA] = { .handler = ld_handler, .bytes = 3, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xEB] = { .handler = illegal_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xEC] = { .handler = illegal_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xED] = { .handler = illegal_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xEE] = { .handler = xor_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xEF] = { .handler = rst_handler, .bytes = 1, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xF0] = { .handler = ldh_handler, .bytes = 2, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0xF1] = { .handler = pop_handler, .bytes = 1, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0xF2] = { .handler = ldh_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xF3] = { .handler = di_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xF4] = { .handler = illegal_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xF5] = { .handler = push_handler, .bytes = 1, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xF6] = { .handler = or_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xF7] = { .handler = rst_handler, .bytes = 1, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xF8] = { .handler = ld_handler, .bytes = 2, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0xF9] = { .handler = ld_handler, .bytes = 1, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xFA] = { .handler = ld_handler, .bytes = 3, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xFB] = { .handler = ei_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xFC] = { .handler = illegal_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xFD] = { .handler = illegal_handler, .bytes = 1, .cycles = 4, .conditional_cycles = 4, .opcode = 0x00 },
    [0xFE] = { .handler = cp_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xFF] = { .handler = rst_handler, .bytes = 1, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
};

instruction_info_t instructions_info[256] = {
    [0x00] = { .mnemonic = "NOP"},
    [0x01] = { .mnemonic = "LD"},
    [0x02] = { .mnemonic = "LD"},
    [0x03] = { .mnemonic = "INC"},
    [0x04] = { .mnemonic = "INC"},
    [0x05] = { .mnemonic = "DEC"},
    [0x06] = { .mnemonic = "LD"},
    [0x07] = { .mnemonic = "RLCA"},
    [0x08] = { .mnemonic = "LD"},
    [0x09] = { .mnemonic = "ADD"},
    [0x0A] = { .mnemonic = "LD"},
    [0x0B] = { .mnemonic = "DEC"},
    [0x0C] = { .mnemonic = "INC"},
    [0x0D] = { .mnemonic = "DEC"},
    [0x0E] = { .mnemonic = "LD"},
    [0x0F] = { .mnemonic = "RRCA"},
    [0x10] = { .mnemonic = "STOP"},
    [0x11] = { .mnemonic = "LD"},
    [0x12] = { .mnemonic = "LD"},
    [0x13] = { .mnemonic = "INC"},
    [0x14] = { .mnemonic = "INC"},
    [0x15] = { .mnemonic = "DEC"},
    [0x16] = { .mnemonic = "LD"},
    [0x17] = { .mnemonic = "RLA"},
    [0x18] = { .mnemonic = "JR"},
    [0x19] = { .mnemonic = "ADD"},
    [0x1A] = { .mnemonic = "LD"},
    [0x1B] = { .mnemonic = "DEC"},
    [0x1C] = { .mnemonic = "INC"},
    [0x1D] = { .mnemonic = "DEC"},
    [0x1E] = { .mnemonic = "LD"},
    [0x1F] = { .mnemonic = "RRA"},
    [0x20] = { .mnemonic = "JR"},
    [0x21] = { .mnemonic = "LD"},
    [0x22] = { .mnemonic = "LD"},
    [0x23] = { .mnemonic = "INC"},
    [0x24] = { .mnemonic = "INC"},
    [0x25] = { .mnemonic = "DEC"},
    [0x26] = { .mnemonic = "LD"},
    [0x27] = { .mnemonic = "DAA"},
    [0x28] = { .mnemonic = "JR"},
    [0x29] = { .mnemonic = "ADD"},
    [0x2A] = { .mnemonic = "LD"},
    [0x2B] = { .mnemonic = "DEC"},
    [0x2C] = { .mnemonic = "INC"},
    [0x2D] = { .mnemonic = "DEC"},
    [0x2E] = { .mnemonic = "LD"},
    [0x2F] = { .mnemonic = "CPL"},
    [0x30] = { .mnemonic = "JR"},
    [0x31] = { .mnemonic = "LD"},
    [0x32] = { .mnemonic = "LD"},
    [0x33] = { .mnemonic = "INC"},
    [0x34] = { .mnemonic = "INC"},
    [0x35] = { .mnemonic = "DEC"},
    [0x36] = { .mnemonic = "LD"},
    [0x37] = { .mnemonic = "SCF"},
    [0x38] = { .mnemonic = "JR"},
    [0x39] = { .mnemonic = "ADD"},
    [0x3A] = { .mnemonic = "LD"},
    [0x3B] = { .mnemonic = "DEC"},
    [0x3C] = { .mnemonic = "INC"},
    [0x3D] = { .mnemonic = "DEC"},
    [0x3E] = { .mnemonic = "LD"},
    [0x3F] = { .mnemonic = "CCF"},
    [0x40] = { .mnemonic = "LD"},
    [0x41] = { .mnemonic = "LD"},
    [0x42] = { .mnemonic = "LD"},
    [0x43] = { .mnemonic = "LD"},
    [0x44] = { .mnemonic = "LD"},
    [0x45] = { .mnemonic = "LD"},
    [0x46] = { .mnemonic = "LD"},
    [0x47] = { .mnemonic = "LD"},
    [0x48] = { .mnemonic = "LD"},
    [0x49] = { .mnemonic = "LD"},
    [0x4A] = { .mnemonic = "LD"},
    [0x4B] = { .mnemonic = "LD"},
    [0x4C] = { .mnemonic = "LD"},
    [0x4D] = { .mnemonic = "LD"},
    [0x4E] = { .mnemonic = "LD"},
    [0x4F] = { .mnemonic = "LD"},
    [0x50] = { .mnemonic = "LD"},
    [0x51] = { .mnemonic = "LD"},
    [0x52] = { .mnemonic = "LD"},
    [0x53] = { .mnemonic = "LD"},
    [0x54] = { .mnemonic = "LD"},
    [0x55] = { .mnemonic = "LD"},
    [0x56] = { .mnemonic = "LD"},
    [0x57] = { .mnemonic = "LD"},
    [0x58] = { .mnemonic = "LD"},
    [0x59] = { .mnemonic = "LD"},
    [0x5A] = { .mnemonic = "LD"},
    [0x5B] = { .mnemonic = "LD"},
    [0x5C] = { .mnemonic = "LD"},
    [0x5D] = { .mnemonic = "LD"},
    [0x5E] = { .mnemonic = "LD"},
    [0x5F] = { .mnemonic = "LD"},
    [0x60] = { .mnemonic = "LD"},
    [0x61] = { .mnemonic = "LD"},
    [0x62] = { .mnemonic = "LD"},
    [0x63] = { .mnemonic = "LD"},
    [0x64] = { .mnemonic = "LD"},
    [0x65] = { .mnemonic = "LD"},
    [0x66] = { .mnemonic = "LD"},
    [0x67] = { .mnemonic = "LD"},
    [0x68] = { .mnemonic = "LD"},
    [0x69] = { .mnemonic = "LD"},
    [0x6A] = { .mnemonic = "LD"},
    [0x6B] = { .mnemonic = "LD"},
    [0x6C] = { .mnemonic = "LD"},
    [0x6D] = { .mnemonic = "LD"},
    [0x6E] = { .mnemonic = "LD"},
    [0x6F] = { .mnemonic = "LD"},
    [0x70] = { .mnemonic = "LD"},
    [0x71] = { .mnemonic = "LD"},
    [0x72] = { .mnemonic = "LD"},
    [0x73] = { .mnemonic = "LD"},
    [0x74] = { .mnemonic = "LD"},
    [0x75] = { .mnemonic = "LD"},
    [0x76] = { .mnemonic = "HALT"},
    [0x77] = { .mnemonic = "LD"},
    [0x78] = { .mnemonic = "LD"},
    [0x79] = { .mnemonic = "LD"},
    [0x7A] = { .mnemonic = "LD"},
    [0x7B] = { .mnemonic = "LD"},
    [0x7C] = { .mnemonic = "LD"},
    [0x7D] = { .mnemonic = "LD"},
    [0x7E] = { .mnemonic = "LD"},
    [0x7F] = { .mnemonic = "LD"},
    [0x80] = { .mnemonic = "ADD"},
    [0x81] = { .mnemonic = "ADD"},
    [0x82] = { .mnemonic = "ADD"},
    [0x83] = { .mnemonic = "ADD"},
    [0x84] = { .mnemonic = "ADD"},
    [0x85] = { .mnemonic = "ADD"},
    [0x86] = { .mnemonic = "ADD"},
    [0x87] = { .mnemonic = "ADD"},
    [0x88] = { .mnemonic = "ADC"},
    [0x89] = { .mnemonic = "ADC"},
    [0x8A] = { .mnemonic = "ADC"},
    [0x8B] = { .mnemonic = "ADC"},
    [0x8C] = { .mnemonic = "ADC"},
    [0x8D] = { .mnemonic = "ADC"},
    [0x8E] = { .mnemonic = "ADC"},
    [0x8F] = { .mnemonic = "ADC"},
    [0x90] = { .mnemonic = "SUB"},
    [0x91] = { .mnemonic = "SUB"},
    [0x92] = { .mnemonic = "SUB"},
    [0x93] = { .mnemonic = "SUB"},
    [0x94] = { .mnemonic = "SUB"},
    [0x95] = { .mnemonic = "SUB"},
    [0x96] = { .mnemonic = "SUB"},
    [0x97] = { .mnemonic = "SUB"},
    [0x98] = { .mnemonic = "SBC"},
    [0x99] = { .mnemonic = "SBC"},
    [0x9A] = { .mnemonic = "SBC"},
    [0x9B] = { .mnemonic = "SBC"},
    [0x9C] = { .mnemonic = "SBC"},
    [0x9D] = { .mnemonic = "SBC"},
    [0x9E] = { .mnemonic = "SBC"},
    [0x9F] = { .mnemonic = "SBC"},
    [0xA0] = { .mnemonic = "AND"},
    [0xA1] = { .mnemonic = "AND"},
    [0xA2] = { .mnemonic = "AND"},
    [0xA3] = { .mnemonic = "AND"},
    [0xA4] = { .mnemonic = "AND"},
    [0xA5] = { .mnemonic = "AND"},
    [0xA6] = { .mnemonic = "AND"},
    [0xA7] = { .mnemonic = "AND"},
    [0xA8] = { .mnemonic = "XOR"},
    [0xA9] = { .mnemonic = "XOR"},
    [0xAA] = { .mnemonic = "XOR"},
    [0xAB] = { .mnemonic = "XOR"},
    [0xAC] = { .mnemonic = "XOR"},
    [0xAD] = { .mnemonic = "XOR"},
    [0xAE] = { .mnemonic = "XOR"},
    [0xAF] = { .mnemonic = "XOR"},
    [0xB0] = { .mnemonic = "OR"},
    [0xB1] = { .mnemonic = "OR"},
    [0xB2] = { .mnemonic = "OR"},
    [0xB3] = { .mnemonic = "OR"},
    [0xB4] = { .mnemonic = "OR"},
    [0xB5] = { .mnemonic = "OR"},
    [0xB6] = { .mnemonic = "OR"},
    [0xB7] = { .mnemonic = "OR"},
    [0xB8] = { .mnemonic = "CP"},
    [0xB9] = { .mnemonic = "CP"},
    [0xBA] = { .mnemonic = "CP"},
    [0xBB] = { .mnemonic = "CP"},
    [0xBC] = { .mnemonic = "CP"},
    [0xBD] = { .mnemonic = "CP"},
    [0xBE] = { .mnemonic = "CP"},
    [0xBF] = { .mnemonic = "CP"},
    [0xC0] = { .mnemonic = "RET"},
    [0xC1] = { .mnemonic = "POP"},
    [0xC2] = { .mnemonic = "JP"},
    [0xC3] = { .mnemonic = "JP"},
    [0xC4] = { .mnemonic = "CALL"},
    [0xC5] = { .mnemonic = "PUSH"},
    [0xC6] = { .mnemonic = "ADD"},
    [0xC7] = { .mnemonic = "RST"},
    [0xC8] = { .mnemonic = "RET"},
    [0xC9] = { .mnemonic = "RET"},
    [0xCA] = { .mnemonic = "JP"},
    [0xCB] = { .mnemonic = "PREFIX"},
    [0xCC] = { .mnemonic = "CALL"},
    [0xCD] = { .mnemonic = "CALL"},
    [0xCE] = { .mnemonic = "ADC"},
    [0xCF] = { .mnemonic = "RST"},
    [0xD0] = { .mnemonic = "RET"},
    [0xD1] = { .mnemonic = "POP"},
    [0xD2] = { .mnemonic = "JP"},
    [0xD3] = { .mnemonic = "ILLEGAL_D3"},
    [0xD4] = { .mnemonic = "CALL"},
    [0xD5] = { .mnemonic = "PUSH"},
    [0xD6] = { .mnemonic = "SUB"},
    [0xD7] = { .mnemonic = "RST"},
    [0xD8] = { .mnemonic = "RET"},
    [0xD9] = { .mnemonic = "RETI"},
    [0xDA] = { .mnemonic = "JP"},
    [0xDB] = { .mnemonic = "ILLEGAL_DB"},
    [0xDC] = { .mnemonic = "CALL"},
    [0xDD] = { .mnemonic = "ILLEGAL_DD"},
    [0xDE] = { .mnemonic = "SBC"},
    [0xDF] = { .mnemonic = "RST"},
    [0xE0] = { .mnemonic = "LDH"},
    [0xE1] = { .mnemonic = "POP"},
    [0xE2] = { .mnemonic = "LDH"},
    [0xE3] = { .mnemonic = "ILLEGAL_E3"},
    [0xE4] = { .mnemonic = "ILLEGAL_E4"},
    [0xE5] = { .mnemonic = "PUSH"},
    [0xE6] = { .mnemonic = "AND"},
    [0xE7] = { .mnemonic = "RST"},
    [0xE8] = { .mnemonic = "ADD"},
    [0xE9] = { .mnemonic = "JP"},
    [0xEA] = { .mnemonic = "LD"},
    [0xEB] = { .mnemonic = "ILLEGAL_EB"},
    [0xEC] = { .mnemonic = "ILLEGAL_EC"},
    [0xED] = { .mnemonic = "ILLEGAL_ED"},
    [0xEE] = { .mnemonic = "XOR"},
    [0xEF] = { .mnemonic = "RST"},
    [0xF0] = { .mnemonic = "LDH"},
    [0xF1] = { .mnemonic = "POP"},
    [0xF2] = { .mnemonic = "LDH"},
    [0xF3] = { .mnemonic = "DI"},
    [0xF4] = { .mnemonic = "ILLEGAL_F4"},
    [0xF5] = { .mnemonic = "PUSH"},
    [0xF6] = { .mnemonic = "OR"},
    [0xF7] = { .mnemonic = "RST"},
    [0xF8] = { .mnemonic = "LD"},
    [0xF9] = { .mnemonic = "LD"},
    [0xFA] = { .mnemonic = "LD"},
    [0xFB] = { .mnemonic = "EI"},
    [0xFC] = { .mnemonic = "ILLEGAL_FC"},
    [0xFD] = { .mnemonic = "ILLEGAL_FD"},
    [0xFE] = { .mnemonic = "CP"},
    [0xFF] = { .mnemonic = "RST"},
};

instruction_t prefix_instructions[256] = {
    [0x00] = { .handler = rlc_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x01] = { .handler = rlc_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x02] = { .handler = rlc_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x03] = { .handler = rlc_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x04] = { .handler = rlc_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x05] = { .handler = rlc_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x06] = { .handler = rlc_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0x07] = { .handler = rlc_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x08] = { .handler = rrc_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x09] = { .handler = rrc_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x0A] = { .handler = rrc_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x0B] = { .handler = rrc_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x0C] = { .handler = rrc_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x0D] = { .handler = rrc_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x0E] = { .handler = rrc_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0x0F] = { .handler = rrc_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x10] = { .handler = rl_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x11] = { .handler = rl_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x12] = { .handler = rl_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x13] = { .handler = rl_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x14] = { .handler = rl_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x15] = { .handler = rl_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x16] = { .handler = rl_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0x17] = { .handler = rl_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x18] = { .handler = rr_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x19] = { .handler = rr_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x1A] = { .handler = rr_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x1B] = { .handler = rr_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x1C] = { .handler = rr_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x1D] = { .handler = rr_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x1E] = { .handler = rr_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0x1F] = { .handler = rr_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x20] = { .handler = sla_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x21] = { .handler = sla_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x22] = { .handler = sla_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x23] = { .handler = sla_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x24] = { .handler = sla_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x25] = { .handler = sla_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x26] = { .handler = sla_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0x27] = { .handler = sla_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x28] = { .handler = sra_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x29] = { .handler = sra_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x2A] = { .handler = sra_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x2B] = { .handler = sra_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x2C] = { .handler = sra_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x2D] = { .handler = sra_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x2E] = { .handler = sra_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0x2F] = { .handler = sra_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x30] = { .handler = swap_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x31] = { .handler = swap_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x32] = { .handler = swap_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x33] = { .handler = swap_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x34] = { .handler = swap_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x35] = { .handler = swap_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x36] = { .handler = swap_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0x37] = { .handler = swap_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x38] = { .handler = srl_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x39] = { .handler = srl_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x3A] = { .handler = srl_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x3B] = { .handler = srl_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x3C] = { .handler = srl_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x3D] = { .handler = srl_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x3E] = { .handler = srl_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0x3F] = { .handler = srl_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x40] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x41] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x42] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x43] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x44] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x45] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x46] = { .handler = bit_handler, .bytes = 2, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0x47] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x48] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x49] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x4A] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x4B] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x4C] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x4D] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x4E] = { .handler = bit_handler, .bytes = 2, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0x4F] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x50] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x51] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x52] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x53] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x54] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x55] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x56] = { .handler = bit_handler, .bytes = 2, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0x57] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x58] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x59] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x5A] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x5B] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x5C] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x5D] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x5E] = { .handler = bit_handler, .bytes = 2, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0x5F] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x60] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x61] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x62] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x63] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x64] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x65] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x66] = { .handler = bit_handler, .bytes = 2, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0x67] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x68] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x69] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x6A] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x6B] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x6C] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x6D] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x6E] = { .handler = bit_handler, .bytes = 2, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0x6F] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x70] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x71] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x72] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x73] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x74] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x75] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x76] = { .handler = bit_handler, .bytes = 2, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0x77] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x78] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x79] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x7A] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x7B] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x7C] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x7D] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x7E] = { .handler = bit_handler, .bytes = 2, .cycles = 12, .conditional_cycles = 12, .opcode = 0x00 },
    [0x7F] = { .handler = bit_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x80] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x81] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x82] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x83] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x84] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x85] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x86] = { .handler = res_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0x87] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x88] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x89] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x8A] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x8B] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x8C] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x8D] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x8E] = { .handler = res_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0x8F] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x90] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x91] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x92] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x93] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x94] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x95] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x96] = { .handler = res_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0x97] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x98] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x99] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x9A] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x9B] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x9C] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x9D] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0x9E] = { .handler = res_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0x9F] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xA0] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xA1] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xA2] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xA3] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xA4] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xA5] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xA6] = { .handler = res_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xA7] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xA8] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xA9] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xAA] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xAB] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xAC] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xAD] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xAE] = { .handler = res_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xAF] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xB0] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xB1] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xB2] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xB3] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xB4] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xB5] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xB6] = { .handler = res_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xB7] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xB8] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xB9] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xBA] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xBB] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xBC] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xBD] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xBE] = { .handler = res_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xBF] = { .handler = res_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xC0] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xC1] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xC2] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xC3] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xC4] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xC5] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xC6] = { .handler = set_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xC7] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xC8] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xC9] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xCA] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xCB] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xCC] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xCD] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xCE] = { .handler = set_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xCF] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xD0] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xD1] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xD2] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xD3] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xD4] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xD5] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xD6] = { .handler = set_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xD7] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xD8] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xD9] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xDA] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xDB] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xDC] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xDD] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xDE] = { .handler = set_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xDF] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xE0] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xE1] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xE2] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xE3] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xE4] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xE5] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xE6] = { .handler = set_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xE7] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xE8] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xE9] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xEA] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xEB] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xEC] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xED] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xEE] = { .handler = set_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xEF] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xF0] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xF1] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xF2] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xF3] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xF4] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xF5] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xF6] = { .handler = set_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xF7] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xF8] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xF9] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xFA] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xFB] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xFC] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xFD] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
    [0xFE] = { .handler = set_handler, .bytes = 2, .cycles = 16, .conditional_cycles = 16, .opcode = 0x00 },
    [0xFF] = { .handler = set_handler, .bytes = 2, .cycles = 8, .conditional_cycles = 8, .opcode = 0x00 },
};

instruction_info_t prefix_instructions_info[256] = {
    [0x00] = { .mnemonic = "RLC" },
    [0x01] = { .mnemonic = "RLC" },
    [0x02] = { .mnemonic = "RLC" },
    [0x03] = { .mnemonic = "RLC" },
    [0x04] = { .mnemonic = "RLC" },
    [0x05] = { .mnemonic = "RLC" },
    [0x06] = { .mnemonic = "RLC" },
    [0x07] = { .mnemonic = "RLC" },
    [0x08] = { .mnemonic = "RRC" },
    [0x09] = { .mnemonic = "RRC" },
    [0x0A] = { .mnemonic = "RRC" },
    [0x0B] = { .mnemonic = "RRC" },
    [0x0C] = { .mnemonic = "RRC" },
    [0x0D] = { .mnemonic = "RRC" },
    [0x0E] = { .mnemonic = "RRC" },
    [0x0F] = { .mnemonic = "RRC" },
    [0x10] = { .mnemonic = "RL" },
    [0x11] = { .mnemonic = "RL" },
    [0x12] = { .mnemonic = "RL" },
    [0x13] = { .mnemonic = "RL" },
    [0x14] = { .mnemonic = "RL" },
    [0x15] = { .mnemonic = "RL" },
    [0x16] = { .mnemonic = "RL" },
    [0x17] = { .mnemonic = "RL" },
    [0x18] = { .mnemonic = "RR" },
    [0x19] = { .mnemonic = "RR" },
    [0x1A] = { .mnemonic = "RR" },
    [0x1B] = { .mnemonic = "RR" },
    [0x1C] = { .mnemonic = "RR" },
    [0x1D] = { .mnemonic = "RR" },
    [0x1E] = { .mnemonic = "RR" },
    [0x1F] = { .mnemonic = "RR" },
    [0x20] = { .mnemonic = "SLA" },
    [0x21] = { .mnemonic = "SLA" },
    [0x22] = { .mnemonic = "SLA" },
    [0x23] = { .mnemonic = "SLA" },
    [0x24] = { .mnemonic = "SLA" },
    [0x25] = { .mnemonic = "SLA" },
    [0x26] = { .mnemonic = "SLA" },
    [0x27] = { .mnemonic = "SLA" },
    [0x28] = { .mnemonic = "SRA" },
    [0x29] = { .mnemonic = "SRA" },
    [0x2A] = { .mnemonic = "SRA" },
    [0x2B] = { .mnemonic = "SRA" },
    [0x2C] = { .mnemonic = "SRA" },
    [0x2D] = { .mnemonic = "SRA" },
    [0x2E] = { .mnemonic = "SRA" },
    [0x2F] = { .mnemonic = "SRA" },
    [0x30] = { .mnemonic = "SWAP" },
    [0x31] = { .mnemonic = "SWAP" },
    [0x32] = { .mnemonic = "SWAP" },
    [0x33] = { .mnemonic = "SWAP" },
    [0x34] = { .mnemonic = "SWAP" },
    [0x35] = { .mnemonic = "SWAP" },
    [0x36] = { .mnemonic = "SWAP" },
    [0x37] = { .mnemonic = "SWAP" },
    [0x38] = { .mnemonic = "SRL" },
    [0x39] = { .mnemonic = "SRL" },
    [0x3A] = { .mnemonic = "SRL" },
    [0x3B] = { .mnemonic = "SRL" },
    [0x3C] = { .mnemonic = "SRL" },
    [0x3D] = { .mnemonic = "SRL" },
    [0x3E] = { .mnemonic = "SRL" },
    [0x3F] = { .mnemonic = "SRL" },
    [0x40] = { .mnemonic = "BIT" },
    [0x41] = { .mnemonic = "BIT" },
    [0x42] = { .mnemonic = "BIT" },
    [0x43] = { .mnemonic = "BIT" },
    [0x44] = { .mnemonic = "BIT" },
    [0x45] = { .mnemonic = "BIT" },
    [0x46] = { .mnemonic = "BIT" },
    [0x47] = { .mnemonic = "BIT" },
    [0x48] = { .mnemonic = "BIT" },
    [0x49] = { .mnemonic = "BIT" },
    [0x4A] = { .mnemonic = "BIT" },
    [0x4B] = { .mnemonic = "BIT" },
    [0x4C] = { .mnemonic = "BIT" },
    [0x4D] = { .mnemonic = "BIT" },
    [0x4E] = { .mnemonic = "BIT" },
    [0x4F] = { .mnemonic = "BIT" },
    [0x50] = { .mnemonic = "BIT" },
    [0x51] = { .mnemonic = "BIT" },
    [0x52] = { .mnemonic = "BIT" },
    [0x53] = { .mnemonic = "BIT" },
    [0x54] = { .mnemonic = "BIT" },
    [0x55] = { .mnemonic = "BIT" },
    [0x56] = { .mnemonic = "BIT" },
    [0x57] = { .mnemonic = "BIT" },
    [0x58] = { .mnemonic = "BIT" },
    [0x59] = { .mnemonic = "BIT" },
    [0x5A] = { .mnemonic = "BIT" },
    [0x5B] = { .mnemonic = "BIT" },
    [0x5C] = { .mnemonic = "BIT" },
    [0x5D] = { .mnemonic = "BIT" },
    [0x5E] = { .mnemonic = "BIT" },
    [0x5F] = { .mnemonic = "BIT" },
    [0x60] = { .mnemonic = "BIT" },
    [0x61] = { .mnemonic = "BIT" },
    [0x62] = { .mnemonic = "BIT" },
    [0x63] = { .mnemonic = "BIT" },
    [0x64] = { .mnemonic = "BIT" },
    [0x65] = { .mnemonic = "BIT" },
    [0x66] = { .mnemonic = "BIT" },
    [0x67] = { .mnemonic = "BIT" },
    [0x68] = { .mnemonic = "BIT" },
    [0x69] = { .mnemonic = "BIT" },
    [0x6A] = { .mnemonic = "BIT" },
    [0x6B] = { .mnemonic = "BIT" },
    [0x6C] = { .mnemonic = "BIT" },
    [0x6D] = { .mnemonic = "BIT" },
    [0x6E] = { .mnemonic = "BIT" },
    [0x6F] = { .mnemonic = "BIT" },
    [0x70] = { .mnemonic = "BIT" },
    [0x71] = { .mnemonic = "BIT" },
    [0x72] = { .mnemonic = "BIT" },
    [0x73] = { .mnemonic = "BIT" },
    [0x74] = { .mnemonic = "BIT" },
    [0x75] = { .mnemonic = "BIT" },
    [0x76] = { .mnemonic = "BIT" },
    [0x77] = { .mnemonic = "BIT" },
    [0x78] = { .mnemonic = "BIT" },
    [0x79] = { .mnemonic = "BIT" },
    [0x7A] = { .mnemonic = "BIT" },
    [0x7B] = { .mnemonic = "BIT" },
    [0x7C] = { .mnemonic = "BIT" },
    [0x7D] = { .mnemonic = "BIT" },
    [0x7E] = { .mnemonic = "BIT" },
    [0x7F] = { .mnemonic = "BIT" },
    [0x80] = { .mnemonic = "RES" },
    [0x81] = { .mnemonic = "RES" },
    [0x82] = { .mnemonic = "RES" },
    [0x83] = { .mnemonic = "RES" },
    [0x84] = { .mnemonic = "RES" },
    [0x85] = { .mnemonic = "RES" },
    [0x86] = { .mnemonic = "RES" },
    [0x87] = { .mnemonic = "RES" },
    [0x88] = { .mnemonic = "RES" },
    [0x89] = { .mnemonic = "RES" },
    [0x8A] = { .mnemonic = "RES" },
    [0x8B] = { .mnemonic = "RES" },
    [0x8C] = { .mnemonic = "RES" },
    [0x8D] = { .mnemonic = "RES" },
    [0x8E] = { .mnemonic = "RES" },
    [0x8F] = { .mnemonic = "RES" },
    [0x90] = { .mnemonic = "RES" },
    [0x91] = { .mnemonic = "RES" },
    [0x92] = { .mnemonic = "RES" },
    [0x93] = { .mnemonic = "RES" },
    [0x94] = { .mnemonic = "RES" },
    [0x95] = { .mnemonic = "RES" },
    [0x96] = { .mnemonic = "RES" },
    [0x97] = { .mnemonic = "RES" },
    [0x98] = { .mnemonic = "RES" },
    [0x99] = { .mnemonic = "RES" },
    [0x9A] = { .mnemonic = "RES" },
    [0x9B] = { .mnemonic = "RES" },
    [0x9C] = { .mnemonic = "RES" },
    [0x9D] = { .mnemonic = "RES" },
    [0x9E] = { .mnemonic = "RES" },
    [0x9F] = { .mnemonic = "RES" },
    [0xA0] = { .mnemonic = "RES" },
    [0xA1] = { .mnemonic = "RES" },
    [0xA2] = { .mnemonic = "RES" },
    [0xA3] = { .mnemonic = "RES" },
    [0xA4] = { .mnemonic = "RES" },
    [0xA5] = { .mnemonic = "RES" },
    [0xA6] = { .mnemonic = "RES" },
    [0xA7] = { .mnemonic = "RES" },
    [0xA8] = { .mnemonic = "RES" },
    [0xA9] = { .mnemonic = "RES" },
    [0xAA] = { .mnemonic = "RES" },
    [0xAB] = { .mnemonic = "RES" },
    [0xAC] = { .mnemonic = "RES" },
    [0xAD] = { .mnemonic = "RES" },
    [0xAE] = { .mnemonic = "RES" },
    [0xAF] = { .mnemonic = "RES" },
    [0xB0] = { .mnemonic = "RES" },
    [0xB1] = { .mnemonic = "RES" },
    [0xB2] = { .mnemonic = "RES" },
    [0xB3] = { .mnemonic = "RES" },
    [0xB4] = { .mnemonic = "RES" },
    [0xB5] = { .mnemonic = "RES" },
    [0xB6] = { .mnemonic = "RES" },
    [0xB7] = { .mnemonic = "RES" },
    [0xB8] = { .mnemonic = "RES" },
    [0xB9] = { .mnemonic = "RES" },
    [0xBA] = { .mnemonic = "RES" },
    [0xBB] = { .mnemonic = "RES" },
    [0xBC] = { .mnemonic = "RES" },
    [0xBD] = { .mnemonic = "RES" },
    [0xBE] = { .mnemonic = "RES" },
    [0xBF] = { .mnemonic = "RES" },
    [0xC0] = { .mnemonic = "SET" },
    [0xC1] = { .mnemonic = "SET" },
    [0xC2] = { .mnemonic = "SET" },
    [0xC3] = { .mnemonic = "SET" },
    [0xC4] = { .mnemonic = "SET" },
    [0xC5] = { .mnemonic = "SET" },
    [0xC6] = { .mnemonic = "SET" },
    [0xC7] = { .mnemonic = "SET" },
    [0xC8] = { .mnemonic = "SET" },
    [0xC9] = { .mnemonic = "SET" },
    [0xCA] = { .mnemonic = "SET" },
    [0xCB] = { .mnemonic = "SET" },
    [0xCC] = { .mnemonic = "SET" },
    [0xCD] = { .mnemonic = "SET" },
    [0xCE] = { .mnemonic = "SET" },
    [0xCF] = { .mnemonic = "SET" },
    [0xD0] = { .mnemonic = "SET" },
    [0xD1] = { .mnemonic = "SET" },
    [0xD2] = { .mnemonic = "SET" },
    [0xD3] = { .mnemonic = "SET" },
    [0xD4] = { .mnemonic = "SET" },
    [0xD5] = { .mnemonic = "SET" },
    [0xD6] = { .mnemonic = "SET" },
    [0xD7] = { .mnemonic = "SET" },
    [0xD8] = { .mnemonic = "SET" },
    [0xD9] = { .mnemonic = "SET" },
    [0xDA] = { .mnemonic = "SET" },
    [0xDB] = { .mnemonic = "SET" },
    [0xDC] = { .mnemonic = "SET" },
    [0xDD] = { .mnemonic = "SET" },
    [0xDE] = { .mnemonic = "SET" },
    [0xDF] = { .mnemonic = "SET" },
    [0xE0] = { .mnemonic = "SET" },
    [0xE1] = { .mnemonic = "SET" },
    [0xE2] = { .mnemonic = "SET" },
    [0xE3] = { .mnemonic = "SET" },
    [0xE4] = { .mnemonic = "SET" },
    [0xE5] = { .mnemonic = "SET" },
    [0xE6] = { .mnemonic = "SET" },
    [0xE7] = { .mnemonic = "SET" },
    [0xE8] = { .mnemonic = "SET" },
    [0xE9] = { .mnemonic = "SET" },
    [0xEA] = { .mnemonic = "SET" },
    [0xEB] = { .mnemonic = "SET" },
    [0xEC] = { .mnemonic = "SET" },
    [0xED] = { .mnemonic = "SET" },
    [0xEE] = { .mnemonic = "SET" },
    [0xEF] = { .mnemonic = "SET" },
    [0xF0] = { .mnemonic = "SET" },
    [0xF1] = { .mnemonic = "SET" },
    [0xF2] = { .mnemonic = "SET" },
    [0xF3] = { .mnemonic = "SET" },
    [0xF4] = { .mnemonic = "SET" },
    [0xF5] = { .mnemonic = "SET" },
    [0xF6] = { .mnemonic = "SET" },
    [0xF7] = { .mnemonic = "SET" },
    [0xF8] = { .mnemonic = "SET" },
    [0xF9] = { .mnemonic = "SET" },
    [0xFA] = { .mnemonic = "SET" },
    [0xFB] = { .mnemonic = "SET" },
    [0xFC] = { .mnemonic = "SET" },
    [0xFD] = { .mnemonic = "SET" },
    [0xFE] = { .mnemonic = "SET" },
    [0xFF] = { .mnemonic = "SET" },
};
