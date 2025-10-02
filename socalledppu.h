#pragma once
#include <stdbool.h>
#include <raylib.h>

#define VID_MEM 0x200

typedef struct
{
	bool is_ready;
	bool was_triggered;
	Color pixels[32*32];
}So_called_PPU;


extern So_called_PPU PPU;

void DrawScreen(RenderTexture2D *text);