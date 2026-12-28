# 模型信息（2026-12-27 队友提供）

## 文件

- `weights/best_pingpong_yolov8n_320.pt`（原 `06_incoming/best(1).pt`，6.48 MB）
- 标注数据：`03_data/annotated/20261227_pingpong/`（来自 `乒乓球标签.zip`，3 个场次 rec_0008/0009/0010）
- 备份 zip：`05_archive/20261227_乒乓球标签.zip`

## 训练配置（从 checkpoint 读出）

| 项 | 值 |
|---|---|
| 框架 | Ultralytics YOLOv8（`ultralytics.nn.tasks.DetectionModel`） |
| 预训练权重 | `yolov8n.pt`（YOLOv8n，depth 0.33 / width 0.25） |
| 任务 | detect |
| 类别 | **只有 1 类：`{0: 'pingpong'}`**（没有红球拍/球门 goal） |
| 输入尺寸 | imgsz = **320** |
| epochs / batch | 80 / 8 |
| 参数量 | 3,138,003（约 3.14 M） |
| 验证指标 | P 0.9787 / R 0.9988 / mAP50 0.9994 / mAP50-95 0.9391 |

## 数据集现状

- 210 帧，800×480，X-AnyLabeling JSON（rectangle，单类 `pingpong`）；
- rec_0008：70 帧 / 56 个球框 / 14 空帧；rec_0009：50 帧 / 46 球 / 4 空；rec_0010：90 帧 / 59 球 / 31 空；
- 球框尺寸：中位约 70–90 px，最小宽约 28 px；
- **没有 `goal`（红色球拍）标注**。

## 对当前需求的缺口

1. **类别不够**：需求是 2 类 `ball` + `goal`（红球拍），当前模型只能框球，找不到球门；需要补标 `goal` 重新训练（或球门用 HSV 红色阈值单独检测）。
2. **模型太大，RA8P1 NPU 放不下**：3.14 M 参数 int8 约 3 MB，超过 1 MB Code MRAM 预算（官方 YOLO 例程 `42_1` 模型仅 440 KB int8、192×192 输入）。需要：
   - 换/裁更小的 YOLO 结构（缩 width/depth、剪枝/蒸馏后微调），目标 int8 权重 ≤ 0.5–0.7 MB；
   - 或先用 PC/CPU 验证，再导出 ONNX → RUHMI 转 Ethos-U55 并核对算子与体积。
3. 数据量偏小（3 个场次、210 帧），需补不同光照/背景/距离，并给红球拍做标注。

---

# 小模型版 v2（2026-12-27，目标：塞进 RA8P1 1 MB MRAM）

为满足体积约束，用同一份队友标注重训了一个**窄通道 YOLOv8n**，仍为 1 类 `pingpong`、输入 320：

| 项 | 原 v1 | 小模型 v2 |
|---|---|---|
| 配置 | `yolov8n.pt`（width 0.25, depth 0.33） | `04_ai/cfgs/yolov8n_tinyw07.yaml`（width 0.07, depth 0.33） |
| 参数量 | 3,138,003 | **454,855**（fused 后；训练期 456,763） |
| int8 权重字节 | ~3.1 MB（不可用） | **444.2 KB**（onnx QDQ 实测 INT8 initializer 总和，总包约 0.50 MB） |
| fp32 .pt | 6.48 MB | 1.06 MB（`weights/best_pingpong_yolov8tiny_w07_320.pt`） |
| 输入 / 类别 | 320 / pingpong | 320 / pingpong |
| 验证集 | 同上 v1 | `03_data/datasets/v1_pingpong`（rec_0010 抽帧 90 张，59 个球框） |
| 指标 | P 0.979 R 0.999 mAP50 0.999 | **P 0.906 / R 0.982 / mAP50 0.976 / mAP50-95 0.788** |
| 训练 | 队友 | 250 epochs，batch32，GPU，约 9 分钟（`04_ai/runs/tinyw07_v1`） |

- 数据集转换脚本：`02_pc/scripts/convert_annotations_to_yolo.py`（X-AnyLabeling json → YOLO txt；rec_0008/0009 作 train 120 张，rec_0010 作 val 90 张；共 161 个框）。
- ONNX 导出：`04_ai/exports/v1_tinyw07/pingpong_tinyw07_320.onnx`（1.8 MB fp32，输出 `[1,5,2100]`，已验证前向正常）。
- 体积结论：**int8 权重 444 KB，和官方 `42_1` 人脸 YOLO（模型 440 KB + arena 442 KB）同一量级**，满足 ≤0.5–0.7 MB 目标；`width 0.08` 版本（`yolov8n_tinyw08.yaml`，~547 KB int8）作为备选未训练。
- 本机缺 TensorFlow（Python 3.13 无 Windows wheel），没有做成 `.tflite`；用 onnxruntime QDQ 试量化时 score 通道塌成 0（QDQ 对该导出图不适用，已删除该文件）。**下一步需在 Python 3.12/Colab/另一台机器上做 TFLite 全整型量化（代表数据集=训练/验证帧），再用 Renesas AI Model Compiler(mera/RUHMI) 转 Ethos-U55，并核对 int8 后精度与算子支持**；若 int8 掉点明显，再做 QAT。

## 补记（2026-12-27 晚）：int8 TFLite 已导出并通过验证

- 更正：TensorFlow 2.20+ 有 Python 3.13 Windows 轮子，已装 `tensorflow-cpu 2.22.1`（另需 `tf_keras`，`pip install --no-deps tf_keras`）；Ultralytics 8.4.189 在 Windows 上 `format=tflite` 走 LiteRT 不支持，但 `format=saved_model` 可用（内部走 onnx2tf）。
- **关键坑**：原导出单输出 `[1,5,2100]` 把框坐标(0~500 px)与得分(0~1)拼在一起，整型量化后该张量单一 scale 会把 score 全压成 0。解决：把 ONNX 末尾 Concat 去掉，拆成 **`boxes [1,4,2100]` + `scores [1,1,2100]` 两个输出** 再转，int8 正常。
- 转换脚本：`02_pc/scripts/export_tflite_int8.py`（split ONNX 输出 → onnx2tf → TF TFLiteConverter 全整型量化，代表数据集=训练集 120 张 320×320 letterbox）。
- 文件（`04_ai/exports/v1_tinyw07/`）：
  - `pingpong_tinyw07_320_2out.onnx`（2 输出 fp32，转换源）
  - `pingpong_tinyw07_320_float32.tflite`（2 输出 fp32，1.86 MB）
  - **`pingpong_tinyw07_320_int8.tflite`（2 输出 int8，578.3 KB = 592,136 B）**
- 输入/输出规格（int8 版）：输入 `int8 [1,320,320,3]` NHWC，scale=1/255, zero_point=-128（即像素−128 = 0..1 归一化×255 取整）；输出 float32：`boxes [1,4,2100]`（cx,cy,w,h 像素，letterbox 320 坐标）、`scores [1,1,2100]`（0~1）。
- int8 后精度（val 90 张 / 59 框，简单 NMS IoU0.45，IoU0.5 匹配）：
  - float32 tflite：conf0.25 P0.853 / R0.983；conf0.5 P0.905 / R0.966
  - int8 tflite：conf0.25 **P0.824 / R0.949**（tp56 fp12 fn3）；conf0.5 P0.871 / R0.915
  - 掉点很小，可用；若要再涨可 QAT。
- 体积仍略高于官方 42_1 的 440 KB；如需 <500 KB 可训 `width 0.0625`（约 355k 参数 → 预计 ~480 KB），或等补 `goal` 类后一起重训。
- 历史记录：当时本机尚未安装转换工具。当前已改用 Vela 5.3.0 完成 Ethos-U55-128 编译，并接入 `40_pingpong_car`。

## 40_pingpong_car 板端候选

已生成全整型 I/O 版本 `04_ai/exports/v1_tinyw07/pingpong_tinyw07_320_ioint8.tflite`，并使用 Vela 5.3.0 编译为 Ethos-U55-128 原始模型。

- 输入 `int8 [1,320,320,3]`，scale `1/255`，zero point `-128`
- scores 输出 `int8 [1,1,2100]`，scale `1/256`，zero point `-128`
- boxes 输出 `int8 [1,4,2100]`，scale `2.0512979`，zero point `-128`
- command stream 34,504 字节，权重 551,856 字节，scratch 1,220,800 字节
- Vela 估算 Ethos-U55-128 推理时间约 18.8 ms，实际板端仍需烧录测量
- 对 90 张验证图复测，score 0.35 时 P 0.836 / R 0.949，score 0.50 时 P 0.871 / R 0.915

40 工程的最小闭环使用 RGB565 摄像头帧、320 letterbox、score 0.35、IoU 0.45。检测框中心先以 `cy >= 390` 连续 2 帧形成入框候选，再以连续 2 帧消失确认球进入视野外的捉球框。两个阈值都是相机安装位置标定前的占位值。

## 更正（2026-12-28）：必须用 ethos-u55-256 重编

烧录后串口报 `ball detector run failed rc=-2`（`ethosu_invoke_v3` 返回非 0）。原因：RA8P1 的 NPU 是 **Ethos-U55 256 MAC**（官方 42_5 的 Vela 命令为 `--system-config RA8P1 --memory-mode Sram_Only --accelerator-config ethos-u55-256`），此前误用 `Ethos-U55_128` 编译，命令流里的 optimizer config 字为 `0x1807`（macs_per_cc=7、shram=24KB），与硬件 `0x3008`（macs_per_cc=8、shram=48KB）不符，驱动 `ethosu_dev_verify_optimizer_config()` 校验失败。

已用 Vela 5.3.0 重新编译（`--accelerator-config ethos-u55-256 --system-config Ethos_U55_High_End_Embedded --memory-mode Sram_Only --optimise Performance --output-format raw`）：

- 输出目录：`04_ai/exports/v1_tinyw07/deploy_u55_256/`（npz + summary）
- 新命令流 config 字 `0x3008`，与官方 42_1/42_5 模型一致；command stream 29,704 字节，权重 551,536 字节，scratch 1,220,800 字节，输入/输出 offset 不变（input 409600、scores 0、boxes 78400）
- 已用 `02_pc/scripts/generate_ethosu_model_c.py` 重新生成 `40_pingpong_car/BSP/AI/model/` 下的 C 数组；旧的 u55-128 版本备份在 `05_archive/40_ai_model_u55_128_wrong_cfg/`
- 注意：Vela 5.3 没有内置 RA8P1 system config（Renesas 版在其 AI 工具包里），此处用 `Ethos_U55_High_End_Embedded` + `Sram_Only` 替代；optimizer config 校验只看 product / macs_per_cc / cmd_stream_version / custom_dma，这四项已与硬件一致；若后续拿到官方 `system_config.ini`，可再按 `--system-config RA8P1` 重编核对 arena 与性能。

## 2 类 ball + goal 模型 v2（2026-12-28）

交付包为 `06_incoming/交付完整包_2cls_ball_goal_v2.zip`，包含 2 类训练集、验证集和 140 张 int8 校准图。类别顺序固定为 `0=ball`、`1=goal`。

转换产物位于 `04_ai/exports/v2_tinyw07_2cls/`。

- ONNX 原始输出为 `[1,6,2100]`，导出拆分后为 `boxes [1,4,2100]` 和 `scores [1,2,2100]`
- 输入为 int8 `[1,320,320,3]`，scale `1/255`，zero point `-128`
- boxes 输出为 int8，scale `3.6289253`，zero point `-111`
- scores 输出为 int8，scale `1/256`，zero point `-128`
- Vela 配置为 `ethos-u55-256`、`Ethos_U55_High_End_Embedded`、`Sram_Only`
- Vela 结果为 271 个 NPU 算子，CPU operators 为 0，arena 约 1.12 MiB，权重存储约 533 KiB，估算推理时间约 12.8 ms
- Vela command stream 为 73,904 字节，权重数据为 546,144 字节，命令流首部 optimizer config 为 `0x3008`

`BSP/AI/model/` 已替换为二类候选模型。`ball_detector` 现在分别解码球和球门最佳框。找球门状态在检测到 `goal` 后进入 `APPROACH_GOAL`，按 `goal_cx` 对准前进，`goal_y2>=420` 连续 3 帧后后退约 5 cm，最后进入 `GOAL_FOUND` 停车。

验证集 89 张的 int8 快速复核结果如下。

| conf | ball P | ball R | goal P | goal R |
|---|---:|---:|---:|---:|
| 0.25 | 0.970 | 0.970 | 0.988 | 0.988 |
| 0.35 | 1.000 | 0.970 | 1.000 | 0.988 |
| 0.50 | 1.000 | 0.970 | 1.000 | 0.988 |

以上是 PC TFLite 验证结果，板端仍需由 Renesas 工具完成编译和烧录后测量实际推理时间与驱动返回码。
