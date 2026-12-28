#ifndef __STATE_MACHINE_H
#define __STATE_MACHINE_H

#include <stdbool.h>
#include <stdint.h>
#include "../AI/ball_detector.h"

typedef enum
{
    SM_INIT = 0,
    SM_SEARCH_BALL,
    SM_TRACK_BALL,
    SM_CAPTURED,
    SM_FIND_GOAL,
    SM_GOAL_LOST,
    SM_APPROACH_GOAL,
    SM_BACKOFF_GOAL,
    SM_GOAL_FOUND
} sm_state_t;

#define SEARCH_BALL_W       0.41f       /* rad/s, 约 23 deg/s (ENC_CPR 修正后, 实际转速为原 0.58 的 2 倍) */
#define FIND_GOAL_W         0.56f       /* rad/s, 约 32 deg/s (实际转速为原 0.80 的 2 倍) */
#define CAPTURED_HOLD_S     0.50f
#define FIND_GOAL_FULL_RAD  (2.0f * 3.14159265f + 1.5708f)  /* 360 + 90 度余量 (陀螺仪真实转角) */
#define FIND_GOAL_FULL_RAD_ODOM (9.774f) /* 陀螺仪不可用退回编码器里程计时用 560 度, 补偿打滑 */
#define FIND_GOAL_TIMEOUT_S 20.0f       /* 兜底超时: 陀螺仪方向接反或卡住时不至于无限转 */
#define FIND_GOAL_RAMP_S    0.8f        /* 找门起步缓加速时间, 减小甩出框内球 */
#define GOAL_LOST_HOLD_S    1.0f        /* GOAL_LOST 停留后自动重新找球 */
#define GOAL_LOST_AUTO_SEARCH 1U        /* 1=找球优先, 找不到门也回去找球; 0=停在 GOAL_LOST */
#define GOAL_APPROACH_V_MPS        (0.021f) /* 检测到球门后的保守前进速度(ENC_CPR 修正后实际约 2.1 cm/s) */
#define GOAL_APPROACH_V_ALIGN_MPS  (0.0063f) /* 未对准时的前进速度 */
#define GOAL_APPROACH_W_MAX_RADPS  (0.32f)
#define GOAL_APPROACH_X_KP_RADPS_PX (0.0011f)
#define GOAL_APPROACH_X_DEADBAND_PX (60)
#define GOAL_NEAR_Y2               (420) /* 球门框下沿进入画面下部后开始确认 */
#define GOAL_NEAR_CONFIRM_FRAMES   (3U)
#define GOAL_TRACK_LOST_FRAMES     (4U)
#define GOAL_BACKOFF_V_MPS         (-0.060f) /* ENC_CPR 修正后为真实 -6 cm/s */
#define GOAL_BACKOFF_DIST_M        (0.10f)  /* 后退 10 cm, 用编码器里程计闭环判断 */
#define GOAL_BACKOFF_TIMEOUT_S     (6.0f)   /* 后退超时兜底, 防止堵转时一直倒车 */
#define GOAL_VERIFY_TIMEOUT_S      (5.0f)   /* 后退完成后等待球和球门同框的超时 */
#define GOAL_BOTH_CONFIRM_FRAMES   (2U)     /* 连续多少帧球和球门同框才判定完成 */
#define BALL_ESCAPE_CONFIRM_FRAMES (2U)     /* 找门/对准阶段连续多少帧看到球才判定球逃出框 */
#define BALL_CAPTURE_CY_MIN (390)       /* 到达画面下沿的候选阈值，需按相机安装位置校准 */
#define BALL_CAPTURE_CONFIRM_FRAMES (3U)
#define BALL_CAPTURE_LOST_CONFIRM_FRAMES (2U) /* 到达下沿后连续消失才认定已进框 */
#define BALL_CAPTURE_CY_JITTER (8)      /* 允许检测框上下抖动的像素数 */
#define BALL_CAPTURE_MIN_DOWN_STEP (2)  /* 至少有一次向下移动才形成候选 */
#define BALL_CAPTURE_SIDE_MARGIN_X (40) /* 左右边缘拒绝区，像素 */
#define BALL_CAPTURE_SIDE_APPROACH_X (120) /* 侧向离开趋势的提前检测区 */
#define TRACK_CAMERA_CENTER_X (BALL_CAMERA_WIDTH / 2)
#define TRACK_X_DEADBAND_PX   (80)
#define TRACK_X_KP_RADPS_PX   (0.00127f) /* ENC_CPR 修正后, 实际转向响应为原 0.0018 的 2 倍 */
#define TRACK_W_SIGN          (-1.0f) /* 若实车左右修正相反，改为 +1.0f */
#define TRACK_W_MAX_RADPS     (0.41f)   /* ENC_CPR 修正后, 实际转速为原 0.58 的 2 倍 */
#define TRACK_V_ALIGN_MPS     (0.011f)  /* ENC_CPR 修正后, 实际速度与原 0.030 一致 */
#define TRACK_V_APPROACH_MPS  (0.063f)  /* ENC_CPR 修正后, 实际速度与原 0.180 一致(约 6.3 cm/s) */
#define TRACK_LOST_CONFIRM_FRAMES (4U)

void sm_init(void);
void sm_update(void);
sm_state_t sm_get_state(void);
const char * sm_state_name(sm_state_t st);

/* 视觉检测入口 */
void sm_cmd_start_search(void);
void sm_cmd_captured(void);
void sm_cmd_reset(void);
void sm_cmd_ball_observation(const ball_detection_t * detection);

#endif
