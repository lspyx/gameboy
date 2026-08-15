import json
import sys

def generate_opcodes(json_path, output_path):
    with open(json_path, 'r') as f:
        data = json.load(f)

    with open(output_path, 'w') as out:
        out.write('#include "instruction.h"\n\n')

        categories = {
            "unprefixed": ("instructions", "instructions_info"),
            "cbprefixed": ("prefix_instructions", "prefix_instructions_info")
        }

        for key, (array_name, info_array_name) in categories.items():
            if key not in data:
                continue

            opcodes = data[key]

            out.write(f'instruction_t {array_name}[256] = {{\n')
            for i in range(256):
                hex_key = f"0x{i:02X}"

                if hex_key in opcodes:
                    op_data = opcodes[hex_key]
                    mnemonic = op_data["mnemonic"].lower()

                    if "illegal" in mnemonic:
                        handler_name = "illegal_handler"
                    else:
                        handler_name = f"{mnemonic}_handler"

                    bytes_len = op_data.get("bytes", 1)
                    cycles_arr = op_data.get("cycles", [0])
                    cycles = cycles_arr[0]
                    conditional_cycles = cycles_arr[1] if len(cycles_arr) > 1 else cycles

                    out.write(f'    [{hex_key}] = {{ .handler = {handler_name}, .bytes = {bytes_len}, .cycles = {cycles}, .conditional_cycles = {conditional_cycles} }},\n')
                else:
                    out.write(f'    [{hex_key}] = {{ .handler = illegal_handler, .bytes = 1, .cycles = 0, .conditional_cycles = 0 }},\n')
            out.write('};\n\n')

            out.write(f'instruction_info_t {info_array_name}[256] = {{\n')
            for i in range(256):
                hex_key = f"0x{i:02X}"

                if hex_key in opcodes:
                    mnemonic_upper = opcodes[hex_key]["mnemonic"]
                    out.write(f'    [{hex_key}] = {{ .mnemonic = "{mnemonic_upper}", .opcode = {hex_key} }},\n')
                else:
                    out.write(f'    [{hex_key}] = {{ .mnemonic = "ILLEGAL", .opcode = {hex_key} }},\n')
            out.write('};\n\n')

if __name__ == '__main__':
    if len(sys.argv) < 2:
        print('Please provide the input json file (gb_opcodes.json)')
        exit()
    generate_opcodes(sys.argv[1], 'instruction.c')
