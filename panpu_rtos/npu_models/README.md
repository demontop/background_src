# NPU Model Delivery

This directory localizes the offline NPU model assets that were previously
scattered under `CGRA_Software`.

Layout:

- `include/`: bundle headers used by `User/npu_rtos`
- `src/`: compiled-in default model descriptor and image
- `data/model_0228/`: localized raw 19-op model assets
- `data/model_0228_2nd/`: localized raw 19-op second-pass model assets
- `data/model_0229_3layer/`: raw repository copies of `model_info.txt` and
  `.hex` text images
- `tools/graphy_parser.py`: local copy of the original descriptor generator
- `tools/generate_model_bundle.py`: RTOS-side helper that regenerates bundle
  `.c` sources from any localized `model_info.txt` + `.hex` pair

Default compiled model:

- Bundle name: `cgra_umd_2op_default`
- Descriptor source: repository `Application/CGRA_UMD/device_runtime_src/net_model_output.c`
- Image source: `data/model_0229_3layer/hex_all_with_data.txt`

Why this default was chosen:

- The repo already contains a self-consistent 2-op generated descriptor in the
  CGRA UMD runtime.
- The 3-layer `model_info.txt` is preserved here, but its metadata is not fully
  clean for direct RTOS use (`if_output`/`next_op` still need manual review).
- Using the 2-op descriptor keeps the delivered RTOS project buildable while
  still bundling all raw model assets for later replacement.

To replace the default model:

1. Put the new raw `model_info.txt` and `.hex` text under `data/`.
2. Run `tools/generate_model_bundle.py` to regenerate descriptor/data sources.
3. Replace the current default bundle in `src/`, or wire the generated files
   into the Keil project.
4. Keep the public API in `include/npu_model_bundle.h` unchanged so
   `User/npu_rtos/src/rtos_main.c` can continue to boot the model bundle.
