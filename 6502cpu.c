#include <stdio.h>
#include "6502cpu.h"
#include "memory.h"
#include "opcodes.h"

CPU cpu;

void exec_opcode(FILE* log)
{
	// memory[0xFE] = rand() & 0xFF;
	// uint16_t old_PC = cpu.PC;
	uint8_t opcode = read_mem(cpu.PC++);
	// fprintf(log, "%04X %02X %02X %02X A: %02X X: %02X Y: %02X SP: %02X P: %02X Cyc: %d\n", 
	// 	old_PC, opcode, read_mem(old_PC + 1), read_mem(old_PC + 2), 
	// 	cpu.A, cpu.X, cpu.Y, cpu.SP, cpu.flags, cpu.cycles);
	// // for(int i = 0; i < 16; i++)
	// 	fprintf(log, "%02X ", read_mem(0x700 + i));
	// fprintf(log, "\n");
	
	op_hand[opcode]();
	cpu.cycles += op_cyc[opcode];
}


void init_cpu(void)
{
	cpu.A = 0;
	cpu.X = 0;
	cpu.Y = 0;
	cpu.flags = 0x24;
	cpu.SP = 0xFF;
	cpu.PC = PROG_START;
	cpu.cycles = 7;
	cpu.triggered_brk = false;
}

void set_NZ_flags(uint8_t val)
{
	cpu.Z = (val == 0);
	cpu.N = (val & 0x80) >> 7;
}


void push_st(uint8_t op)
{
	write_mem(STACK_ADDR + cpu.SP, op);
	cpu.SP--;
}

uint8_t pop_st(void)
{
	cpu.SP++;
	return read_mem(STACK_ADDR + cpu.SP);
}

void trigger_nmi(void)
{
	push_st((uint8_t)((cpu.PC+1) >> 8));
	push_st((uint8_t)((cpu.PC+1) & 0xFF));
	uint8_t status = cpu.flags | 0x30;
	push_st(status);
	cpu.I = 1;
	cpu.PC = read_mem(0xFFFA) | (read_mem(0xFFFB) << 8);
	
}

void trigger_irq(void)
{
	if(cpu.I == 0){
		push_st((uint8_t)((cpu.PC+1) >> 8));
		push_st((uint8_t)((cpu.PC+1) & 0xFF));
		uint8_t status = cpu.flags | 0x30;
		push_st(status);
		cpu.I = 1;
		cpu.PC = read_mem(0xFFFE) | (read_mem(0xFFFF) << 8);
	}
}

void trigger_reset(void)
{
	cpu.PC = read_mem(0xFFFC) | (read_mem(0xFFFD) << 8);	
}
