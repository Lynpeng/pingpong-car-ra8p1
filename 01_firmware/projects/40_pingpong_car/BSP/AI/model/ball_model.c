#include "ball_model.h"
#include "ball_invoke.h"

int ball_model_init(void) { return 0; }
int ball_model_run(bool clean_outputs) { return ball_model_invoke(clean_outputs); }
int8_t * ball_model_input(void) { return ball_model_input_ptr(); }
int8_t * ball_model_scores(void) { return ball_model_scores_ptr(); }
int8_t * ball_model_boxes(void) { return ball_model_boxes_ptr(); }
