#!/usr/bin/env python3
"""
将二进制文件转换为C数组
用法: ./bin2c.py input.bin output.c array_name
"""
import sys

def bin2c(input_file, output_file, array_name):
    with open(input_file, 'rb') as f:
        data = f.read()
    
    with open(output_file, 'w') as f:
        f.write(f'// Auto-generated from {input_file}\n')
        f.write(f'unsigned char {array_name}[] = {{\n')
        
        for i, byte in enumerate(data):
            if i % 12 == 0:
                f.write('  ')
            f.write(f'0x{byte:02x}, ')
            if i % 12 == 11:
                f.write('\n')
        
        if len(data) % 12 != 0:
            f.write('\n')
        
        f.write('};\n')
        f.write(f'unsigned int {array_name}_len = {len(data)};\n')

if __name__ == '__main__':
    if len(sys.argv) != 4:
        print(f'Usage: {sys.argv[0]} input.bin output.c array_name')
        sys.exit(1)
    
    bin2c(sys.argv[1], sys.argv[2], sys.argv[3])
    print(f'Generated {sys.argv[2]} from {sys.argv[1]}')
