/* Mil-emu6502 */

#include <raylib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "6502cpu.h"
#include "memory.h"
#include "opcodes.h"
#include "socalledppu.h"
#include "opcodes_illegal.h"









const int w_size = 640;
const int cell_size = 20;




void DrawDebug(void)
{
	char buf[256];
	sprintf(buf, "A: 0x%x", cpu.A);
	DrawText(buf, 0, 0, 20, WHITE);
	memset(buf, 0, 256);
	sprintf(buf, "X: 0x%x", cpu.X);
	DrawText(buf, 0, 20, 20, WHITE);
	memset(buf, 0, 256);
	sprintf(buf, "Y: 0x%x", cpu.Y);
	DrawText(buf, 0, 40, 20, WHITE);
	memset(buf, 0, 256);
	sprintf(buf, "PC: 0x%x", cpu.PC);
	DrawText(buf, 0, 60, 20, WHITE);
	memset(buf, 0, 256);
	sprintf(buf, "F: 0x%x", cpu.flags);
	DrawText(buf, 0, 80, 20, WHITE);
	memset(buf, 0, 256);
	DrawFPS(100, 0);
}

void inp_ch(void)
{
	// if(IsKeyPressed(KEY_W))
	// {
		// memory[0xFF] = 0x77;
	// }
	// if(IsKeyPressed(KEY_A))
	// {
		// memory[0xFF] = 0x61;
	// }
	// if(IsKeyPressed(KEY_S))
	// {
		// memory[0xFF] = 0x73;
	// }
	// if(IsKeyPressed(KEY_D))
	// {
		// memory[0xFF] = 0x64;
	// }
	memory[0xFF] = GetKeyPressed() + 0x20;
}

int main(int argc, char** argv)
{
	if(argc < 2)
	{
		fprintf(stderr, "Too few arguments\n");
		return -1;
	}
	op_hand_init();
	init_illeg();
	init_mem();
	init_cpu();
	load_bin(argv[1]);
	/*for (int i = 0; i < 15; i++) {
		printf("%02X ", memory[0x0600 + i]);
	}*/
	InitWindow(w_size, w_size, "6502-mil-emu");
	SetTargetFPS(60);
	RenderTexture2D text = LoadRenderTexture(32, 32);
	FILE* log = fopen("nestest.log", "w");
	while (!WindowShouldClose())
	{
		// inp_ch();
		if(IsKeyPressed(KEY_F5))
		{
			trigger_reset();
		}
		while(cpu.cycles < 29780)
		{
			exec_opcode(log);
			if(!PPU.was_triggered && PPU.is_ready)
			{
				// printf("X: %02X\n", cpu.X);
				DrawScreen(&text);
				// PPU.was_triggered = true;
			}
			
			if(cpu.triggered_brk == 1)
				break;
		}
		if(cpu.triggered_brk == 1)
			break;
		cpu.cycles = 0;
		PPU.was_triggered = false;

		BeginDrawing();
			ClearBackground(BLACK);
			DrawTexturePro(text.texture, (Rectangle){0, 0, 32, 32}, (Rectangle){0, 0, w_size, w_size}, (Vector2){0, 0}, 0.0f, WHITE);
			DrawDebug();
		EndDrawing();
	}
	FILE* memory_dump = fopen("DUMP.bin", "wb");
	fwrite(memory, 1, 0x10000, memory_dump);
	fclose(memory_dump);
	fclose(log);
	CloseWindow();
	return 0;
}