#include "socalledppu.h"
#include "memory.h"

So_called_PPU PPU = {0};


Color col_table[16] = {BLACK, WHITE, RED, (Color){0, 255, 255, 255}, PURPLE, GREEN, BLUE, YELLOW, 
						ORANGE, BROWN, (Color){255, 120, 120, 255}, (Color){100, 100, 100, 255}, GRAY, (Color){120, 255, 120, 255}, (Color){120, 120, 255, 255}, (Color){200, 200, 200, 255}};



void DrawScreen(RenderTexture2D *text)
{
	// printf("Updating\n");
	
	for(int y = 0; y < 32; y++)
	{
		for(int x = 0; x < 32; x++)
		{
			PPU.pixels[y*32 + x] = col_table[read_mem(VID_MEM + y*32 + x) & 0xF];
			// PPU.pixels[y*32 + x] = (Color){.r = read_mem(VID_MEM + y*32 + x), .b = read_mem(VID_MEM + y*32 + x), .a = 255};
		}	
	}
	UpdateTexture(text->texture, PPU.pixels);
	PPU.is_ready = false;

}
