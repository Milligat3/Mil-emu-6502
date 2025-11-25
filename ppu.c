// ppu.c

#include <stdint.h>

/*
PPUCTRL 	$2000 	VPHB SINN 	W 	NMI enable (V), PPU master/slave (P), sprite height (H), background tile select (B), sprite tile select (S), increment mode (I), nametable select / X and Y scroll bit 8 (NN)
PPUMASK 	$2001 	BGRs bMmG 	W 	color emphasis (BGR), sprite enable (s), background enable (b), sprite left column enable (M), background left column enable (m), greyscale (G)
PPUSTATUS 	$2002 	VSO- ---- 	R 	vblank (V), sprite 0 hit (S), sprite overflow (O); read resets write pair for $2005/$2006
OAMADDR 	$2003 	AAAA AAAA 	W 	OAM read/write address
OAMDATA 	$2004 	DDDD DDDD 	RW 	OAM data read/write
PPUSCROLL 	$2005 	XXXX XXXX YYYY YYYY 	Wx2 	X and Y scroll bits 7-0 (two writes: X scroll, then Y scroll)
PPUADDR 	$2006 	..AA AAAA AAAA AAAA 	Wx2 	VRAM address (two writes: most significant byte, then least significant byte)
PPUDATA 	$2007 	DDDD DDDD 	RW 	VRAM data read/write
*/

typedef struct
{
	union
	{
		uint8_t raw;
		struct
		{
			uint8_t XYSCR : 2;
			uint8_t I : 1;
			uint8_t S : 1;
			uint8_t B : 1;
			uint8_t H : 1;
			uint8_t P : 1;
			uint8_t V : 1;
		};
	}PPUCTRL;
	union
	{
		uint8_t raw;
		struct
		{
			uint8_t greyscale : 1;
			uint8_t bgrLeftCol : 1;
			uint8_t sprLeftCol : 1;
			uint8_t bgrEnab : 1;
			uint8_t sprEnab : 1;
			uint8_t red : 1;
			uint8_t green : 1;
			uint8_t blue : 1;
		};
	}PPUMASK;
	union
	{
		uint8_t raw;
		struct
		{
			uint8_t unused : 5;
			uint8_t overflow : 1;
			uint8_t spr_zero_hit : 1;
			uint8_t vblank : 1;
		};
	}PPUSTATUS;
	uint8_t OAMADDR; 
	uint8_t OAMDATA; 
	uint8_t PPUSCROLL; 
	uint8_t PPUADDR; 
	uint8_t PPUDATA;	
}ppu;

typedef struct
{
	uint8_t y;
	union
	{
		uint8_t raw;
		struct
		{
			uint8_t bank : 1;
			uint8_t index : 7;
		};
	}tile_ind;
	union
	{
		uint8_t raw;
		struct
		{
			uint8_t palette : 2;
			uint8_t unimpl_1 : 1;
			uint8_t unimpl_2 : 1;
			uint8_t unimpl_3 : 1;
			uint8_t priotity : 1;
			uint8_t flip_horiz : 1;
			uint8_t flip_verti : 1;
		};
	}attr;
	uint8_t x;
}Sprite;

ppu PPU = {0};

Sprite oam[64];

uint8_t vram[10000];

void ppu_write(uint16_t addr, uint8_t value)
{
	switch(addr & 7)
	{
		case 0:
			PPU.PPUCTRL.raw	= value; 
			break;
		case 1:
			PPU.PPUMASK.raw = value;
			break;
		case 2:
			break;
		case 3:
			PPU.OAMADDR = value;
			break;
		case 4:
			PPU.OAMDATA = value;
			break;
		case 5:
			break;
		case 6:
			break;
		case 7:
			break;
	}
}

uint8_t ppu_read(uint16_t addr)
{
	switch(addr & 7)
	{
		case 0:

			break;
		case 1:
			break;
		case 2:
			break;
		case 3:
			break;
		case 4:
			break;
		case 5:
			break;
		case 6:
			break;
		case 7:
			break;
	}
}