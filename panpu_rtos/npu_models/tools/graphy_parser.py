import json
import re
import sys
import os

# 1. 检查是否传入了足够的文件名参数
if len(sys.argv) < 2:
    print("用法: python script.py <输入文件名>")
    sys.exit(1)

# 2. 从外部输入（命令行参数）读取文件名
FILE_NAME = sys.argv[1]

# 3. 生成输出文件名：去掉原有的后缀，加上 .c
# os.path.splitext 会将 "model_info_0211.txt" 拆分为 ("model_info_0211", ".txt")
base_name, ext = os.path.splitext(FILE_NAME)
C_OUTPUT_FILE = base_name + ".c"

def json_to_c_initializer(data_list):
    """
    将解析后的JSON数据列表转换为 C 语言结构体初始化代码（最终修正版，使用 u32）。
    """
    c_initializers = []
    
    for op_data in data_list:
        if not op_data:
            continue

        # 提取 output_size 的值
        [output_size_val] = op_data.get("output_size")

        # 提取 con_address_op 的值，如果为 null 则设为 0
        con_address_op_val = op_data.get("con_address_op")
        if con_address_op_val is None:
            con_address_op_val = -1
        else:
            con_address_op_val = con_address_op_val[0]   
        # --- 数组初始化处理 ---
        pre_op_str = "{" + ", ".join(map(str, op_data.get("pre_op", []))) + "}"
        next_op_str = "{" + ", ".join(map(str, op_data.get("next_op", []))) + "}"
        
        # C 结构体初始化模板 (所有数值字段都使用 U 后缀，以强调无符号)
        c_init = f"""
// 算子 ID: {op_data['op_id']}
OperatorDescriptor OP_{op_data['op_id']} = {{
    .output_size = {output_size_val}U,
    .con_address_op = {con_address_op_val}U, 
    .op_name = "{op_data['op_name']}",
    .op_id = {op_data['op_id']}U,
    .pre_op = {pre_op_str},
    .pre_op_len = {len(op_data.get("pre_op", []))},
    .next_op = {next_op_str},
    .next_op_len = {len(op_data.get("next_op", []))},
    .if_input = {'true' if op_data['if_input'] else 'false'},
    .if_output = {'true' if op_data['if_output'] else 'false'},
    .idma_pos = {op_data['idma_pos']}U,
    .hex_instr_size = {op_data['hex_instr_size']}U,
    .hex_weight_size = {op_data['hex_weight_size']}U,
    .hex_fmap_size = {op_data['hex_fmap_size']}U,
    .group = {op_data['idma_groups']}U
}};
"""
        c_initializers.append(c_init.strip())
        
    return c_initializers

def parse_txt_file(file_name):
    # 此函数与之前版本相同
    all_op_data = []
    try:
        with open(file_name, 'r', encoding='utf-8') as f:
            for line in f:
                clean_line = re.sub(r'\\s*', '', line).strip()
                if clean_line:
                    try:
                        data = json.loads(clean_line)
                        all_op_data.extend(data)
                    except json.JSONDecodeError:
                        pass
    except FileNotFoundError:
        print(f"错误：文件未找到: {file_name}")
        
    return all_op_data

# --- 主执行逻辑 ---
parsed_data = parse_txt_file(FILE_NAME)
if parsed_data:
    c_inits = json_to_c_initializer(parsed_data)
    
    # 将生成的 C 代码写入文件
    with open(C_OUTPUT_FILE, 'w') as out_f:
        out_f.write("// *** 此文件由 Python 脚本自动生成，请勿手动修改 ***\n\n")
        out_f.write('#include "operator_descriptor.h" // 假设此头文件包含 u32 定义\n\n')
        
        for init in c_inits:
            out_f.write(init)
            out_f.write('\n\n')

        out_f.write("\n// --- 所有算子的描述符数组 ---\n")
        array_init = "OperatorDescriptor* all_operators[] = {\n"
        for op_data in parsed_data:
            array_init += f"    &OP_{op_data['op_id']},\n"
        array_init += "};\n"
        array_init += f"const int NUM_OPERATORS = {len(parsed_data)};\n"
        out_f.write(array_init)

    print(f"\n✅ 成功解析 {len(parsed_data)} 个算子描述符，并生成最终修正的 C 语言代码到文件：{C_OUTPUT_FILE}")
    