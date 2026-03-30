#!/usr/bin/env python3
"""Generate RTOS model bundle sources from model_info.txt and hex text."""

from __future__ import annotations

import argparse
import json
import pathlib
import re
from typing import Iterable


def sanitize_symbol(name: str) -> str:
    value = re.sub(r"[^0-9A-Za-z_]+", "_", name.strip())
    value = re.sub(r"_+", "_", value).strip("_")
    if not value:
        value = "model"
    if value[0].isdigit():
        value = f"m_{value}"
    return value.lower()


def normalize_con_address_op(value) -> str:
    if value is None:
        return "UINT32_MAX"
    if isinstance(value, list) and value:
        return f"{int(value[0])}U"
    return f"{int(value)}U"


def format_u32_array(values: Iterable[int], width: int) -> str:
    data = list(values)[:width]
    data.extend([0] * (width - len(data)))
    return ", ".join(f"{int(item)}U" for item in data)


def emit_descriptor_source(bundle_name: str, operators: list[dict]) -> str:
    symbol = sanitize_symbol(bundle_name)
    lines = [
        '#include "npu_model_bundle.h"',
        "",
        f'extern const uint8_t g_{symbol}_image[];',
        f'extern const size_t g_{symbol}_image_size;',
        "",
        f"static const OperatorDescriptor g_{symbol}_ops[] = {{",
    ]

    for op in operators:
        lines.extend(
            [
                "    {",
                f'        .output_size = {int(op["output_size"][0] if isinstance(op["output_size"], list) else op["output_size"])}U,',
                f"        .con_address_op = {normalize_con_address_op(op.get('con_address_op'))},",
                f'        .op_name = "{op["op_name"]}",',
                f'        .op_id = {int(op["op_id"])}U,',
                f"        .pre_op = {{{format_u32_array(op.get('pre_op', []), 8)}}},",
                f"        .pre_op_len = {len(op.get('pre_op', []))},",
                f"        .next_op = {{{format_u32_array(op.get('next_op', []), 8)}}},",
                f"        .next_op_len = {len(op.get('next_op', []))},",
                f"        .if_input = {'true' if op.get('if_input') else 'false'},",
                f"        .if_output = {'true' if op.get('if_output') else 'false'},",
                f'        .idma_pos = {int(op["idma_pos"])}U,',
                f'        .hex_instr_size = {int(op["hex_instr_size"])}U,',
                f'        .hex_weight_size = {int(op["hex_weight_size"])}U,',
                f'        .hex_fmap_size = {int(op["hex_fmap_size"])}U,',
                f'        .group = {int(op["idma_groups"])}U,',
                "    },",
            ]
        )

    lines.extend(
        [
            "};",
            "",
            f"static const npu_model_bundle_t g_{symbol}_bundle = {{",
            f'    .name = "{bundle_name}",',
            f"    .ops = g_{symbol}_ops,",
            f"    .op_count = sizeof(g_{symbol}_ops) / sizeof(g_{symbol}_ops[0]),",
            f"    .image = g_{symbol}_image,",
            f"    .image_size = 0U,",
            "};",
            "",
            f"const npu_model_bundle_t *npu_model_get_{symbol}_bundle(void) {{",
            "  static npu_model_bundle_t bundle;",
            "  static int initialized = 0;",
            "",
            "  if (!initialized) {",
            f"    bundle = g_{symbol}_bundle;",
            f"    bundle.image_size = g_{symbol}_image_size;",
            "    initialized = 1;",
            "  }",
            "  return &bundle;",
            "}",
            "",
        ]
    )
    return "\n".join(lines)


def emit_data_source(bundle_name: str, hex_text: str) -> str:
    symbol = sanitize_symbol(bundle_name)
    tokens = [part.upper() for part in hex_text.split() if part]
    if not tokens:
        raise ValueError("hex file is empty")

    lines = [
        "#include <stddef.h>",
        "#include <stdint.h>",
        "",
        f"const uint8_t g_{symbol}_image[] = {{",
    ]

    for idx in range(0, len(tokens), 16):
        chunk = tokens[idx : idx + 16]
        lines.append("    " + ", ".join(f"0x{item}" for item in chunk) + ",")

    lines.extend(
        [
            "};",
            "",
            f"const size_t g_{symbol}_image_size = sizeof(g_{symbol}_image);",
            "",
        ]
    )
    return "\n".join(lines)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--name", required=True, help="bundle name")
    parser.add_argument("--model-info", required=True, help="path to model_info.txt")
    parser.add_argument("--hex", required=True, help="path to hex_all_with_data.txt")
    parser.add_argument("--out-dir", required=True, help="output directory")
    args = parser.parse_args()

    out_dir = pathlib.Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    with open(args.model_info, "r", encoding="utf-8") as f:
        operators = json.load(f)
    with open(args.hex, "r", encoding="utf-8") as f:
        hex_text = f.read()

    symbol = sanitize_symbol(args.name)
    desc_path = out_dir / f"{symbol}_bundle.c"
    data_path = out_dir / f"{symbol}_bundle_data.c"

    desc_path.write_text(emit_descriptor_source(args.name, operators), encoding="utf-8")
    data_path.write_text(emit_data_source(args.name, hex_text), encoding="utf-8")


if __name__ == "__main__":
    main()
