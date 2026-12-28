#ifndef BALL_INVOKE_H
#define BALL_INVOKE_H
#include <stdbool.h>
#include <stdint.h>
extern uint8_t * ball_model_arena;
int ball_model_invoke(bool clean_outputs);
int8_t * ball_model_input_ptr(void);
int8_t * ball_model_scores_ptr(void);
int8_t * ball_model_boxes_ptr(void);
#endif
