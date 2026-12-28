# v2 2-class conversion report

Source package: `06_incoming/交付完整包_2cls_ball_goal_v2.zip`

## Conversion

- Ultralytics export: ONNX opset 12, input `1x3x320x320`, raw output `1x6x2100`
- Split ONNX outputs: `boxes [1,4,2100]`, `scores [1,2,2100]`
- Representative dataset: `package/calib_images`, 140 train images, RGB letterbox 320x320
- Input int8: scale `0.0039215689`, zero point `-128`
- boxes int8: scale `3.6289253`, zero point `-111`
- scores int8: scale `0.00390625`, zero point `-128`

## Vela

Command used:

```text
python -m ethosu.vela --accelerator-config ethos-u55-256 --system-config Ethos_U55_High_End_Embedded --memory-mode Sram_Only --optimise Performance --output-format raw --output-dir deploy_u55_256 pingpong_tinyw07_320_2cls_ioint8.tflite
```

- NPU operators: 271
- CPU operators: 0
- Arena: 1,146,608 bytes
- On-chip flash or weight storage: 533.34 KiB
- Command stream: 73,904 bytes
- Weight data: 546,144 bytes
- Estimated inference time: 12.774 ms
- Optimizer config word: `0x3008`

## PC validation

The 89-image validation split was not used for calibration.

| conf | ball P | ball R | goal P | goal R |
|---|---:|---:|---:|---:|
| 0.25 | 0.970 | 0.970 | 0.988 | 0.988 |
| 0.35 | 1.000 | 0.970 | 1.000 | 0.988 |
| 0.50 | 1.000 | 0.970 | 1.000 | 0.988 |

## Board integration

- `BSP/AI/model/` replaced with generated v2 model C files
- `ball_detector` decodes class 0 ball and class 1 goal independently
- `state_machine` enters `GOAL_FOUND` and stops when goal is detected during `FIND_GOAL`
- `hal_entry` logs ball and goal detections
- Previous board model backup: `05_archive/40_ai_model_before_2cls_20261228/`
- Firmware Build, flash, and physical NPU invocation are still pending
