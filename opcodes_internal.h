
#pragma once
#include <stdint.h>


uint16_t addr_abs(void);
uint16_t addr_abs_ind(uint8_t offset);
uint16_t addr_indexed_indirect(void);
uint16_t addr_indirect_indexed(void);
uint16_t addr_indirect_indexed_penless(void);
uint16_t addr_abs_ind_penless(uint8_t offset);
void sbc_exec(uint16_t addr);