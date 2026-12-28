# PingPongCar

两轮差速小车 + 固定框斗/亚克力板：识别乒乓球和红色球拍（goal），用车体运动完成追球/对准/进球。

> 接手本项目的 AI：先读 [`HANDOVER_AI.md`](HANDOVER_AI.md)，再读根目录 [`hardware_config.json`](hardware_config.json)（硬件、引脚、供电、状态机与模型约束的唯一权威配置）。

> **GitHub 仓库范围**：本仓库上传总工程 `01_firmware/projects/40_pingpong_car/`、两批数据集（v1 单类 + v2 两类）、v1/v2 模型与转换产物、原始标注与脚本；基线工程 27/28/31、`workspace/`、`Debug/`、`03_data/raw/`、`05_archive/` 等大文件/中间产物已由 `.gitignore` 排除，仅在本地保留。

## 目录

- `HANDOVER_AI.md`：给接手 AI 的完整交接说明（进度、工程矩阵、踩坑、待办）
- `hardware_config.json`：硬件连线/引脚/供电/软件约束总配置
- `00_docs/`：方案文档（V1、V2 修订版）、解码预览帧 `preview/`
- `01_firmware/`
  - `projects/27_dvp_camera/`：无 LCD 采集验证版（OV5640 → CEU → SDRAM，串口打印帧率）
  - `projects/28_dvp_record/`：采集 + TF 卡存原始帧（800×480 RGB565 → `0:/rec_XXXX.raw`，约 12 fps）
  - `projects/31_fatfs/`：无 LCD 的 FatFs/SD 卡验证工程
  - `projects/40_pingpong_car/`：**总工程**（全部功能：摄像头+CEU、Ethos-U55 NPU 检测、电机/编码器/速度 PI/里程计、陀螺仪 QMI8658A、状态机、TF 事件日志；入口 `src/hal_entry.c`）
  - `workspace/`：e2 studio 工作空间
  - `rfp/`：RFP 工程与烧录记录
- `02_pc/`：`tools/raw_to_png.py`、`tools/pick_zones.py`（量 ENTRY/BOX 区域）、`scripts/`、`configs/`
- `03_data/`：`datasets/v1_pingpong/`（第一批单类，210 张）、`datasets/v2_ball_goal/`（第二批两类，train 140 / val 89）、`annotated/20261227_pingpong/`（v1 原始 json）、`annotated/20261228_2cls/`（v2 原始 json，229 组）；`raw/` 与 `frames/` 仅本地
- `04_ai/`：`weights/`（v1 原模型、v1 小模型、v2 两类模型 `best_pingpong_2cls_yolov8tiny_w07_320.pt`）、`cfgs/`（含 `yolov8n_tinyw07_2cls.yaml`）、`runs/`、`exports/`（v1/v2 int8 TFLite、ONNX、Vela `deploy_u55_256/`）、`MODEL_INFO.md`
- `05_archive/`：归档与备份（旧模型/旧入口备份；`incoming_2cls_20261228/` 队友交付包；`outgoing_retrain_2cls_20261227/` 重训包；`duplicate_project_zips/` 旧工程压缩包；`unused_pretrained_weights/` yolo11n/yolo26n）

## 当前状态（2026-12-28 19:20，用户实测功能圆满完成）

- 采集链路：已跑通（OV5640 DVP 800×480 RGB565，存 TF 约 12 fps，390 帧/299 MB 已验证）
- 硬件：RA8P1 主控（充电宝 Type-C 供电）+ TB6612 双路驱动（7.4 V 锂电）+ 两轮带编码器电机；双电源共地
- 电机/编码器引脚：见 `hardware_config.json` 的 `ra8p1_pins`（J6 偶数脚 2–22 连续 11 根）
- 模型：当前板端已替换为 2 类 `ball + goal` 模型，转换产物在 `04_ai/exports/v2_tinyw07_2cls/`。输入为 int8 `320×320`，输出为 `boxes [1,4,2100]` 和 `scores [1,2,2100]`，已用 Vela 按 **ethos-u55-256 / Sram_Only** 编译，C 数组在 `40/BSP/AI/model/`。精度和量化细节见 `04_ai/MODEL_INFO.md`
- 驱动代码：`40_pingpong_car` 含 `motor`（GPT10/GPT11 20 kHz PWM + TB6612，死区 5%、上限 90%）、`encoder`（4 路 ICU 双沿 4 倍频）、`chassis`；实测 TB6612 通道 A=右轮 / B=左轮，已在 `motor.c`/`encoder.c` 中映射+取反
- 陀螺仪：已启用板载 QMI8658A（IIC0 P409/P410，U5；`USE_GYRO=1`，0x6A 失败自动试 0x6B），`SEARCH_BALL`/`FIND_GOAL` 转角按陀螺仪 Z 轴角速度积分（状态行 `gy=` 陀螺仪航向、`th=` 编码器里程计）；`FIND_GOAL` 20 s 超时兜底，陀螺仪失败退回里程计 560°；`myiic.c` 已修无超时死循环 bug
- 闭环与状态机：摄像头 5 Hz 检测 → `SEARCH_BALL`（0.41 rad/s，实际转速已翻倍）→ 看到球 `TRACK_BALL`（视觉 P 跟踪，实际前进约 6.3 cm/s）→ `cy>=390` 连续 3 帧且向下移动为入框候选，之后连续 2 帧丢失 → `CAPTURED`（停 0.5 s）→ `FIND_GOAL`（0.56 rad/s，起步 0.8 s 缓加速，450° 陀螺仪/560° 里程计）→ `APPROACH_GOAL`（根据 goal 的 cx 对准并前进）→ `BACKOFF_GOAL`（里程计闭环后退 10 cm）→ 球和球门同框累计 2 帧 → `GOAL_FOUND` 彻底停车（5 s 未同框回 `GOAL_LOST`，1 s 后自动 `SEARCH_BALL` 重试）。**找球优先**：`FIND_GOAL`/`GOAL_LOST`/`APPROACH_GOAL` 期间仍检测，连续 2 帧看到球立即回 `TRACK_BALL` 重抓。TF 卡事件日志 `0:/pingpong_events.csv`（`ENC_CPR=6000` 暂定，待手转标定）
- 待办：入框阈值按相机机位标定（会提前触发）、`APPROACH_GOAL` 超时保护、球门中心对准、球位闭环、`ENC_CPR` 精标
- **最近改动明细（2026-12-28）见 `HANDOVER_AI.md` 第 0 节速览与第 13 节变更日志**

## 常用命令

系统 Python（已装 OpenCV/numpy）：

```
C:\Users\junlin\AppData\Local\Programs\Python\Python313\python.exe 02_pc\tools\raw_to_png.py raw_rec.raw --frame 0
C:\Users\junlin\AppData\Local\Programs\Python\Python313\python.exe 02_pc\tools\pick_zones.py raw_rec_f0.png
```

## 改代码后的固定操作（40_pingpong_car）

**A. 只改了 `.c/.h`（参数、PI、状态机、逻辑）**
1. e2 studio 右键 `40_pingpong_car` → `Build Project`（或 Ctrl+B），确认 `Build Finished. 0 errors`；不要先 Clean，不用 Generate。
2. 确认 `01_firmware/projects/40_pingpong_car/Debug/40_pingpong_car.srec` 时间戳已更新。
3. 车轮架空 → 按住 BOOT 不松 → 按一下 RESET（继续按住 BOOT）→ RFP 里 `Add/Remove Files` 选上面的 srec → **点一次 Start** → 等 `Operation completed.` → 松开 BOOT → 按一下 RESET。
4. XCOM（CH343，115200，勾“发送新行”）看日志/现象，有问题把日志发回。

**B. 改了 `configuration.xml`（引脚、外设、FSP 组件/实例名）**
- 先双击 `configuration.xml` → 点右上角 **`Generate Project Content`** → 等完成 → 再按 A 的 1~4 走。

**C. 只改 PC 脚本/文档/模型/数据**
- 板子不用动，不用烧录。

**注意**：RFP 烧录全程按住 BOOT；一次 Start 只烧一次；烧完松 BOOT 按 RESET 才会运行新程序。

## 约定

- 路径只用英文/数字/下划线；原始数据只读；按场次 `YYYYMMDD_S01` 命名。
- 根目录 `D:\正点原子` 只读，不改。
- 接线/引脚改动必须同步更新 `hardware_config.json`。
