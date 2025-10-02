#pragma once
#include <stdint.h>

typedef void (*op_handler)(void);

extern op_handler op_hand[256];
extern uint8_t op_cyc[256];

void op_hand_init(void);
