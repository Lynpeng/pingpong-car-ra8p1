#ifndef BALL_MODEL_H
#define BALL_MODEL_H
#include <stdbool.h>
#include <stdint.h>
int ball_model_init(void);
int ball_model_run(bool clean_outputs);
int8_t * ball_model_input(void);
int8_t * ball_model_scores(void);
int8_t * ball_model_boxes(void);
#endif
