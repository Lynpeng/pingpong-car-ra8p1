#include "ball_detector.h"
#include <stddef.h>
#include "model/ball_model.h"

#define BALL_CONF_THRESHOLD (0.35f)
#define BALL_NMS_IOU         (0.45f)
#define BALL_MAX_CANDIDATES  (32U)
#define BALL_INPUT_PAD       (114U)
#define BALL_BOX_SCALE       (3.628925323f)
#define BALL_SCORE_SCALE     (1.0f / 256.0f)
#define BALL_SCORE_ZERO_POINT (-128)
#define BALL_BOX_ZERO_POINT   (-111)

typedef struct
{
    float score;
    float x1;
    float y1;
    float x2;
    float y2;
} candidate_t;

static int8_t pixel_to_int8(uint8_t pixel)
{
    return (int8_t) ((int16_t) pixel - 128);
}

static uint8_t expand5(uint16_t value)
{
    return (uint8_t) ((value << 3U) | (value >> 2U));
}

static uint8_t expand6(uint16_t value)
{
    return (uint8_t) ((value << 2U) | (value >> 4U));
}

static void preprocess_rgb565(const uint16_t * frame)
{
    int8_t * input = ball_model_input();
    for (uint32_t y = 0U; y < BALL_MODEL_SIZE; y++)
    {
        for (uint32_t x = 0U; x < BALL_MODEL_SIZE; x++)
        {
            uint8_t r = BALL_INPUT_PAD;
            uint8_t g = BALL_INPUT_PAD;
            uint8_t b = BALL_INPUT_PAD;
            if ((y >= 64U) && (y < 256U))
            {
                uint32_t sx = (x * BALL_CAMERA_WIDTH) / BALL_MODEL_SIZE;
                uint32_t sy = ((y - 64U) * BALL_CAMERA_HEIGHT) / 192U;
                if (sx >= BALL_CAMERA_WIDTH) sx = BALL_CAMERA_WIDTH - 1U;
                if (sy >= BALL_CAMERA_HEIGHT) sy = BALL_CAMERA_HEIGHT - 1U;
                uint16_t p = frame[sy * BALL_CAMERA_WIDTH + sx];
                r = expand5((uint16_t) ((p >> 11U) & 0x1FU));
                g = expand6((uint16_t) ((p >> 5U) & 0x3FU));
                b = expand5((uint16_t) (p & 0x1FU));
            }
            uint32_t o = (y * BALL_MODEL_SIZE + x) * 3U;
            input[o + 0U] = pixel_to_int8(r);
            input[o + 1U] = pixel_to_int8(g);
            input[o + 2U] = pixel_to_int8(b);
        }
    }
}

static float iou(const candidate_t * a, const candidate_t * b)
{
    float x1 = (a->x1 > b->x1) ? a->x1 : b->x1;
    float y1 = (a->y1 > b->y1) ? a->y1 : b->y1;
    float x2 = (a->x2 < b->x2) ? a->x2 : b->x2;
    float y2 = (a->y2 < b->y2) ? a->y2 : b->y2;
    float iw = x2 - x1;
    float ih = y2 - y1;
    if ((iw <= 0.0f) || (ih <= 0.0f)) return 0.0f;
    float inter = iw * ih;
    float aa = (a->x2 - a->x1) * (a->y2 - a->y1);
    float ab = (b->x2 - b->x1) * (b->y2 - b->y1);
    return inter / (aa + ab - inter + 1.0e-6f);
}

static float clampf(float value, float low, float high)
{
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

static void insert_candidate(candidate_t * list, uint32_t * count, const candidate_t * item)
{
    uint32_t n = *count;
    if (n < BALL_MAX_CANDIDATES)
    {
        list[n++] = *item;
        *count = n;
    }
    else if (item->score <= list[n - 1U].score)
    {
        return;
    }
    else
    {
        list[n - 1U] = *item;
    }
    for (uint32_t i = n - 1U; i > 0U; i--)
    {
        if (list[i].score <= list[i - 1U].score) break;
        candidate_t t = list[i];
        list[i] = list[i - 1U];
        list[i - 1U] = t;
    }
}

static bool select_best_candidate(const int8_t * scores,
                                  const int8_t * boxes,
                                  uint32_t class_id,
                                  candidate_t * selected)
{
    candidate_t candidates[BALL_MAX_CANDIDATES];
    uint32_t count = 0U;

    for (uint32_t i = 0U; i < 2100U; i++)
    {
        uint32_t score_index = class_id * 2100U + i;
        float score = ((float) ((int16_t) scores[score_index] - BALL_SCORE_ZERO_POINT)) * BALL_SCORE_SCALE;
        if (score < BALL_CONF_THRESHOLD) continue;

        float cx = ((float) ((int16_t) boxes[i] - BALL_BOX_ZERO_POINT)) * BALL_BOX_SCALE;
        float cy = ((float) ((int16_t) boxes[2100U + i] - BALL_BOX_ZERO_POINT)) * BALL_BOX_SCALE;
        float w = ((float) ((int16_t) boxes[4200U + i] - BALL_BOX_ZERO_POINT)) * BALL_BOX_SCALE;
        float h = ((float) ((int16_t) boxes[6300U + i] - BALL_BOX_ZERO_POINT)) * BALL_BOX_SCALE;
        candidate_t c = { score, cx - w * 0.5f, cy - h * 0.5f, cx + w * 0.5f, cy + h * 0.5f };
        c.x1 = c.x1 * 2.5f;
        c.x2 = c.x2 * 2.5f;
        c.y1 = (c.y1 - 64.0f) * 2.5f;
        c.y2 = (c.y2 - 64.0f) * 2.5f;
        insert_candidate(candidates, &count, &c);
    }

    for (uint32_t i = 0U; i < count; i++)
    {
        bool suppressed = false;
        for (uint32_t j = 0U; j < i; j++)
        {
            if (iou(&candidates[i], &candidates[j]) > BALL_NMS_IOU)
            {
                suppressed = true;
                break;
            }
        }
        if (!suppressed)
        {
            *selected = candidates[i];
            return true;
        }
    }
    return false;
}

static void store_candidate(float * score,
                            bool * found,
                            int16_t * x1,
                            int16_t * y1,
                            int16_t * x2,
                            int16_t * y2,
                            int16_t * cx,
                            int16_t * cy,
                            const candidate_t * candidate)
{
    *found = true;
    *score = candidate->score;
    *x1 = (int16_t) clampf(candidate->x1, 0.0f, (float) BALL_CAMERA_WIDTH - 1.0f);
    *y1 = (int16_t) clampf(candidate->y1, 0.0f, (float) BALL_CAMERA_HEIGHT - 1.0f);
    *x2 = (int16_t) clampf(candidate->x2, 0.0f, (float) BALL_CAMERA_WIDTH - 1.0f);
    *y2 = (int16_t) clampf(candidate->y2, 0.0f, (float) BALL_CAMERA_HEIGHT - 1.0f);
    *cx = (int16_t) ((*x1 + *x2) / 2);
    *cy = (int16_t) ((*y1 + *y2) / 2);
}

void ball_detector_init(void)
{
    (void) ball_model_init();
}

int ball_detector_run_rgb565(const uint16_t * frame, ball_detection_t * detection)
{
    if ((NULL == frame) || (NULL == detection)) return -1;
    *detection = (ball_detection_t) {0};
    preprocess_rgb565(frame);
    if (0 != ball_model_run(true)) return -2;

    const int8_t * scores = ball_model_scores();
    const int8_t * boxes = ball_model_boxes();
    candidate_t selected;
    if (select_best_candidate(scores, boxes, BALL_CLASS_BALL, &selected))
    {
        store_candidate(&detection->score, &detection->found,
                        &detection->x1, &detection->y1,
                        &detection->x2, &detection->y2,
                        &detection->cx, &detection->cy, &selected);
    }
    if (select_best_candidate(scores, boxes, BALL_CLASS_GOAL, &selected))
    {
        store_candidate(&detection->goal_score, &detection->goal_found,
                        &detection->goal_x1, &detection->goal_y1,
                        &detection->goal_x2, &detection->goal_y2,
                        &detection->goal_cx, &detection->goal_cy, &selected);
    }
    return 0;
}
