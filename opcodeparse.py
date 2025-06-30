# opcode table former


opcodes_f_list = []
opcodes_table_list = []
with open('opcodes.c', 'r') as f:
    for index, line in enumerate(f):
        if line.find("void op_") == 0 and (line[8] != 'u' and line[8] != 'h'):
            opcodes_f_list.append(line[8:10])
        if index > 378 and line.find("op_hand") == 1:
            opcodes_table_list.append(line[20:22])
opcodes_f_list = sorted(opcodes_f_list)
opcodes_table_list = sorted(opcodes_table_list)

print(opcodes_f_list)
print(opcodes_table_list)


count_all = 0
for item in opcodes_f_list:
    count = 0
    for op in opcodes_table_list:
        if item == op:
            count += 1
    if count == 0:
        print(f'    op_hand[0x{item}] = op_{item};')

print("Amount of opcodes", len(opcodes_f_list),"/156")
