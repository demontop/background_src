# NPU RTOS Runtime

This directory is the localized NPU runtime used by `background_src/panpu_rtos`.

Board-specific hooks are no longer in STM HAL files. They now live in:

- `../board/panpu_platform.c`
- `../board/panpu_interrupts.c`
- `../board/panpu_eth_driver.c`

Before enabling real NPU execution, update:

- `include/npu_soc_board.h` with the real NPU register bases, DDR base, pool size, and IRQ numbers
- `NPU_SOC_NPU0_ISR_NAME` / `NPU_SOC_NPU1_ISR_NAME` if the done interrupt is routed into a concrete vector
- `../npu_models` with your final compiled model bundle

See `../README.md` for the full background_src integration notes.
