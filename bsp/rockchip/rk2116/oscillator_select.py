#!/usr/bin/env python3

import sys
import os
import argparse

def modify_bin_file(file_path: str, offset: int, new_data: bytes):
    """
    修改二进制文件中指定位置的值（安全处理外部输入）
    :param file_path: 文件路径
    :param offset: 要修改的位置偏移量（字节）
    :param new_data: 新字节数据
    """
    try:
        # 验证文件存在性
        if not os.path.exists(file_path):
            raise FileNotFoundError(f"文件不存在: {file_path}")

        # 验证偏移量范围
        file_size = os.path.getsize(file_path)
        if offset < 0:
            raise ValueError("偏移量不能为负数")
        if offset > file_size:
            raise ValueError(f"偏移量超出文件大小({file_size}字节)")

        # 执行修改
        with open(file_path, 'r+b') as file:
            file.seek(offset)
            file.write(new_data)

        print(f"成功修改 {os.path.basename(file_path)} 位置 0x{offset:X} 的值 → {new_data.hex(' ').upper()}")
        return True

    except Exception as e:
        print(f"修改失败: {e}", file=sys.stderr)
        return False

def parse_hex_input(hex_str: str) -> bytes:
    """将十六进制字符串转换为字节序列"""
    hex_str = hex_str.strip().replace(" ", "").replace("0x", "")

    # 验证是否为有效十六进制
    if not all(c in "0123456789ABCDEFabcdef" for c in hex_str):
        raise ValueError("无效的十六进制数据")

    # 处理奇数长度（自动补前导0）
    if len(hex_str) % 2 != 0:
        hex_str = '0' + hex_str

    try:
        return bytes.fromhex(hex_str)
    except ValueError:
        raise ValueError("十六进制数据格式错误")

def main():
    """命令行接口主函数"""
    parser = argparse.ArgumentParser(
        description='修改二进制文件指定位置的字节数据',
        formatter_class=argparse.RawTextHelpFormatter
    )
    parser.add_argument('file', help='二进制文件路径')
    parser.add_argument('offset', type=str, help='修改位置偏移量（十进制或0x开头的十六进制）')
    parser.add_argument('data', type=str, help='新字节数据（十六进制，例如: "A0" 或 "1A 2B 3C"）')
    parser.add_argument('-b', '--backup', action='store_true', help='修改前创建备份文件')

    args = parser.parse_args()

    try:
        # 解析偏移量（支持十进制和十六进制）
        offset_input = args.offset.lower()
        if offset_input.startswith('0x'):
            offset_val = int(offset_input[2:], 16)
        else:
            offset_val = int(args.offset)

        # 解析十六进制数据
        byte_data = parse_hex_input(args.data)

        # 创建备份（可选）
        if args.backup:
            backup_path = args.file + '.bak'
            os.makedirs(os.path.dirname(backup_path), exist_ok=True)
            with open(args.file, 'rb') as src, open(backup_path, 'wb') as dst:
                dst.write(src.read())
            print(f"已创建备份: {backup_path}")

        # 执行修改
        modify_bin_file(args.file, offset_val, byte_data)

    except ValueError as ve:
        print(f"输入错误: {ve}", file=sys.stderr)
        sys.exit(1)
    except Exception as e:
        print(f"发生错误: {e}", file=sys.stderr)
        sys.exit(1)

if __name__ == '__main__':
    main()
