CC := gcc
TARGET := emu

CFLAGS := -std=c99 -Wall 
LDFLAGS :=  -lraylib -lm 

all: $(TARGET)

$(TARGET): main_1.o 6502cpu.o opcodes.o opcodes_illegal.o socalledppu.o memory.o
	$(CC) $^ -o $@ $(LDFLAGS)
	@echo [SUCCESS] $(TARGET) built!

main_1.o: main_1.c
	$(CC) $(CFLAGS) -c $< -o $@

6502cpu.o: 6502cpu.c 6502cpu.h
	$(CC) $(CFLAGS) -c $< -o $@

opcodes.o: opcodes.c 
	$(CC) $(CFLAGS) -c $< -o $@

opcodes_illegal.o: opcodes_illegal.c
	$(CC) $(CFLAGS) -c $< -o $@

socalledppu.o: socalledppu.c
	$(CC) $(CFLAGS) -c $< -o $@

memory.o: memory.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf /Q $(TARGET) *.o
