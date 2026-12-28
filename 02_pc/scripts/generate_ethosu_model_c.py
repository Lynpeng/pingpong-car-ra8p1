#!/usr/bin/env python3
"""Generate the small direct Ethos-U model wrapper from a Vela raw NPZ.

The generated wrapper follows the same ethosu_invoke_v3 calling convention as
the Renesas 42_1 example, but keeps the model-specific data under 40's BSP/AI.
"""
from __future__ import annotations

import argparse
from pathlib import Path
import numpy as np


def c_bytes(data: bytes, columns: int = 16) -> str:
    values = list(data)
    lines = []
    for i in range(0, len(values), columns):
        lines.append("    " + ", ".join(f"0x{x:02x}" for x in values[i:i + columns]) + ",")
    return "\n".join(lines)


def write_bytes(path: Path, symbol: str, data: bytes) -> None:
    path.write_text(
        '#include <stdint.h>\n#include <stddef.h>\n'
        f'#include "{path.stem}.h"\n\n'
        f'__attribute__((aligned(16))) const uint8_t {symbol}[{len(data)}] = {{\n'
        f'{c_bytes(data)}\n}};\n'
        f'const size_t {symbol}_size = {len(data)};\n',
        encoding="ascii",
    )


def write_header(path: Path, symbol: str) -> None:
    guard = path.stem.upper() + "_H"
    path.write_text(
        f"#ifndef {guard}\n#define {guard}\n#include <stddef.h>\n#include <stdint.h>\n"
        f"extern const uint8_t {symbol}[];\nextern const size_t {symbol}_size;\n"
        f"#endif\n",
        encoding="ascii",
    )


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("npz", type=Path)
    parser.add_argument("out", type=Path)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    z = np.load(args.npz, allow_pickle=True)

    prefix = "ball"
    write_header(args.out / f"{prefix}_model_data.h", f"{prefix}_model_data")
    write_bytes(args.out / f"{prefix}_model_data.c", f"{prefix}_model_data", bytes(z["weight_data"].tobytes()))
    write_header(args.out / f"{prefix}_command_stream.h", f"{prefix}_command_stream")
    write_bytes(args.out / f"{prefix}_command_stream.c", f"{prefix}_command_stream", bytes(z["cmd_data"].tobytes()))

    input_offset = int(z["input_offset"][0])
    output_offsets = [int(x) for x in z["output_offset"]]
    output_sizes = [int(np.prod(x)) * int(e) for x, e in zip(z["output_shape"], z["output_elem_size"])]
    output_channels = [int(x[-2]) for x in z["output_shape"]]
    try:
        score_index = output_channels.index(2)
        box_index = output_channels.index(4)
    except ValueError as exc:
        raise ValueError(f"expected output channels 4 and 2, got {output_channels}") from exc
    if score_index == box_index:
        raise ValueError(f"ambiguous output channels: {output_channels}")
    score_offset = output_offsets[score_index]
    box_offset = output_offsets[box_index]
    score_size = output_sizes[score_index]
    box_size = output_sizes[box_index]
    scratch_size = int(z["scratch_size"])
    fast_scratch_size = int(z["scratch_fast_size"])
    input_size = int(np.prod(z["input_shape"][0])) * int(z["input_elem_size"][0])
    arena_size = max(
        scratch_size,
        input_offset + input_size,
        *(off + size for off, size in zip(output_offsets, output_sizes)),
    )

    (args.out / "ball_invoke.h").write_text(
        "#ifndef BALL_INVOKE_H\n#define BALL_INVOKE_H\n#include <stdbool.h>\n#include <stdint.h>\n"
        "extern uint8_t * ball_model_arena;\n"
        "int ball_model_invoke(bool clean_outputs);\n"
        "int8_t * ball_model_input_ptr(void);\n"
        "int8_t * ball_model_scores_ptr(void);\n"
        "int8_t * ball_model_boxes_ptr(void);\n"
        "#endif\n", encoding="ascii")
    (args.out / "ball_invoke.c").write_text(
        f'''#include <stdbool.h>\n#include <stddef.h>\n#include <stdint.h>\n#include <string.h>\n#include "common_data.h"\n#include "ethosu_driver.h"\n#include "ball_invoke.h"\n#include "ball_model_data.h"\n#include "ball_command_stream.h"\n\n#define BALL_ARENA_SIZE {arena_size}u\n#define BALL_INPUT_OFFSET {input_offset}u\n#define BALL_SCORE_OFFSET {score_offset}u\n#define BALL_BOX_OFFSET {box_offset}u\n#define BALL_INPUT_SIZE {input_size}u\n#define BALL_SCORE_SIZE {score_size}u\n#define BALL_BOX_SIZE {box_size}u\n#define BALL_SCRATCH_SIZE {scratch_size}u\n#define BALL_FAST_SCRATCH_SIZE {fast_scratch_size}u\n\n__attribute__((aligned(16))) static uint8_t ball_arena_storage[BALL_ARENA_SIZE];\nuint8_t * ball_model_arena = ball_arena_storage;\n\nint8_t * ball_model_input_ptr(void) {{ return (int8_t *) (ball_arena_storage + BALL_INPUT_OFFSET); }}\nint8_t * ball_model_scores_ptr(void) {{ return (int8_t *) (ball_arena_storage + BALL_SCORE_OFFSET); }}\nint8_t * ball_model_boxes_ptr(void) {{ return (int8_t *) (ball_arena_storage + BALL_BOX_OFFSET); }}\n\nint ball_model_invoke(bool clean_outputs)\n{{\n    uint64_t base_addrs[6] = {{0}};\n    size_t base_sizes[6] = {{0}};\n    if (clean_outputs)\n    {{\n        memset(ball_arena_storage + BALL_SCORE_OFFSET, 0, BALL_SCORE_SIZE);\n        memset(ball_arena_storage + BALL_BOX_OFFSET, 0, BALL_BOX_SIZE);\n    }}\n    base_addrs[0] = (uint64_t) (uintptr_t) ball_model_data;\n    base_sizes[0] = ball_model_data_size;\n    base_addrs[1] = (uint64_t) (uintptr_t) ball_arena_storage;\n    base_sizes[1] = BALL_SCRATCH_SIZE;\n    base_addrs[2] = (uint64_t) (uintptr_t) ball_arena_storage;\n    base_sizes[2] = BALL_FAST_SCRATCH_SIZE;\n    base_addrs[3] = (uint64_t) (uintptr_t) (ball_arena_storage + BALL_INPUT_OFFSET);\n    base_sizes[3] = BALL_INPUT_SIZE;\n    base_addrs[4] = (uint64_t) (uintptr_t) (ball_arena_storage + {output_offsets[0]}u);\n    base_sizes[4] = {output_sizes[0]}u;\n    base_addrs[5] = (uint64_t) (uintptr_t) (ball_arena_storage + {output_offsets[1]}u);\n    base_sizes[5] = {output_sizes[1]}u;\n    return ethosu_invoke_v3(&g_ethosu0, (uint8_t *) ball_command_stream,\n                            (int) ball_command_stream_size, base_addrs, base_sizes, 6, NULL);\n}}\n''', encoding="ascii")

    (args.out / "ball_model.h").write_text(
        "#ifndef BALL_MODEL_H\n#define BALL_MODEL_H\n#include <stdbool.h>\n#include <stdint.h>\nint ball_model_init(void);\nint ball_model_run(bool clean_outputs);\nint8_t * ball_model_input(void);\nint8_t * ball_model_scores(void);\nint8_t * ball_model_boxes(void);\n#endif\n", encoding="ascii")
    (args.out / "ball_model.c").write_text(
        '#include "ball_model.h"\n#include "ball_invoke.h"\n\n'
        'int ball_model_init(void) { return 0; }\n'
        'int ball_model_run(bool clean_outputs) { return ball_model_invoke(clean_outputs); }\n'
        'int8_t * ball_model_input(void) { return ball_model_input_ptr(); }\n'
        'int8_t * ball_model_scores(void) { return ball_model_scores_ptr(); }\n'
        'int8_t * ball_model_boxes(void) { return ball_model_boxes_ptr(); }\n', encoding="ascii")

    (args.out / "ball_tensors.h").write_text(
        "#ifndef BALL_TENSORS_H\n#define BALL_TENSORS_H\n#include <stddef.h>\n#include <stdint.h>\n"
        "typedef struct { const char * name; uint32_t elem_size; uint32_t size; const char * kind; uint32_t offset; } ball_tensor_info_t;\n"
        "extern const ball_tensor_info_t ball_tensors[3];\nextern const size_t ball_tensors_count;\n"
        "#endif\n", encoding="ascii")
    output_tensor_lines = []
    for index, (offset, size, channels) in enumerate(zip(output_offsets, output_sizes, output_channels)):
        name = "scores" if index == score_index else "boxes" if index == box_index else f"output{index}"
        output_tensor_lines.append(f'    {{ "{name}", 1, {size}, "OUTPUT", {offset} }},')
    tensor_source = (
        '#include "ball_tensors.h"\n'
        'const ball_tensor_info_t ball_tensors[3] = {\n'
        f'    {{ "input", 1, {input_size}, "INPUT", {input_offset} }},\n'
        + '\n'.join(output_tensor_lines)
        + '\n};\nconst size_t ball_tensors_count = 3;\n'
    )
    (args.out / "ball_tensors.c").write_text(tensor_source, encoding="ascii")


if __name__ == "__main__":
    main()
