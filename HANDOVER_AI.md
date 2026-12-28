# HANDOVER_AI.md —— 给接手 AI 的项目交接说明

> 更新时间：**2026-12-28 19:20**
> 本项目唯一根目录：`D:\PingPongCar`（下文路径均相对此目录）
> **接手必读顺序**：本文件 → [`hardware_config.json`](hardware_config.json)（硬件/引脚/供电/软件参数权威）→ [`README.md`](README.md) → [`04_ai/MODEL_INFO.md`](04_ai/MODEL_INFO.md)
> `D:\正点原子` 是官方只读资料包，**任何情况下都不要修改**；需要例程请复制到 `01_firmware/projects/` 或只读参考。
> ⚠️ 本机可能被多个 AI 交替使用：**动手改文件前先看 mtime**，改完立刻同步 `hardware_config.json` 和本文档第 13 节变更日志。

---

## 0. 最近变更速览（2026-12-28 19:20，接手先看这一节）

**当前状态一句话**：`40_pingpong_car` 已接入 **2 类模型（ball + goal）**，整条链路为“摄像头 → Ethos-U55 检测球/红球拍 → 追球 → 判进框 → 原地转找门 → 对准球门前进 → 后退 10 cm 放球 → 球和球门同框确认 → GOAL_FOUND 停车”；**用户已于 19:20 实测反馈“当前圆满完成”**。本轮 19:20 只同步了文档/配置，代码停在 18:57 版。

### 18:50 ~ 18:57（本次修改：修后退距离、旋转翻倍、确认终止状态）
1. **根因：`ENC_CPR` 估算错误**。原 `ENC_CPR=2112`（11 线×48×4）偏小约 2.8 倍，实测后退 10 cm 只有 3–4 cm（同时解释了此前里程计转不满 360°）。已把 `robot_params.h` 的 `ENC_CPR` 暂改为 **6000**（对应实际每轮计数；可能为 1:120 减速比）。手转一轮标定 `cnt` 后填准确值。
2. **所有速度宏按 `2112/6000=0.352` 换算成真实 m/s、rad/s**（保持当前实际车速不变），再按用户要求把**旋转速度整体翻倍**：
   - `SEARCH_BALL_W 0.58→0.41`（实际≈23°/s，为原实际 2 倍）
   - `FIND_GOAL_W 0.80→0.56`（实际≈32°/s，2 倍）
   - `TRACK_W_MAX 0.58→0.41`、`TRACK_X_KP 0.0018→0.00127`（2 倍）
   - `GOAL_APPROACH_W_MAX 0.45→0.32`、`GOAL_APPROACH_X_KP 0.0015→0.0011`（2 倍）
   - `TRACK_V_APPROACH 0.180→0.063 m/s`（**实际轮速与原 0.180 完全相同**，约 1850 counts/s；修正 CPR 后宏值才是真实速度）
   - `TRACK_V_ALIGN 0.030→0.011`、`GOAL_APPROACH_V 0.060→0.021`、`GOAL_APPROACH_V_ALIGN 0.018→0.0063`（保持原实际速度）
   - `GOAL_BACKOFF_V_MPS=-0.060` 现在为真实 -6 cm/s；10 cm 后退约 2~2.5 s，超时放宽到 `GOAL_BACKOFF_TIMEOUT_S=6 s`
3. **终止状态与“循环”问题**（按用户 18:57 澄清修正）：
   - `GOAL_FOUND` 是完全停止：进入时 `speed_ctrl_reset()` 清 PI 积分，之后每周期目标 0，AI 不运行、无状态出口。**同框确认后不会再动**。
   - **没同框就自动重试**：`GOAL_VERIFY_TIMEOUT` 超时 → `GOAL_LOST` → 1 s 后自动 `SEARCH_BALL`（恢复之前的重试行为，不再抑制检测/自动找球）。之前看到的“循环”就是重试链路；属于预期，直到同框成功进入 `GOAL_FOUND` 才彻底停。
   - 同框确认放宽：后退过程中也计数，同一帧 `found && goal_found` 累计 2 帧即可（不要求连续）；后退完成时若已满足直接 `GOAL_FOUND`；等待超时 `GOAL_VERIFY_TIMEOUT_S` 3→5 s。
4. **电机能力实测（用户提供）**：满占空比（duty 255）外推约 **6500–6600 counts/s**。当前最高速度目标约 1850 counts/s（追踪）/1763（后退）/1111（找门），约为满速的 28%，余量充足；按 `ENC_CPR=6000` 换算满速约 1.08 rev/s ≈ 0.22 m/s。
5. 本次改了 `robot_params.h`、`state_machine.h/.c`，**不用 Generate，Build + 烧录即可**。

### 18:10 ~ 18:20（另一个 AI 完成）
1. 2 类模型（`ball`+`goal`）完成转换：`04_ai/exports/v2_tinyw07_2cls/`（ONNX `[1,6,2100]` 拆成 `boxes [1,4,2100]` + `scores [1,2,2100]`，全整型 int8，Vela `ethos-u55-256 / Sram_Only`，arena 约 1.12 MiB，cfg `0x3008`），`BSP/AI/model/` 已替换，旧单类模型备份在 `05_archive/40_ai_model_before_2cls_20261228/`。
2. `ball_detector` 增加 `goal_*` 字段（同一帧内各自 top-1）；`state_machine` 新增 `APPROACH_GOAL / BACKOFF_GOAL / GOAL_FOUND`：看到 goal → 按 `goal_cx` 对准前进，`goal_y2>=420` 连续 3 帧 → 后退 → `GOAL_FOUND` 停车。`hal_entry` 的 AI 运行状态加入 `APPROACH_GOAL`。
3. 18:27 已构建成功（MRAM 用 834.5 KB / 剩 189.5 KB；SRAM 用 1.106 MB / 剩 740 KB）；18:10 的 PC 验证：int8 conf 0.35 时 ball P/R=1.000/0.970，goal P/R=1.000/0.988。

### 18:36（本次修改，用户要求 A/B/D + 10 cm 后退 + 同框确认 + 前进提速）
1. **A：接近球门阶段也找球优先**（`state_machine.c`）：`APPROACH_GOAL` 与 `FIND_GOAL / GOAL_LOST` 一样做“球逃出框”检测，连续 2 帧看到球立即 `TRACK_BALL`（事件 `RECATCH`）。
2. **B：去掉 `cy<390` 门槛**：找门/对准阶段相机看不到框内，只要连续 `BALL_ESCAPE_CONFIRM_FRAMES=2` 帧检测到球就判定球跑出，不再要求 `cy<390`。
3. **D：后退改为里程计闭环 10 cm**（`state_machine.h/.c`）：删除固定 `GOAL_BACKOFF_S`，进入 `BACKOFF_GOAL` 时记录左右轮平均里程，后退到 `GOAL_BACKOFF_DIST_M=0.10 m` 即停（-0.060 m/s，约 1.8 s，自动抵消起步斜率）；加 `GOAL_BACKOFF_TIMEOUT_S=4 s` 兜底。
4. **最终状态 = 球和球门同框**：后退完成后原地等待，AI 在 `BACKOFF_GOAL` 期间继续 5 Hz 运行（`hal_entry.c` 已加入该状态）；同一帧 `found && goal_found` 连续 `GOAL_BOTH_CONFIRM_FRAMES=2` 帧 → `GOAL_FOUND`（日志 `ball and goal in same frame`，事件 `BOTH_IN_FRAME`）；`GOAL_VERIFY_TIMEOUT_S=3 s` 内未同框 → `GOAL_LOST`（停 1 s 后自动回 `SEARCH_BALL`）。
5. **前进速度再翻倍**：`TRACK_V_APPROACH_MPS 0.090→0.180`、`TRACK_V_ALIGN_MPS 0.015→0.030`（`GOAL_APPROACH_*` 未动，仍 6 cm/s）。
6. 本次只改 `state_machine.c/.h`、`hal_entry.c`（AI 状态列表），**不用 Generate，Build + 烧录即可**。

### 当前已知问题 / 下一步（19:20 更新）
- **C（未改，待用户决定）**：`APPROACH_GOAL` 没有超时/最大行程。如果 goal 一直在视野里但 `goal_y2` 始终到不了 420（球门太远、被挡、或阈值不合适），除丢检 4 帧外没有退出条件，车会一直往前开；建议加 `GOAL_APPROACH_TIMEOUT_S`（10~15 s）→ `GOAL_LOST`。
- **`ENC_CPR=6000` 暂定值实测可用**（后退 10 cm、旋转/追踪速度均通过用户验收）；若要更精确，`x` 进 INIT 后手转左轮一圈看 `cnt` 差值应为 ~6000，改 `ENC_CPR` 后速度宏按比例同调。
- **入框判定提前**：`cy>=390` 连续 3 帧 + 向下移动 → 候选，之后连续 2 帧丢失 → `CAPTURED`，仍是占位阈值，后续可用 ENTRY/BOX 多边形标定优化。
- 追踪仅简单 P 控制，无球位平衡/卡尔曼；后续可优化球门对准精度、补多光照/多场景数据。
- 找门旋转已提速，物理上仍可能把球甩出框（已有缓加速 + 找球优先兜底），若实测掉球多可再降 `FIND_GOAL_W` 或加框口挡边。

---

## 1. 项目是什么

**目标**：两轮差速小车（无云台），车前固定一块无驱动的亚克力板/框斗。用摄像头识别乒乓球和地上的红色球拍（当作“球门 goal”），通过车体运动把球引导/推进框斗，再把车对准红球拍。板上另有一块 ESP32-S3 N16R8，**已决定暂不使用、先放一边**（后期只做 WiFi 遥测/图传/急停，不接摄像头也不接电机）。

**已完成**：采集链路（OV5640 DVP 800×480 RGB565 → CEU → SDRAM → TF 卡 raw，约 12 fps）、电机/编码器/速度 PI/里程计、板载陀螺仪、小模型训练+int8 量化+Vela 编译+NPU 板端推理、视觉追踪与状态机、TF 事件日志。
**未完成**：`goal` 类检测、真实对准（ALIGN_GOAL）、ENTRY/BOX 标定、球位闭环控制（卡尔曼/PD/LQR）、相机角度与入框阈值标定。

---

## 2. 硬件与接线（权威数据在 `hardware_config.json`）

### 2.1 主控与摄像头
- 开发板：正点原子 **ATK-DNRA8P1**（底板 + 核心板），主控 **Renesas R7KA8P1KFLCAC**（RA8P1，Cortex-M85 1 GHz + M33 双核，**1 MB Code MRAM + 2 MB SRAM**，带 **Ethos-U55 NPU（256 MAC）**，板载 **U5 = QMI8658A 六轴 IMU**）。
- 摄像头：正点原子 **ATK-MC5640 V1.2**（OV5640 DVP 并口，2×9 排针，板载 24 MHz 晶振，**模块无 XCLK 输入脚**，`FLASH` 脚悬空），插在底板 `P3`，**没有 RGBLCD 屏**。模块支持自动对焦，使用前必须 `ov5640_focus_init()` + `ov5640_focus_constant()`。
- TF 卡：底板自带卡座（SDHI0，4 位），卡已格式化 **FAT32、卷标 PINGPONG**，原出厂文件备份在 `05_archive/tf_factory_backup/`。FatFs 卷 `0:/`，写 raw 实测约 **9 MB/s**。
- 调试串口：`USB_TTL` Type-C（CH343）→ PC，**UART9（P208/P209），115200 8N1**，要求底板 `P1` 跳线帽把 P209/P208 与 RXD/TXD 短接；XCOM 看日志。
- 烧录口：`USB_SLAVE` Type-C（MCU 原生 USB）→ PC，USB Boot CDC 模式进 RFP。

### 2.2 电机驱动（TB6612 双路模块）
- 电机 A（左轮）：PWMA/AIN1/AIN2 + 编码器 1A/1B；电机 B（右轮）：PWMB/BIN1/BIN2 + 编码器 2A/2B。
- 只接底板 **J6（EXIO 2×15）的偶数脚（3.3 V）**；**J6 奇数脚是 1.8 V，绝对不能接**。J6 上没有 GND，GND 从底板电源排针取。
- 已定稿的 J6 连续接线（J6-2 到 J6-22，共 11 根）：

| J6 脚 | MCU | 信号 | 方向 |
|---|---|---|---|
| 2 | P408 | PWMA（GPT10 GTIOC10A） | 输出 PWM 20 kHz |
| 4 | PB00 | AIN1 | GPIO 输出 |
| 6 | PB02 | AIN2 | GPIO 输出 |
| 8 | P705 | BIN1 | GPIO 输出 |
| 10 | P709 | BIN2 | GPIO 输出 |
| 12 | P710 | PWMB（GPT11 GTIOC11B） | 输出 PWM 20 kHz |
| 14 | P615 | STBY | GPIO 输出，高有效 |
| 16 | P007 | 2B（右编码器 B） | IRQ28 |
| 18 | P008 | 2A（右编码器 A） | IRQ12-DS |
| 20 | P009 | 1B（左编码器 B） | IRQ13-DS |
| 22 | P012 | 1A（左编码器 A） | IRQ15 |

- TB6612 控制口 H1 从上到下：`PWMB, BIN2, BIN1, STBY, AIN1, AIN2, PWMA`；编码器口 H2 从上到下：`2B, 2A, 1B, 1A, GND, 5V`，其中 **H2 的 5V 不接**，GND 接底板 GND。编码器 3V3/GND 由电机 6Pin 线带入（上电前用万用表确认编码器 A/B 高电平 ≈3.3 V）。
- 方向逻辑：IN1=1,IN2=0 正转；IN1=0,IN2=1 反转；IN1=IN2=0 滑行；IN1=IN2=1 刹车；PWM 20 kHz，代码死区 5%、上限 90%。
- **实测映射**：TB6612 通道 A（PWMA/AIN/GPT10/P408）= **右轮**，通道 B（PWMB/BIN/GPT11/P710）= **左轮**；两轮前进时编码器计数都递减。已在 `motor.c` 的 `s_ch` 表与 `encoder.c` 回调映射/sign 里处理（左=2A/2B，右=1A/1B，`ENCODER_LEFT_SIGN=-1`、`ENCODER_RIGHT_SIGN=-1`，`MOTOR_LEFT_SIGN=1`、`MOTOR_RIGHT_SIGN=-1`）。换插头需同步改回。

### 2.3 双电源
- 主控：充电宝 5 V → `USB_SLAVE` Type-C。
- 驱动：7.4 V 2S 锂电池 → TB6612 模块 J8（4.5–15 V），SW1 开关；模块自带 5V/3.3V 输出**一律不接 RA8P1**。
- **共地**：电池负极 ↔ 驱动板 GND 排针 ↔ RA8P1 底板 GND（5V/3.3V 电源口的 GND 是同一张地网，等效）。先开主控再开驱动 SW1；急停先断 SW1。

### 2.4 板载陀螺仪 QMI8658A（U5）
- 原理图：**SDO/SA0 与 CS 均接 VCC3.3**（I2C 模式），SDA0_A=P409、SCL0_A=P410（IIC0）。
- 驱动：`BSP/IIC/myiic.c`（IIC0 `g_i2c_master0`，DTC 子模块 `g_transfer_imu_tx/rx`）+ `BSP/QMI8658A`（官方 26 例程）+ `BSP/GYRO/gyro.c`。
- `gyro_init()`：先按配置地址 0x6A 初始化，失败自动 `R_IIC_MASTER_SlaveAddressSet(0x6B)` 重试；**约 2~3 s**（含驱动内 `qmi8658_calibration()` 2 s 延时 + 140 次采样），期间必须静止。成功后 `gyro_update()` 在 200 Hz 循环读 Z 轴角速度（驱动已换算 rad/s，左转为正）。
- 方向反了：改 `BSP/GYRO/gyro.h` 的 `GYRO_Z_SIGN = -1`。
- 陀螺仪失败不会卡死：打 `gyro init failed, fallback to wheel odometry`，状态机退回编码器里程计（`FIND_GOAL` 用 560° 阈值补偿打滑）。

---

## 3. 软件环境（本机）

- e2 studio：`D:\Renesas\RA\e2studio_v2025-12_fsp_v6.4.0\eclipse\e2studio.exe`，FSP 6.4.0，工具链 **LLVM for ARM**（clang，不是 GCC）。
- Renesas Flash Programmer：`D:\Renesas\RFP\Programming Tools\Renesas Flash Programmer V3.24`；已建工程 `01_firmware/rfp/27_dvp_camera/27_dvp_camera.rpj`。
- 串口助手：`D:\正点原子\【正点原子】DNRA8P1开发板\5，软件资料\1，软件\2，其他小工具\串口调试助手\XCOM（正点原子推荐）\XCOM V2.7.exe`。
- Python：`C:\Users\junlin\AppData\Local\Programs\Python\Python313\python.exe`。已装：numpy、PIL、OpenCV 5.0.0、torch、ultralytics 8.4、onnx/onnxruntime、**tensorflow-cpu 2.22.1 + tf_keras**、onnx2tf、**ethos-u-vela 5.3.0**。**没有 ffmpeg**。
- 工作空间 `01_firmware/workspace` 已注册 `27_dvp_camera`、`28_dvp_record`、`31_fatfs`、**`40_pingpong_car`**。
- 路径一律英文/数字/下划线；文档正文可中文。

---

## 4. 固件工程矩阵（`01_firmware/projects/`）

| 工程 | 角色 | 状态 | 备注 |
|---|---|---|---|
| `27_dvp_camera` | 无 LCD 采集验证（OV5640 → CEU → SDRAM，串口打 fps/px） | 已验证，`fps=14~15` | 含完整 OV5640 对焦/画质调优序列，训练数据即此设置 |
| `28_dvp_record` | 采集 + TF 卡存 `0:/rec_XXXX.raw` | 已验证（390 帧 / 299 MB / ~12 fps） | 录像基线，**不要在这里再改功能** |
| `31_fatfs` | 无 LCD 的 TF 卡/FatFs 验证 | 已验证 | 仅参考 |
| `40_pingpong_car` | **总工程（今后所有新功能都写这里）** | 已烧录验证：摄像头+NPU 检测+追球+找门盲转可跑；陀螺仪工作正常 | 从 28 复制；保留相机/FATFS/SDHI 代码 |

### 4.1 `40_pingpong_car` 模块结构
- **继承自 28**：`BSP/CAMERA`（`ov5640.c/h`、`cam_iic.c/h`，SCI0 I2C P602/P603）、`BSP/SD`、`BSP/UART`、`BSP/KEY`、`BSP/RGBLCD`（未用）、`FATFS/`、`ra/fsp` 的 `r_ceu/r_dmac/r_drw/r_dtc/r_glcdc/r_ioport/r_sci_b_i2c/r_sci_b_uart/r_sdhi`。
- **FSP 新增组件**：`r_gpt`、`r_icu`、`r_iic_master`、`rm_ethosu`、`arm.ethosu.core.driver`；驱动在 `ra/fsp/src/{r_gpt,r_icu,r_iic_master,rm_ethosu}`、`ra/npu/ethos-u-core-driver`。
- **FSP 生成实例**：
  - GPT：`g_timer_pwm_a`（ch10，20 kHz，GTIOC10A/P408，右轮）、`g_timer_pwm_b`（ch11，20 kHz，GTIOC11B/P710，左轮）；
  - ICU：`g_ext_irq_enc_1a`(ch15,P012)、`g_ext_irq_enc_1b`(ch13,P009)、`g_ext_irq_enc_2a`(ch12,P008)、`g_ext_irq_enc_2b`(ch28,P007)，双沿，优先级 12；
  - IIC：`g_i2c_master0`（IIC0，100 kHz，slave 0x6A，P409/P410，DTC `g_transfer_imu_tx/rx`，回调 `i2c_master_callback`）；
  - NPU：`g_rm_ethosu0` / `g_ethosu0`（IRQ 17，`secure_enable=1, privilege_enable=1`）；
  - GPIO：PB00/PB02/P705/P709/P615 输出低；P007/P008/P009/P012 IRQ 上拉。
- **`BSP/` 模块**：
  - `MOTOR/motor.{c,h}`：`motor_init/enable/disable/set(left,right)/stop/brake`，指令 -1000~+1000，duty=|cmd|/10 %，死区 5%、上限 90%，`s_ch` 表映射左→通道 B、右→通道 A。
  - `ENCODER/encoder.{c,h}`：4 路 ICU 回调 4 倍频计数，`encoder_update()` 用 DWT 算 counts/s，`encoder_get_count/get_speed(id)`。
  - `CHASSIS/chassis.{c,h}`：`chassis_init/drive/spin/stop/brake`。
  - `ODOM/odometry.{c,h}`：`g_odom`（left/right_cps、v_mps、w_radps、theta_rad、dt_s），左转为正。
  - `CTRL/speed_ctrl.{c,h}`：双轮 PI（Kp=0.030 %/(cps)、Ki=0.400、积分限幅 ±60%、duty ±90%、目标斜率 2500 cps/s²）；`speed_ctrl_set_velocity(v_mps, w_radps)`。
  - `STATE/state_machine.{c,h}`：状态 `INIT / SEARCH_BALL / TRACK_BALL / CAPTURED / FIND_GOAL / GOAL_LOST / APPROACH_GOAL / BACKOFF_GOAL / GOAL_FOUND`；`sm_cmd_start_search/captured/reset/ball_observation`；阈值宏见第 8 节。
  - `AI/ball_detector.{c,h}`：RGB565 800×480 → letterbox 320（上下 pad 64，灰 114）→ int8（`pixel-128`）→ `ball_model_run` → 解码 2100 候选（score scale 1/256、box scale 2.0513、逆变换 x×2.5、(y-64)×2.5）→ 阈值 0.35、NMS 0.45 → top-1 框 `x1/y1/x2/y2/cx/cy/score/found`。
  - `AI/model/`：`ball_model_data.c`（权重 551,536 B）、`ball_command_stream.c`（29,704 B，Vela u55-256 指令流，首 16 字节含 `0x08 0x30 0x00 0x00` = cfg 0x3008）、`ball_invoke.c`（arena 1,220,800 B，base_addrs 6 个：weights、arena、arena、input@409600、scores@0、boxes@78400）、`ball_model.c`、`ball_tensors.c`。由 `02_pc/scripts/generate_ethosu_model_c.py` 从 Vela npz 生成。
  - `GYRO/gyro.{c,h}`：`gyro_init/update/get_yaw_rad/get_wz_radps/reset_yaw/is_ok`，`GYRO_Z_SIGN=1`。
  - `IIC/myiic.{c,h}`：`myiic_init` + 读写封装；**已修超时死循环**（20 ms 超时返回 `FSP_ERR_TIMEOUT`，ABORTED 返回 `FSP_ERR_ABORTED`，首次错误 `log_e`）。
  - `QMI8658A/`：官方驱动（`qmi8658a.c/h`、`imu.c/h`），未改。
  - `LOG/event_log.{c,h}`：TF 卡 `0:/pingpong_events.csv`，`event_log_init/event/close/is_enabled`，无卡或拔卡自动禁用。
  - `ROBOT/robot_params.h`：`ENC_CPR=6000`（暂定，按 10cm→3~4cm 反推；手转一轮标定）、`WHEEL_RADIUS_M=0.0325`（直径 65 mm）、`WHEELBASE_M=0.135`（实测 13~14 cm）、`CTRL_FREQ_HZ=200`、`STARTUP_DELAY_ENABLE=1`、`STARTUP_DELAY_MS=5000`。
  - `src/hal_entry.c`：上电 `uart_init → chassis_init → odometry_init/speed_ctrl_init/sm_init → event_log_init → ov5640_init(+调优) → R_CEU_Open → g_rm_ethosu0.open → ball_detector_init → gyro_init → INIT 5 s → SEARCH_BALL`。主循环 200 Hz（odom → gyro_update → sm_update → speed_ctrl_update → key_scan），2 Hz 状态行，5 Hz `camera_ai_step()`（状态为 SEARCH/TRACK/FIND_GOAL/GOAL_LOST/APPROACH_GOAL/BACKOFF_GOAL 时）。串口 `s`=找球、`c`=模拟进球、`x`=停车；按键 KEY0(P003)=captured、KEY1(P005)=stop、KEY2(P010)=search。`AUTO_DEMO=0`、`USE_GYRO=1`。

### 4.2 资源占用（2026-12-28 18:27 构建 map，2 类模型）
- **MRAM（1 MB）**：用 834.5 KB，**剩约 189.5 KB**。
- **SRAM（链接区 1.83 MB）**：用 1.106 MB，**剩约 740 KB**；其中 NPU arena 约 1.12 MiB（1,146,608 B）。
- **SDRAM**：`s_camera_frame[2][800*480]` = 1,536,000 B（双帧缓冲）。
- 改模型/加代码后务必重新 Build 看 map 是否溢出。

---

## 5. 烧录流程与踩过的坑

1. 按住 **BOOT 不松** → 按一下 **RESET** → 继续按住 BOOT；设备管理器出现 `RA USB Boot (CDC)(COMx)`。
2. RFP 工程 `01_firmware/rfp/27_dvp_camera/27_dvp_camera.rpj`：`Add/Remove Files` 加载 `01_firmware/projects/40_pingpong_car/Debug/40_pingpong_car.srec`，Command 默认 `Erase >> Program >> Verify`，**点一次 Start**，等 `Operation completed.`；松 BOOT，按 RESET。
3. 再点 Start 报 `E3000105` = 上次已成功断开，需重新 BOOT+RESET。`Interface : 2 wire UART` 是 USB Boot 固定叫法。
4. 编译 **0 errors 即成功**，warning 不用管。**改了 `configuration.xml` 必须双击它点 `Generate Project Content` 再 Build**；只改 `.c/.h` 直接 Build（不要先 Clean）。
5. 工程复制改名要同步改 `.project` 的 `<name>` 和 `.launch` 文件名。
6. **NPU 坑**：模型必须用 Vela `--accelerator-config ethos-u55-256` 编译，命令流 optimizer config 字必须是 **0x3008**（macs_per_cc=8=256 MAC、shram=48 KB）；用 `ethos-u55-128` 会得到 0x1807，驱动 `ethosu_dev_verify_optimizer_config()` 校验失败，`ethosu_invoke_v3` 返回非 0 → 固件 `rc=-2`。FSP rm_ethosu 的 `LOG_ERR` 默认关闭，看不到驱动报错，只能看返回码。
   - Vela 5.3 重编命令（本机）：
     `python -m ethosu.vela --accelerator-config ethos-u55-256 --system-config Ethos_U55_High_End_Embedded --memory-mode Sram_Only --optimise Performance --output-format raw --output-dir 04_ai/exports/v1_tinyw07/deploy_u55_256 04_ai/exports/v1_tinyw07/pingpong_tinyw07_320_ioint8.tflite`
   - 然后 `python 02_pc/scripts/generate_ethosu_model_c.py <npz> 01_firmware/projects/40_pingpong_car/BSP/AI/model`。
   - 官方 42_5 日志里的 RA8P1 配置是 `--system-config RA8P1 --memory-mode Sram_Only --accelerator-config ethos-u55-256`（`system_config.ini` 在 Renesas AI 工具包里，本机没有；用内置 `Ethos_U55_High_End_Embedded` 替代，驱动校验只比较 product/macs_per_cc/cmd_stream_version/custom_dma 与 arch 主/次版本，已一致）。
7. **相机坑**：40 曾漏掉 27/28 的对焦/画质调优序列，导致画面虚/暗、检测分数低；已补回。`ov5640_outsize_set` 前必须保证宽高（40 直接传 800/480 参数）。
8. **IIC 坑**：`myiic.c` 原等待函数无超时退出，I2C 失败会卡死整个启动；已修。IIC 0x6A 失败自动试 0x6B。
9. **printf 不可用**：FSP 驱动里的 `LOG_ERR`/`printf` 不接到 UART，调试只能用项目 `log_i/log_e/log_d`（`BSP/UART/uart.c`，`uart_printf` 用 vsnprintf，**不支持 `%f`**，日志里用整数格式）。
10. **串口命令/按键**：XCOM 勾“发送新行”；下地不接串口时看 TF 卡 `0:/pingpong_events.csv`。

### 5.1 每次改代码后用户要做的操作（固定约定）
| 改动类型 | Generate | Build | 烧录 |
|---|---|---|---|
| 只改 `BSP/`、`src/` 下 `.c/.h`（含参数宏） | ❌ | ✅ `Build Project` | ✅ |
| 改了 `configuration.xml`（组件/模块/引脚/实例名） | ✅ `Generate Project Content` | ✅ | ✅ |
| 只改 PC 脚本、文档、数据、模型文件 | — | — | —（但若换了 `BSP/AI/model` 下的 C 数组要 Build+烧录） |

烧录固定步骤：按住 BOOT 不松 + 按一下 RESET → RFP 选 `Debug\40_pingpong_car.srec` → 点一次 Start 等 `Operation completed.` → 松 BOOT 按 RESET → XCOM（CH343，115200）。回复用户结尾必须写明本次要不要 Generate。

---

## 6. 摄像头采集 / 录像已验证细节

- OV5640 ID `0x5640`；CEU 800×480 RGB565（768000 B/帧，小端 RGB565）；27 约 14~15 fps，28 写 TF 卡约 12 fps。
- 训练数据（27/28）相机初始化序列（40 已恢复一致）：
  `ov5640_init() → ov5640_rgb565_mode() → ov5640_focus_init() → light_mode(0) → color_saturation(3) → brightness(4) → contrast(3) → sharpness(33) → focus_constant() → outsize_set(4,0,800,480)`
- 原始录像格式：纯帧拼接 `rec_XXXX.raw`，无文件头，`800×480×2`，帧率按实测填 12 或 15。
- 已保存 `03_data/raw/rec_0001.raw`（390 帧）+ `rec_0001.mp4`（镜头朝天验证片）。
- 电脑工具 `02_pc/tools/raw_to_png.py`（导单帧 PNG）、`pick_zones.py`（点 ENTRY/BOX 顶点存 `zones.json` + 预览图；**尚未标定**）。
- 不能用串口实时看画面；量区域用“录 1–2 s → 导 PNG → 点坐标”。
- SD 首次偶尔 `40001` 重试后 OK。
- 帧率限制：传感器当前配置约 15 fps + TF 写卡 ~9 MB/s；未做提速。

---

## 7. 模型与数据现状

- 当前部署模型：`04_ai/weights/best_pingpong_yolov8tiny_w07_320.pt`（自训 v2，自定义 `04_ai/cfgs/yolov8n_tinyw07.yaml`：width 0.07、depth 0.33；454,855 参数；1 类 `pingpong`；320 输入；250 epochs batch 32；val 90 张 P0.906 / R0.982 / mAP50 0.976 / mAP50-95 0.788）。
- 队友原模型 `best_pingpong_yolov8n_320.pt`（3.14M 参数、6.48 MB）**已淘汰**（int8 ≈3 MB 放不进 1 MB MRAM），仅留作对照。
- 数据集：`03_data/datasets/v1_pingpong`（train 120=rec_0008+0009，val 90=rec_0010；59 球框）；原始标注 `03_data/annotated/20261227_pingpong/`（210 帧，单类 pingpong，161 框 + 49 空帧）。
- 导出产物（`04_ai/exports/v1_tinyw07/`）：
  - `pingpong_tinyw07_320.onnx`（单输出 [1,5,2100]，旧）、`pingpong_tinyw07_320_2out.onnx`（拆 boxes/scores）
  - `pingpong_tinyw07_320_float32.tflite`（1.86 MB）、`pingpong_tinyw07_320_int8.tflite`（592,136 B，输入 int8、输出 float，PC 验证用）
  - `pingpong_tinyw07_320_ioint8.tflite`（591,856 B，输入/输出全 int8，Vela 输入）
  - `deploy_u55_256/*.npz` + summary（**当前使用**，Vela u55-256，cmd 29,704 B、权重 551,536 B、scratch 1,220,800 B）
  - `deploy_u55/vela_u55/` 是旧的 u55-128 产物，**已废弃**，勿再用。
- int8 精度（val 90 张/59 框，score 0.35）：P0.836 / R0.949（float 版 P0.853/R0.983 @0.25）。板端 `BALL_CONF_THRESHOLD=0.35`。
- 量化关键坑：YOLOv8 默认单输出把框坐标(0~500 px)和 score(0~1)拼一起，整型量化后单一 scale 把 score 压成 0；必须拆成 `boxes [1,4,2100]` + `scores [1,1,2100]`（2 类时 `[1,2,2100]`）。
- `goal` 类已完成标注/训练/量化/板端接入；2 类交付包已归档到 `05_archive/incoming_2cls_20261228/`，给队友的重训包在 `05_archive/outgoing_retrain_2cls_20261227/`（原 `06_incoming`/`06_outgoing` 已归并删除）。

---

## 8. 当前运行逻辑（已实现）

### 8.1 状态机（`BSP/STATE/state_machine.c`）
```
INIT --5s(STARTUP_DELAY)--> SEARCH_BALL (0.41 rad/s 原地左转，每满 360° 打日志)
   │  检测到球
   v
TRACK_BALL (视觉 P 跟踪: x_err=cx-400; ω=clamp(-0.00127*x_err, ±0.41 rad/s);
             |x_err|>80px 时 v=0.011 m/s 只转，否则 v=0.063 m/s 前进；丢 4 帧 -> SEARCH_BALL)
   │  cy>=390 连续 3 帧 + 至少一次向下移动(cy或y2增≥2px)，且不在侧边 -> 入框候选
   │  候选后连续 2 帧检测不到球
   v
CAPTURED (停 0.5 s) --> FIND_GOAL (0.56 rad/s 原地左转，起步 0.8 s 线性缓加速；450° 陀螺仪真实转角，或 560° 里程计兜底；20 s 超时)
                           │  看到 goal(class1)
                           v
                         APPROACH_GOAL (按 goal_cx 对准，|x_err|>60px 时 v=0.0063 m/s，否则 v=0.021 m/s)
                           │  goal_y2>=420 连续 3 帧
                           v
                         BACKOFF_GOAL (后退 10 cm 里程计闭环，-0.060 m/s 即 -6 cm/s，6 s 超时)
                           │  后退完成后停稳；球+goal 同帧累计 2 帧（含后退过程）→ GOAL_FOUND
                           │  5 s 未同框 → GOAL_LOST → 1 s 后自动 SEARCH_BALL 重试
                           v
                         GOAL_FOUND (speed_ctrl_reset + 目标 0，彻底停车，最终状态)
```
- **找球优先**：`FIND_GOAL` / `GOAL_LOST` / `APPROACH_GOAL` 期间 5 Hz 检测仍在跑；只要连续 2 帧检测到球（不再要求 `cy<390`），立即切 `TRACK_BALL` 重追（日志 `ball escaped box...`，事件 `RECATCH`）。
- **找门失败**：转满 450°（里程计 560°）或 20 s 超时 → `GOAL_LOST`（停 1 s 后自动回 `SEARCH_BALL`）。
- **侧向出界拒绝**：球框 `x1<=40` 或 `x2>=759`，或距左右边 120 px 内向外移动 → 不形成入框候选，判侧向丢失回 `SEARCH_BALL`。
- **候选取消**：候选期间 `cy` 比上一帧小超过 8 px（上弹）、或球回到画面内侧（`cy<390` 且非侧边）。
- 入框判定阈值目前都是**占位值**，需按相机安装位置标定（用户反馈会提前触发，见第 0 节）。
- `TRACK_BALL` 丢失判定：非候选状态连续 4 帧检测不到 → 回 `SEARCH_BALL`。

### 8.2 调参入口（全部是宏，改完 Build+烧录即可）
| 目的 | 文件 | 宏（当前值） |
|---|---|---|
| 找球/找门转速 | `BSP/STATE/state_machine.h` | `SEARCH_BALL_W=0.41`、`FIND_GOAL_W=0.56`、`FIND_GOAL_RAMP_S=0.8` |
| 找门结束条件 | 同上 | `FIND_GOAL_FULL_RAD=450°`、`FIND_GOAL_FULL_RAD_ODOM=560°`、`FIND_GOAL_TIMEOUT_S=20` |
| 找门失败回找球 | 同上 | `GOAL_LOST_HOLD_S=1.0`、`GOAL_LOST_AUTO_SEARCH=1` |
| 追踪控制 | 同上 | `TRACK_X_DEADBAND_PX=80`、`TRACK_X_KP_RADPS_PX=0.00127`、`TRACK_W_SIGN=-1`、`TRACK_W_MAX_RADPS=0.41`、`TRACK_V_ALIGN_MPS=0.011`、`TRACK_V_APPROACH_MPS=0.063`、`TRACK_LOST_CONFIRM_FRAMES=4` |
| 找球优先 | 同上 | `BALL_ESCAPE_CONFIRM_FRAMES=2`（找门/对准阶段累计连续 2 帧见球即回 `TRACK_BALL`，无 `cy` 门槛） |
| 球门对准/后退 | 同上 | `GOAL_APPROACH_V_MPS=0.021`、`GOAL_APPROACH_V_ALIGN_MPS=0.0063`、`GOAL_APPROACH_W_MAX_RADPS=0.32`、`GOAL_APPROACH_X_KP_RADPS_PX=0.0011`、`GOAL_APPROACH_X_DEADBAND_PX=60`、`GOAL_NEAR_Y2=420`、`GOAL_NEAR_CONFIRM_FRAMES=3`、`GOAL_BACKOFF_V_MPS=-0.060`、`GOAL_BACKOFF_DIST_M=0.10`、`GOAL_BACKOFF_TIMEOUT_S=6.0`、`GOAL_VERIFY_TIMEOUT_S=5.0`、`GOAL_BOTH_CONFIRM_FRAMES=2` |
| 入框判定 | 同上 | `BALL_CAPTURE_CY_MIN=390`、`CONFIRM_FRAMES=3`、`LOST_CONFIRM_FRAMES=2`、`CY_JITTER=8`、`MIN_DOWN_STEP=2`、`SIDE_MARGIN_X=40`、`SIDE_APPROACH_X=120` |
| 轮速 PI | `BSP/CTRL/speed_ctrl.h` | `SPEED_KP=0.030`、`SPEED_KI=0.400`、`SPEED_INT_LIMIT=60`、`SPEED_RAMP_CPS_S=2500` |
| 底盘/启动延时 | `BSP/ROBOT/robot_params.h` | `ENC_CPR=6000`（暂定，手转一轮标定）、`WHEEL_RADIUS_M=0.0325`、`WHEELBASE_M=0.135`、`CTRL_FREQ_HZ=200`、`STARTUP_DELAY_MS=5000` |
| 检测阈值 | `BSP/AI/ball_detector.c` | `BALL_CONF_THRESHOLD=0.35`、`BALL_NMS_IOU=0.45` |
| 总开关 | `src/hal_entry.c` | `AUTO_DEMO=0`、`USE_GYRO=1`、AI 5 Hz、状态行 2 Hz |
| 方向符号 | `motor.h`/`encoder.h`/`gyro.h` | `MOTOR_LEFT_SIGN=1`、`MOTOR_RIGHT_SIGN=-1`、`ENCODER_LEFT_SIGN=-1`、`ENCODER_RIGHT_SIGN=-1`、`GYRO_Z_SIGN=1` |

### 8.3 事件日志（TF 卡）
- 文件 `0:/pingpong_events.csv`，格式 `time_ms,event,value`；上电即建/追加，写 `STARTUP`、`STATE`（每次状态切换）、`STATUS`（每 0.5 s：state/th/v/w）、`CAPTURE`（BOTTOM_CANDIDATE / CONFIRMED_BOTTOM_LOST / SIDE_EDGE_REJECT / SIDE_LOST_REJECT）、`RECATCH`、`GOAL`（SCAN_START / DETECTED / APPROACH / APPROACH_LOST / NEAR / BACKOFF / BACKOFF_DONE / BACKOFF_TIMEOUT / BOTH_IN_FRAME / VERIFY_FAIL / DELIVERED_STOP / TIMEOUT / BACK_TO_SEARCH）、`TRACK`（BALL_LOST）、`STOP`。
- 无卡或拔卡自动禁用并打一次 `log_w`，不影响运行；每 0.5 s 一次 `f_sync` 对控制环有几十 ms 抖动（无卡时无影响）。

### 8.4 待实现
- `FIND_GOAL` 已接入 goal 检测，看到 goal 进入 `APPROACH_GOAL`，根据 `goal_cx` 对准并前进。`goal_y2>=420` 连续 3 帧后进入 `BACKOFF_GOAL`，用里程计闭环后退 10 cm，停稳后等球和球门同框（后退过程与停稳后累计 2 帧）→ `GOAL_FOUND` 彻底停车；5 s 未同框 → `GOAL_LOST` → 1 s 后自动 `SEARCH_BALL` 重试。`APPROACH_GOAL` 尚无超时（风险见第 0 节 C）。
- ENTRY/BOX 多边形标定（`pick_zones.py`）替换 `cy>=390` 占位判定；可加 `y2` 贴底/居中/累计下降条件。
- 球位闭环（卡尔曼 + PD/LQR，先 1D 再 2D）；`ENC_CPR` 手转标定。

---

## 9. 官方例程复用关系（`D:\正点原子\【正点原子】DNRA8P1开发板\3，程序源码\`）

- 已用：`27_dvp_camera`（BSP/CAMERA）、`31_fatfs`（BSP/SD+FATFS）、`07_general_timer/07_2`（GPT PWM）、`04_key_exti`（ICU）、`26_qmi8658a`（QMI8658A 驱动 + myiic）、`42_1/42_2/42_5`（NPU/Ethos-U/模型转换参考；`42_5/conversion_results` 日志确认官方 Vela 用 `--system-config RA8P1 --memory-mode Sram_Only --accelerator-config ethos-u55-256`）。
- 用不上：`28_mipicsi` 及 MIPI 部分（摄像头是 DVP OV5640）、`36_video_player_project`（只做 AVI/MJPEG 回放，`recorder.c` 录 WAV）、`33_picture`。
- 本地没有电机/球位控制例程。

---

## 10. 待办（优先级从高到低）

1. ~~验证找球优先 + 二类模型 + 10 cm 后退 + 同框停车~~（2026-12-28 19:20 用户反馈已完成、功能圆满）。
2. **解决入框提前触发**：先确认相机安装角度能否覆盖框口；不能则按实际机位用 `pick_zones.py` 标 ENTRY/BOX 或收紧 `cy/y2` 阈值 + 居中/确认帧数（改 `state_machine.h`）。
3. **补充 `APPROACH_GOAL` 超时保护**（见第 0 节 C，10~15 s → `GOAL_LOST`）。
4. 精标 `ENC_CPR`（手转一圈看 `cnt` 变化，当前暂定 6000）；确认 `WHEELBASE_M`。
5. 球位闭环（卡尔曼/PD/LQR）、球门中心更精确对准；补多光照/多场景数据。
6. ESP32-S3 暂不接（后续可做 WiFi 遥测/图传/急停）。

---

## 11. 约定与禁忌

- **不改 `D:\正点原子`**；新功能只写 `40_pingpong_car`，27/28/31 作基线不动。
- **不往代码里堆注释/分割线横幅**；说明写文档。
- `hardware_config.json` 是硬件/引脚/软件参数唯一权威，改动必须同步；**本文件第 0 节与第 13 节变更日志同步更新**。
- 备份/旧文件放 `05_archive/` 带日期；原始数据只读；数据集/模型版本对应。
- 多个 AI 交替使用本机：改文件前看 mtime，避免覆盖对方正在改的文件；大文件只放 `03_data/04_ai/05_archive`。
- 用户不熟 e2 studio/RFP：一次只让用户做一件可验证的事，明确写要不要 Generate；先拿串口日志再下一步。
- 硬件基本不换（RA8P1 + ATK-MC5640 + TB6612 + 两轮编码器电机 + 充电宝/7.4 V 双电源）。

---

## 12. 关键文件索引

| 路径 | 内容 |
|---|---|
| `hardware_config.json` | 硬件/引脚/供电/FSP 实例/驱动 API/参数/状态机（权威） |
| `README.md` | 目录、当前状态、常用命令、改代码后操作 |
| `HANDOVER_AI.md` | 本交接文档（含变更日志） |
| `04_ai/MODEL_INFO.md` | 模型/数据/量化/Vela 更正说明 |
| `04_ai/exports/v2_tinyw07_2cls/deploy_u55_256/` | **当前** 二类 Vela u55-256 npz + summary |
| `02_pc/scripts/generate_ethosu_model_c.py` | npz → `BSP/AI/model` C 数组 |
| `02_pc/scripts/export_tflite_int8_2cls.py` | 二类 pt/onnx → 拆输出 → int8/ioint8 TFLite |
| `02_pc/tools/raw_to_png.py`, `pick_zones.py` | raw 导帧、标定 ENTRY/BOX |
| `05_archive/outgoing_retrain_2cls_20261227/retrain_2cls_20261227.zip` | 给队友的 2 类重训包（已归档） |
| `01_firmware/projects/40_pingpong_car/` | 总工程（当前全部功能） |
| `05_archive/40_ai_model_u55_128_wrong_cfg/` | 旧 u55-128 模型 C 数组备份（勿用） |
| `05_archive/40_hal_entry_motor_selftest.c.bak` 等 | 旧入口备份 |

---

## 13. 变更日志（新的加在最上面）

### 2026-12-28 20:45
- 清理 D 盘：`D:\Renesas_RFP_Projects`、`D:\Renesas_Workspace`、`D:\rfp_tree.txt` 已移入回收站（`D:\Renesas` 工具与 `D:\正点原子` 资料保留）。
- 项目内归并：`06_incoming`→`05_archive/incoming_2cls_20261228/`、`06_outgoing`→`05_archive/outgoing_retrain_2cls_20261227/`（空目录已删）；`28_dvp_record.zip`、`31_fatfs.zip`→`05_archive/duplicate_project_zips/`；`yolo11n.pt`、`yolo26n.pt`→`05_archive/unused_pretrained_weights/`；README/HANDOVER/hardware_config 路径已同步。

### 2026-12-28 19:20
- 用户实测反馈当前版本（18:57 代码）**功能圆满完成**：2 类模型检测、追球、进框、找门、对准、后退 10 cm、球和球门同框停车均正常。
- 仅同步文档：`HANDOVER_AI.md`（第 0/4/8/10/13 节）、`hardware_config.json`、`README.md`；代码未改动，无需重新烧录。

### 2026-12-28 18:50 ~ 18:57
- `robot_params.h`：`ENC_CPR 2112→6000`（实测 10cm 后退仅 3~4cm 反推，原值偏小约 2.8 倍）；所有速度宏按 2112/6000 换算为真实单位，保持原实际车速。
- 旋转翻倍：`SEARCH_BALL_W 0.41`、`FIND_GOAL_W 0.56`、`TRACK_W_MAX 0.41`、`TRACK_X_KP 0.00127`、`GOAL_APPROACH_W_MAX 0.32`、`GOAL_APPROACH_X_KP 0.0011`。
- 前进保持原实际速度：`TRACK_V_APPROACH=0.063`（原 0.180 实际仅约 1850 counts/s）、`TRACK_V_ALIGN=0.011`、`GOAL_APPROACH_V=0.021`、`GOAL_APPROACH_V_ALIGN=0.0063`；`GOAL_BACKOFF_V=-0.060`（真实 -6 cm/s），`GOAL_BACKOFF_TIMEOUT_S=6`。
- 终止/重试：`GOAL_FOUND` 与 `GOAL_LOST` 调用 `speed_ctrl_reset()` 清积分；同框确认后 `GOAL_FOUND` 彻底停止；未同框 5 s 超时 → `GOAL_LOST` → 1 s 后自动 `SEARCH_BALL` 重试（18:57 按用户要求恢复自动重试）。
- 电机实测满占空比约 6500–6600 counts/s；当前速度目标约 1111~1850 counts/s，约 28% 余量。
- 18:57 版本经用户 Build/烧录实测，19:20 反馈功能圆满完成。

### 2026-12-28 18:36
- `state_machine.{c,h}`：A/B：`APPROACH_GOAL` 也纳入球优先（连续 `BALL_ESCAPE_CONFIRM_FRAMES=2` 帧见球即回 `TRACK_BALL`），并去掉 `cy<390` 门槛。D：`BACKOFF_GOAL` 改为里程计闭环后退 `GOAL_BACKOFF_DIST_M=0.10 m`（-0.060 m/s，4 s 超时），去掉固定 `GOAL_BACKOFF_S`。
- 最终状态：后退完成后停稳，等同一帧 `found && goal_found` 连续 2 帧 → `GOAL_FOUND`（`BOTH_IN_FRAME`）；`GOAL_VERIFY_TIMEOUT_S=3 s` 未同框 → `GOAL_LOST`。
- 前进提速：`TRACK_V_APPROACH_MPS 0.090→0.180`、`TRACK_V_ALIGN_MPS 0.015→0.030`（`GOAL_APPROACH_*` 未动）。
- `hal_entry.c`：AI 运行状态加入 `SM_BACKOFF_GOAL`（同框确认需要检测）。
- 未执行 e2 studio Build 和烧录，等待用户编译反馈。C（`APPROACH_GOAL` 无超时）未改，原因见第 0 节。

### 2026-12-28 18:20
- `state_machine.{c,h}`：新增 `APPROACH_GOAL`、`BACKOFF_GOAL`。检测到 goal 后按 `goal_cx` 对准前进，`goal_y2>=420` 连续 3 帧后以 `-0.060 m/s` 后退 `0.90 s`，再进入 `GOAL_FOUND` 停车。
- `hal_entry.c`：`APPROACH_GOAL` 期间继续运行摄像头检测。
- 本次修改未执行 e² studio Build 和烧录，等待用户编译反馈。

### 2026-12-28 18:10
- `05_archive/incoming_2cls_20261228/交付完整包_2cls_ball_goal_v2.zip` 已完成 ONNX、全整型 int8 TFLite 和 Vela `ethos-u55-256 / Sram_Only` 转换。
- ONNX 输出为 `[1,6,2100]`，拆分为 `boxes [1,4,2100]` 与 `scores [1,2,2100]`。输入 scale 为 `1/255`、zero point 为 `-128`，boxes scale 为 `3.6289253`、zero point 为 `-111`，scores scale 为 `1/256`、zero point 为 `-128`。
- Vela 271 个算子全部落在 NPU，arena 约 1.12 MiB，权重存储约 533 KiB，估算推理时间约 12.8 ms，command stream optimizer config 为 `0x3008`。
- `generate_ethosu_model_c.py` 改为按输出通道识别 boxes 和 scores，修正新模型输出顺序与旧单类脚本不同的问题。
- `ball_detector` 增加 goal 检测结果，`state_machine` 增加 `GOAL_FOUND` 停车状态，`hal_entry` 增加 goal 日志。旧板端模型备份在 `05_archive/40_ai_model_before_2cls_20261228/`。
- PC 验证集 89 张，int8 `conf=0.35` 时 ball P/R 为 1.000/0.970，goal P/R 为 1.000/0.988。尚未由用户完成固件 Build、烧录和现场验证。

### 2026-12-28 14:25
- `hal_entry.c`：AI 检测运行状态扩到 SEARCH_BALL/TRACK_BALL/FIND_GOAL/GOAL_LOST。
- `state_machine.c/.h`：`FIND_GOAL` 起步 0.8 s 缓加速（`FIND_GOAL_RAMP_S`）；`FIND_GOAL/GOAL_LOST` 中检测到球（cy<390）立即 `TRACK_BALL`（`RECATCH`）；`GOAL_LOST` 1 s 后自动 `SEARCH_BALL`（`GOAL_LOST_HOLD_S`、`GOAL_LOST_AUTO_SEARCH`）。
- 未烧录验证。

### 2026-12-28 12:00~12:30
- `hal_entry.c`：补 OV5640 对焦/画质调优；`USE_GYRO=1`；状态行加 `gy=`；AI 失败日志 `rc=%d`。
- `BSP/AI/model/*`：Vela 重编 ethos-u55-256（cfg 0x3008），旧 u55-128 备份；`MODEL_INFO.md` 加更正。
- `state_machine.h`：速度调参（SEARCH 0.58、FIND 0.80、TRACK KP 0.0018/W_MAX 0.58/V_ALIGN 0.015/V_APPROACH 0.090）；加 `FIND_GOAL_TIMEOUT_S=20`、`FIND_GOAL_FULL_RAD_ODOM=560°`。
- `myiic.c`：修 `i2c_master_wait_event` 无超时死循环，加超时/ABORTED 返回与错误日志；`gyro.c`：0x6A 失败自动试 0x6B。
- 实测：陀螺仪工作、可正常追球；发现入框提前触发（待标定）。

### 2026-12-27 晚 ~ 2026-12-28 08:58（另一 AI）
- 小模型 v2 训练/量化/Vela/`BSP/AI` 接入、`event_log`、`STARTUP_DELAY`、状态机入框判定与 `TRACK_BALL` 跟踪、`hal_entry` 重写；08:58 构建成功。

### 2026-12-27 白天
- 采集/录像基线、电机/编码器/速度 PI/里程计/状态机初版、TF 卡验证、标注数据与模型 v1 整理。
