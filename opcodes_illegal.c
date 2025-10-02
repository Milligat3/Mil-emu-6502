#include "memory.h"
#include "6502cpu.h"
#include "opcodes_internal.h"
#include "opcodes.h"

// Illegal opcodes

// Illegal NOPs
static void op_1A(void) // NOP impl, will assign to 3A 5A, 7A, DA and FA
{
	// Still nothing, 'kay?
	return; 
}

static void op_80(void) // NOP imm, will assign to 82 89 C2 and E2
{
	cpu.PC++;
}

static void op_04(void) // NOP zpg 44 and 64 too
{
	cpu.PC++;
}

static void op_14(void) // NOP zpg, X 34 54 74 D4 F4
{
	cpu.PC++;
}

static void op_0C(void) // NOP abs 
{
	addr_abs();
}

static void op_1C(void) // NOP abs, X 3C 5C 7C DC FC
{
	addr_abs_ind(cpu.X);
}

// JAM, HLT, KIL - whatever
static void op_JAM(void) // universal jam
{
	cpu.PC--;
	cpu.I = 0;
} 
// opcodes are 02 12 22 32 42 52 62 72 92 B2 D2 F2

static void op_4B(void) // ALR (ASR) imm
{
	cpu.A = cpu.A & read_mem(cpu.PC++);
	cpu.C = cpu.A & 0x1;
	cpu.A = cpu.A >> 1;
	set_NZ_flags(cpu.A);
}

static void op_0B(void) // ANC imm 2B too
{
	cpu.A = cpu.A & read_mem(cpu.PC++);
	cpu.C = cpu.A >> 7;
	set_NZ_flags(cpu.A);
}

static void op_8B(void) // ANE imm - the most unstable operation. DO NOT USE
{
	cpu.A = (cpu.A | 0xEE) & cpu.X & read_mem(cpu.PC++);
	set_NZ_flags(cpu.A);
}

static void op_6B(void) // ARRgh!
{
	cpu.A = cpu.A & read_mem(cpu.PC++);
	uint8_t new_carry = cpu.A & 0x1;
	uint8_t result = (cpu.A >> 1) | (cpu.C << 7);
	cpu.C = new_carry;
	cpu.A = result;
	cpu.V = ((result >> 6) & 0x1) ^ ((result >> 5) & 0x1);
	set_NZ_flags(cpu.A);
}

// DCP family

static void dcp_exec(uint16_t addr)
{
	uint16_t result = read_mem(addr) - 1;
	write_mem(addr, (uint8_t) result);
	set_NZ_flags(result);
	uint16_t res16 = cpu.A - (uint8_t) result;
	set_NZ_flags((uint8_t)(res16 & 0xFF));
	cpu.C = (res16 <= 0xFF);
}

static void op_C7(void) // DCP zpg
{
	uint16_t addr = read_mem(cpu.PC++);
	dcp_exec(addr);	
}

static void op_D7(void) // DCP zpg, X
{
	uint16_t addr = (read_mem(cpu.PC++) + cpu.X) & 0xFF;
	dcp_exec(addr);
}

static void op_CF(void) // DCP abs
{
	uint16_t addr = addr_abs();
	dcp_exec(addr);
}

static void op_DF(void) // DCP abs, X
{
	uint16_t addr = addr_abs_ind_penless(cpu.X);
	dcp_exec(addr);
}

static void op_DB(void) // DCP abs, Y
{
	uint16_t addr = addr_abs_ind_penless(cpu.Y);
	dcp_exec(addr);
}

static void op_C3(void) // DCP (ind, X)
{
	uint16_t addr = addr_indexed_indirect();
	dcp_exec(addr);
}

static void op_D3(void) // DCP (ind), Y
{
	uint16_t addr = addr_indirect_indexed_penless();
	dcp_exec(addr);
}

// ISB family

static void isb_exec(uint16_t addr)
{
	uint8_t res = read_mem(addr) + 1;
	set_NZ_flags(res);
	write_mem(addr, res);

	if(/*cpu.D == 0*/ 1)
	{
		uint16_t result = cpu.A - res - (1 - cpu.C);
		cpu.V = ((cpu.A ^ res) & (cpu.A ^ result) & 0x80) >> 7; // If significant bits of 1-st and 2-nd operands are diff (XOR gives us 1) and 1-st operand significant bit is not the same as result's then we have overflow
		set_NZ_flags((uint8_t)(result & 0xFF));
		cpu.C = (result <= 0xFF);
		cpu.A = result & 0xFF;
	}
	else
	{
		uint16_t normal_res = cpu.A - res - (1 - cpu.C);

		uint8_t res_l = (cpu.A & 0xF) - (res & 0xF) - (1 - cpu.C);
		uint8_t borrow_l = res_l & 0x10;
		if(borrow_l) res_l -= 6;
		res_l &= 0x0F;

		uint8_t res_h = (cpu.A >> 4) - (res >> 4) - (borrow_l != 0);
		uint8_t borrow_h = res_h & 0x10;
		if (borrow_h) res_h -= 6;
		res_h &= 0x0F;
		uint8_t old_A = cpu.A;
		cpu.A = (res_h << 4) | res_l;

		cpu.C = !borrow_h;
		cpu.Z = (cpu.A == 0);
		cpu.V = ((normal_res ^ old_A) & (old_A ^ res) & 0x80) ? 1: 0;
		cpu.N = (cpu.A & 0x80) != 0;
	}
}

static void op_E7(void) // ISB zpg
{
	uint16_t addr = read_mem(cpu.PC++);
	isb_exec(addr);	
}

static void op_F7(void) // ISB zpg, X
{
	uint16_t addr = (read_mem(cpu.PC++) + cpu.X) & 0xFF;
	isb_exec(addr);
}

static void op_EF(void) // ISB abs
{
	uint16_t addr = addr_abs();
	isb_exec(addr);
}

static void op_FF(void) // ISB abs, X
{
	uint16_t addr = addr_abs_ind_penless(cpu.X);
	isb_exec(addr);
}

static void op_FB(void) // ISB abs, Y
{
	uint16_t addr = addr_abs_ind_penless(cpu.Y);
	isb_exec(addr);
}

static void op_E3(void) // ISB (ind, X)
{
	uint16_t addr = addr_indexed_indirect();
	isb_exec(addr);
}

static void op_F3(void) // ISB (ind), Y
{
	uint16_t addr = addr_indirect_indexed_penless();
	isb_exec(addr);
}

static void op_BB(void) // LAS
{
	uint16_t addr = addr_abs_ind(cpu.Y);
	uint8_t res = read_mem(addr) & cpu.SP;
	cpu.A = res;
	cpu.X = res;
	cpu.SP = res;

	set_NZ_flags(cpu.A);
}

// LAX family

static void lax_exec(uint16_t addr)
{
	cpu.A = read_mem(addr);
	cpu.X = cpu.A;
	set_NZ_flags(cpu.A);
}

static void op_A7(void) // LAX zpg
{
	uint16_t addr = read_mem(cpu.PC++);
	lax_exec(addr);	
}

static void op_B7(void) // LAX zpg, Y
{
	uint16_t addr = (read_mem(cpu.PC++) + cpu.Y) & 0xFF;
	lax_exec(addr);
}

static void op_AF(void) // LAX abs
{
	uint16_t addr = addr_abs();
	lax_exec(addr);
}

static void op_BF(void) // LAX abs, Y
{
	uint16_t addr = addr_abs_ind(cpu.Y);
	lax_exec(addr);
}

static void op_A3(void) // LAX (ind, X)
{
	uint16_t addr = addr_indexed_indirect();
	lax_exec(addr);
}

static void op_B3(void) // LAX (ind), Y
{
	uint16_t addr = addr_indirect_indexed();
	lax_exec(addr);
}

static void op_AB(void) // LXA imm
{
	uint8_t operand = read_mem(cpu.PC++);
	uint8_t result = (cpu.A | 0xEE) & operand;
	cpu.A = result;
	cpu.X = result;
	set_NZ_flags(cpu.A);
}

// RLA family

static void rla_exec(uint16_t addr)
{
	uint8_t operand = read_mem(addr);
	uint8_t old_carry = cpu.C;
	cpu.C = (operand & 0x80) >> 7;
	uint8_t res = (operand << 1) | (old_carry);
	write_mem(addr, res);
	cpu.A = cpu.A & res;
	set_NZ_flags(cpu.A); 
}

static void op_27(void) // RLA zpg
{
	uint16_t addr = read_mem(cpu.PC++);
	rla_exec(addr);	
}

static void op_37(void) // RLA zpg, X
{
	uint16_t addr = (read_mem(cpu.PC++) + cpu.X) & 0xFF;
	rla_exec(addr);
}

static void op_2F(void) // RLA abs
{
	uint16_t addr = addr_abs();
	rla_exec(addr);
}

static void op_3F(void) // RLA abs, X
{
	uint16_t addr = addr_abs_ind_penless(cpu.X);
	rla_exec(addr);
}

static void op_3B(void) // RLA abs, Y
{
	uint16_t addr = addr_abs_ind_penless(cpu.Y);
	rla_exec(addr);
}

static void op_23(void) // RLA (ind, X)
{
	uint16_t addr = addr_indexed_indirect();
	rla_exec(addr);
}

static void op_33(void) // RLA (ind), Y
{
	uint16_t addr = addr_indirect_indexed_penless();
	rla_exec(addr);
}


// RRA family

static void rra_exec(uint16_t addr)
{
	uint8_t operand = read_mem(addr);
	uint8_t old_carry = cpu.C;
	cpu.C = operand & 0x1;
	uint8_t res = (operand >> 1) | (old_carry << 7);
	write_mem(addr, res);
	
	if(/*cpu.D == 0*/ 1)
	{
		uint16_t result = cpu.A + res + cpu.C;
		cpu.V = (~(cpu.A ^ res) & (cpu.A ^ result) & 0x80) >> 7; // If significant bits of 1-st and 2-nd operands are same (XOR gives us 0 and ~ gives os 1 baack) and 1-st operand significant bit is not the same as result's then we have overflow
		set_NZ_flags((uint8_t)(result & 0xFF));
		cpu.C = (result & 0x100) >> 8;
		cpu.A = result & 0xFF;
	}
	else
	{
		uint8_t res_l = (cpu.A & 0xF) + (res & 0xF) + cpu.C;
		if (res_l > 9) res_l += 6;
		uint8_t carry_l = res_l >> 4;
		res_l &= 0x0F;
		uint8_t res_h = (cpu.A >> 4) + (res >> 4) + carry_l;
		uint8_t carry_h = 0;
		if(res_h > 9)
		{
			res_h += 6;
			carry_h = 1;
		}
		res_h &= 0x0F;
		uint16_t bin_res = cpu.A + res + cpu.C;
		uint8_t old_A = cpu.A;
		cpu.A = res_l | (res_h << 4);
		cpu.Z = (bin_res == 0);
		cpu.N = (cpu.A & 0x80) != 0;
		cpu.V = ((~(old_A ^ res)) & (old_A ^ bin_res) & 0x80) ? 1 : 0; // For V flag we check binary result, not BCD
		cpu.C = carry_h || (res_h >= 10);
	}

}

static void op_67(void) // RRA zpg
{
	uint16_t addr = read_mem(cpu.PC++);
	rra_exec(addr);	
}

static void op_77(void) // RRA zpg, X
{
	uint16_t addr = (read_mem(cpu.PC++) + cpu.X) & 0xFF;
	rra_exec(addr);
}

static void op_6F(void) // RRA abs
{
	uint16_t addr = addr_abs();
	rra_exec(addr);
}

static void op_7F(void) // RRA abs, X
{
	uint16_t addr = addr_abs_ind_penless(cpu.X);
	rra_exec(addr);
}

static void op_7B(void) // RRA abs, Y
{
	uint16_t addr = addr_abs_ind_penless(cpu.Y);
	rra_exec(addr);
}

static void op_63(void) // RRA (ind, X)
{
	uint16_t addr = addr_indexed_indirect();
	rra_exec(addr);
}

static void op_73(void) // RRA (ind), Y
{
	uint16_t addr = addr_indirect_indexed_penless();
	rra_exec(addr);
}

// SURPRISE BUTT SAX

static void sax_exec(uint16_t addr)
{
	uint8_t result = cpu.A & cpu.X;
	write_mem(addr, result);
}

static void op_87(void) // SAX zpg
{
	uint16_t addr = read_mem(cpu.PC++);
	sax_exec(addr);
}

static void op_97(void) // SAX zpg, Y
{
	uint16_t addr = (read_mem(cpu.PC++) + cpu.Y) & 0xFF;
	sax_exec(addr);
}

static void op_8F(void) // SAX abs
{
	uint16_t addr = addr_abs();
	sax_exec(addr);
}

static void op_83(void) // SAX (ind, X)
{
	uint16_t addr = addr_indexed_indirect();
	sax_exec(addr);
}

// SBX, he hasn't got a family

static void op_CB(void)
{
	uint16_t result = (cpu.A & cpu.X) - read_mem(cpu.PC++);
	set_NZ_flags((uint8_t) (result & 0xFF));
	cpu.C = (result <= 0xFF);
	cpu.X = (uint8_t) (result & 0xFF);
}

void sha_exec(uint16_t addr, uint8_t hi_old)
{
	uint8_t hi_b = hi_old + 1;
	uint8_t result = cpu.A & cpu.X & hi_b;
	write_mem(addr, result); 
}

static void op_9F(void) // SHA abs, Y
{
	uint16_t addr = addr_abs();
	uint8_t hi_old = addr >> 8;
	uint16_t ind_addr = addr + cpu.Y;

	sha_exec(ind_addr, hi_old);
}

static void op_93(void) // SHA (ind), Y
{
	uint8_t pt_base = read_mem(cpu.PC++);
	uint8_t lower = read_mem(pt_base);
	uint8_t higher = read_mem((pt_base + 1) & 0xFF);
	uint16_t base = lower | (higher << 8);
	uint16_t addr_ret = base + cpu.Y;
	sha_exec(addr_ret, higher);
}

static void op_9E(void) // SHX abs, Y
{
	uint16_t addr = addr_abs();
	uint8_t hi_old = addr >> 8;
	uint16_t ind_addr = addr + cpu.Y;
	uint8_t hi_b = hi_old + 1;
	uint8_t result = cpu.X & hi_b;
	write_mem(ind_addr, result); 
}

static void op_9C(void) // SHY abs, X
{
	uint16_t addr = addr_abs();
	uint8_t hi_old = addr >> 8;
	uint16_t ind_addr = addr + cpu.X;

	uint8_t hi_b = hi_old + 1;
	uint8_t result = cpu.Y & hi_b;
	write_mem(ind_addr, result); 
}

// SLO family

static void slo_exec(uint16_t addr)
{
	uint8_t oper = read_mem(addr);
	cpu.C = oper >> 7;
	oper = oper << 1;
	write_mem(addr, oper);
	uint8_t res = cpu.A | oper;
	set_NZ_flags(res);
	cpu.A = res;
}

static void op_07(void) // SLO zpg
{
	uint16_t addr = read_mem(cpu.PC++);
	slo_exec(addr);	
}

static void op_17(void) // SLO zpg, X
{
	uint16_t addr = (read_mem(cpu.PC++) + cpu.X) & 0xFF;
	slo_exec(addr);
}

static void op_0F(void) // SLO abs
{
	uint16_t addr = addr_abs();
	slo_exec(addr);
}

static void op_1F(void) // SLO abs, X
{
	uint16_t addr = addr_abs_ind_penless(cpu.X);
	slo_exec(addr);
}

static void op_1B(void) // SLO abs, Y
{
	uint16_t addr = addr_abs_ind_penless(cpu.Y);
	slo_exec(addr);
}

static void op_03(void) // SLO (ind, X)
{
	uint16_t addr = addr_indexed_indirect();
	slo_exec(addr);
}

static void op_13(void) // SLO (ind), Y
{
	uint16_t addr = addr_indirect_indexed_penless();
	slo_exec(addr);
}


// SRE family

static void sre_exec(uint16_t addr)
{
	uint8_t oper = read_mem(addr);
	cpu.C = oper & 0x01;
	oper = oper >> 1;
	write_mem(addr, oper);
	uint8_t res = cpu.A ^ oper;
	set_NZ_flags(res);
	cpu.A = res;
}

static void op_47(void) // SRE zpg
{
	uint16_t addr = read_mem(cpu.PC++);
	sre_exec(addr);	
}

static void op_57(void) // SRE zpg, X
{
	uint16_t addr = (read_mem(cpu.PC++) + cpu.X) & 0xFF;
	sre_exec(addr);
}

static void op_4F(void) // SRE abs
{
	uint16_t addr = addr_abs();
	sre_exec(addr);
}

static void op_5F(void) // SRE abs, X
{
	uint16_t addr = addr_abs_ind_penless(cpu.X);
	sre_exec(addr);
}

static void op_5B(void) // SRE abs, Y
{
	uint16_t addr = addr_abs_ind_penless(cpu.Y);
	sre_exec(addr);
}

static void op_43(void) // SRE (ind, X)
{
	uint16_t addr = addr_indexed_indirect();
	sre_exec(addr);
}

static void op_53(void) // SRE (ind), Y
{
	uint16_t addr = addr_indirect_indexed_penless();
	sre_exec(addr);
}

static void op_9B(void) // TAS abs, Y
{
	uint16_t addr = addr_abs();
	uint8_t hi_old = addr >> 8;
	uint16_t ind_addr = addr + cpu.Y;
	uint8_t hi_new = ind_addr >> 8;
	if(hi_old ^ hi_new)
		cpu.cycles += 1;
	hi_old++;
	cpu.SP = cpu.A & cpu.X;
	uint8_t result = cpu.A & cpu.X & hi_old;
	write_mem(ind_addr, result);
}

static void op_EB(void) // USBC imm
{
	uint16_t addr = cpu.PC++;
	sbc_exec(addr);
}

void init_illeg(void)
{
	op_hand[0x0B] = op_0B;
	op_hand[0x23] = op_23;
	op_hand[0x27] = op_27;
	op_hand[0x2F] = op_2F;
	op_hand[0x33] = op_33;
	op_hand[0x37] = op_37;
	op_hand[0x3B] = op_3B;
	op_hand[0x3F] = op_3F;
	op_hand[0x4B] = op_4B;
	op_hand[0x63] = op_63;
	op_hand[0x67] = op_67;
	op_hand[0x6B] = op_6B;
	op_hand[0x6F] = op_6F;
	op_hand[0x73] = op_73;
	op_hand[0x77] = op_77;
	op_hand[0x7B] = op_7B;
	op_hand[0x7F] = op_7F;
	op_hand[0x8B] = op_8B;
	op_hand[0xA3] = op_A3;
	op_hand[0xA7] = op_A7;
	op_hand[0xAB] = op_AB;
	op_hand[0xAF] = op_AF;
	op_hand[0xB3] = op_B3;
	op_hand[0xB7] = op_B7;
	op_hand[0xBB] = op_BB;
	op_hand[0xBF] = op_BF;
	op_hand[0xC3] = op_C3;
	op_hand[0xC7] = op_C7;
	op_hand[0xCF] = op_CF;
	op_hand[0xD3] = op_D3;
	op_hand[0xD7] = op_D7;
	op_hand[0xDB] = op_DB;
	op_hand[0xDF] = op_DF;
	op_hand[0xE3] = op_E3;
	op_hand[0xE7] = op_E7;
	op_hand[0xEF] = op_EF;
	op_hand[0xF3] = op_F3;
	op_hand[0xF7] = op_F7;
	op_hand[0xFB] = op_FB;
	op_hand[0xFF] = op_FF;
	op_hand[0x02] = op_JAM;
	op_hand[0x12] = op_JAM;
	op_hand[0x22] = op_JAM;
	op_hand[0x32] = op_JAM;
	op_hand[0x42] = op_JAM;
	op_hand[0x52] = op_JAM;
	op_hand[0x62] = op_JAM;
	op_hand[0x72] = op_JAM;
	op_hand[0x92] = op_JAM;
	op_hand[0xB2] = op_JAM;
	op_hand[0xD2] = op_JAM;
	op_hand[0xF2] = op_JAM;
	op_hand[0x1A] = op_1A;
	op_hand[0x3A] = op_1A;
	op_hand[0x5A] = op_1A;
	op_hand[0x7A] = op_1A;
	op_hand[0xDA] = op_1A;
	op_hand[0xFA] = op_1A;
	op_hand[0x80] = op_80;
	op_hand[0x82] = op_80;
	op_hand[0x89] = op_80;
	op_hand[0xC2] = op_80;
	op_hand[0xE2] = op_80;
	op_hand[0x04] = op_04;
	op_hand[0x44] = op_04;
	op_hand[0x64] = op_04;
	op_hand[0x14] = op_14;
	op_hand[0x34] = op_14;
	op_hand[0x54] = op_14;
	op_hand[0x74] = op_14;
	op_hand[0xD4] = op_14;
	op_hand[0xF4] = op_14;
	op_hand[0x1C] = op_1C;
	op_hand[0x3C] = op_1C;
	op_hand[0x5C] = op_1C;
	op_hand[0x7C] = op_1C;
	op_hand[0xDC] = op_1C;
	op_hand[0xFC] = op_1C;
	op_hand[0x0C] = op_0C;
	op_hand[0x83] = op_83;
	op_hand[0x87] = op_87;
	op_hand[0x8F] = op_8F;
	op_hand[0x93] = op_93;
	op_hand[0x97] = op_97;
	op_hand[0x9F] = op_9F;
	op_hand[0xCB] = op_CB;
	op_hand[0x03] = op_03;
	op_hand[0x07] = op_07;
	op_hand[0x0F] = op_0F;
	op_hand[0x13] = op_13;
	op_hand[0x17] = op_17;
	op_hand[0x1B] = op_1B;
	op_hand[0x1F] = op_1F;
	op_hand[0x43] = op_43;
	op_hand[0x47] = op_47;
	op_hand[0x4F] = op_4F;
	op_hand[0x53] = op_53;
	op_hand[0x57] = op_57;
	op_hand[0x5B] = op_5B;
	op_hand[0x5F] = op_5F;
	op_hand[0x9B] = op_9B;
	op_hand[0x9C] = op_9C;
	op_hand[0x9E] = op_9E;
	op_hand[0xEB] = op_EB;
	op_hand[0x2B] = op_0B;
}