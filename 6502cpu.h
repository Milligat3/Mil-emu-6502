#pragma once
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#define STACK_ADDR 0x100

typedef struct 
{
	uint8_t A, X, Y, SP;
	uint16_t PC;
	uint16_t cycles;
	union {
        uint8_t flags;
        struct {
            uint8_t C : 1;  
            uint8_t Z : 1;  
            uint8_t I : 1;  
            uint8_t D : 1;  
            uint8_t B : 1;  
            uint8_t U : 1;  
            uint8_t V : 1;  
            uint8_t N : 1; 
        };
	};
	bool triggered_brk;
}CPU;

extern CPU cpu;

void init_cpu(void);
void set_NZ_flags(uint8_t val);
void push_st(uint8_t op);
uint8_t pop_st(void);
void trigger_nmi(void);
void trigger_irq(void);
void trigger_reset(void);
void exec_opcode(FILE* log);