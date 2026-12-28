#ifndef BALL_DETECTOR_H
#define BALL_DETECTOR_H

#include <stdbool.h>
#include <stdint.h>

#define BALL_CAMERA_WIDTH  (800U)
#define BALL_CAMERA_HEIGHT (480U)
#define BALL_MODEL_SIZE    (320U)
#define BALL_CLASS_BALL    (0U)
#define BALL_CLASS_GOAL    (1U)
#define BALL_CLASS_COUNT   (2U)

typedef struct
{
    bool found;
    float score;
    int16_t x1;
    int16_t y1;
    int16_t x2;
    int16_t y2;
    int16_t cx;
    int16_t cy;

    /* 同一帧中球门类别的最佳检测结果。球字段保持原有接口不变。 */
    bool goal_found;
    float goal_score;
    int16_t goal_x1;
    int16_t goal_y1;
    int16_t goal_x2;
    int16_t goal_y2;
    int16_t goal_cx;
    int16_t goal_cy;
} ball_detection_t;

void ball_detector_init(void);
int ball_detector_run_rgb565(const uint16_t * frame, ball_detection_t * detection);

#endif
