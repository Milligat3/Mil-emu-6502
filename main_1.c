/* Mil-emu6502 */

#include <raylib.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MEM_SIZE 0x10000
#define PROG_START 0x8000
#define VID_MEM 0x200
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

typedef struct
{
	bool is_ready;
	bool was_triggered;
	Color pixels[32*32];
}So_called_PPU;


uint8_t prg_rom[4][0x4000];
uint8_t prg_bank_select = 0;

uint8_t memory[MEM_SIZE];
CPU cpu;
So_called_PPU PPU = {0};

Color col_table[16] = {BLACK, WHITE, RED, (Color){0, 255, 255, 255}, PURPLE, GREEN, BLUE, YELLOW, 
						ORANGE, BROWN, (Color){255, 120, 120, 255}, (Color){100, 100, 100, 255}, GRAY, (Color){120, 255, 120, 255}, (Color){120, 120, 255, 255}, (Color){200, 200, 200, 255}};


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

#include "opcodesNesTest.c"
#include "il_opc.c"
void init_mem(void)
{
	// memset(memory, 0, MEM_SIZE);
	write_mem(0xFFFA, 0x00);
	write_mem(0xFFFB, 0x80);
	write_mem(0xFFFC, 0x00);
	write_mem(0xFFFD, 0x80);
	write_mem(0xFFFE, 0x00);
	write_mem(0xFFFF, 0x80);
}


int load_bin(char* filename)
{
	FILE* binary = fopen(filename, "rb");
	fseek(binary, 0, SEEK_END);
	long f_size = ftell(binary);
	fseek(binary, 0, SEEK_SET);
	
	// if(f_size + PROG_START > 0xC000)
	// {
	// 	fprintf(stderr, "File is too big.\n");
	// 	fclose(binary);
	// 	exit(1);
	// }
	// size_t read = fread(&memory[PROG_START], 1, f_size, binary);
	// if(read != f_size)
	// {
	// 	fprintf(stderr, "Read error: expected %ld bytes, got %zu\n", f_size, read);
	// 	fclose(binary);
	// 	return 0;
	// }
	for(int i = 0; i < 4; i++)
	{
		fread(prg_rom[i], 1, 0x4000, binary);
	}
	// fread(memory + 0x801, 1, f_size, binary);
	fclose(binary);
	printf("Loaded %ld bytes at $%04X\n", f_size, PROG_START);
	return 1;
}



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

const int w_size = 640;
const int cell_size = 20;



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