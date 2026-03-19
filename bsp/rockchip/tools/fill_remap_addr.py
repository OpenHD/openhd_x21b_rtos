#!/usr/bin/env python3
import os
import re
import argparse
import struct

def parse_arguments():
    """解析命令行参数"""
    parser = argparse.ArgumentParser(
        description='Process map and bin files to update remap base address',
        epilog='Example: python remap_updater.py --map firmware.map --its firmware.its'
    )
    parser.add_argument('--map', required=True, help='Input map file path')
    parser.add_argument('--its', required=True, help='Input ITS file path')
    return parser.parse_args()

def extract_remap_address(map_path, symbol_name="__code_base_addr"):
    """从map文件中提取映射表地址"""
    pattern = re.compile(
        r'^\s*(0x[0-9a-fA-F]+)\s+' + re.escape(symbol_name) + r' = \.$'
    )

    try:
        with open(map_path, 'r') as f:
            for line in f:
                match = pattern.match(line)
                if match:
                    return int(match.group(1), 16)
        raise ValueError(f"Symbol '{symbol_name}' not found in map file")
    except FileNotFoundError:
        raise FileNotFoundError(f"Map file not found: {map_path}")

def get_bin_path(map_path):
    """根据map路径生成bin文件路径"""
    if map_path.endswith('.map'):
        return map_path[:-4] + '.bin'
    raise ValueError("Map file must have .map extension")

def validate_and_update_bin(bin_path, offset, new_value):
    """验证并更新bin文件中的魔数"""
    MAGIC_VALUE = 0x55aaaa55
    MAGIC_SIZE = 4  # 4字节

    try:
        # 读取并验证当前值
        with open(bin_path, 'r+b') as f:
            f.seek(offset)
            current_data = f.read(MAGIC_SIZE)

            if len(current_data) < MAGIC_SIZE:
                raise ValueError(f"Offset 0x{offset:X} is beyond file size")

            current_value = struct.unpack('<I', current_data)[0]
            if current_value != MAGIC_VALUE:
                raise ValueError(
                    f"Magic value mismatch at 0x{offset:X}: "
                    f"Expected 0x{MAGIC_VALUE:X}, found 0x{current_value:X}"
                )

            # 更新为新值
            f.seek(offset)
            f.write(struct.pack('<I', new_value))
            return True

    except FileNotFoundError:
        raise FileNotFoundError(f"Bin file not found: {bin_path}")

def extract_load_address(its_path, keyword="load"):
    """从ITS文件中提取指定关键字的地址"""
    # 动态构建正则表达式，使用re.escape确保关键字安全
    pattern = re.compile(
        r'\b' + re.escape(keyword) + r'\s*=\s*<([^>]+)>;'
    )

    try:
        with open(its_path, 'r') as f:
            for line in f:
                match = pattern.search(line)
                if match:
                    address_str = match.group(1).strip()
                    if address_str.startswith('0x'):
                        return int(address_str, 16)
                    return int(address_str)  # 处理十进制格式
        raise ValueError(f"'{keyword}' address not found in ITS file")
    except FileNotFoundError:
        raise FileNotFoundError(f"ITS file not found: {its_path}")

def main():
    try:
        args = parse_arguments()

        # 步骤1: 从map文件提取remap地址
        code_remap_offset = extract_remap_address(args.map, "__code_base_addr")
        sram_remap_offset = extract_remap_address(args.map, "__sram_base_addr")
        print(f"✅ Found code_remap_addr at offset: 0x{code_remap_offset:X}")
        print(f"✅ Found sram_remap_addr at offset: 0x{sram_remap_offset:X}")

        # 步骤2: 生成bin文件路径
        bin_path = get_bin_path(args.map)
        print(f"📦 Using bin file: {bin_path}")

        # 步骤3: 从ITS文件提取load地址
        load_address = extract_load_address(args.its, "load")
        sram_address = extract_load_address(args.its, "mcu_sram")
        print(f"🔧 Found load address: 0x{load_address:X}")
        print(f"🔧 Found sram address: 0x{sram_address:X}")

        # 步骤4: 验证并更新bin文件
        success = True
        if validate_and_update_bin(bin_path, code_remap_offset, load_address):
            print(f"🔄 Successfully updated bin file at offset 0x{code_remap_offset:X} with new value 0x{load_address:X}")
        else:
            success = False

        if validate_and_update_bin(bin_path, sram_remap_offset, sram_address):
            print(f"🔄 Successfully updated bin file at offset 0x{sram_remap_offset:X} with new value 0x{sram_address:X}")
        else:
            success = False

        if success:
            print("✅ Operation completed successfully")

    except Exception as e:
        print(f"❌ Error: {str(e)}")
        exit(1)

if __name__ == "__main__":
    main()
