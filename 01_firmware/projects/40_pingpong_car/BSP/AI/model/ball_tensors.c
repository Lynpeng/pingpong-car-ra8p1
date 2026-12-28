#include "ball_tensors.h"
const ball_tensor_info_t ball_tensors[3] = {
    { "input", 1, 307200, "INPUT", 409600 },
    { "boxes", 1, 8400, "OUTPUT", 4208 },
    { "scores", 1, 4200, "OUTPUT", 0 },
};
const size_t ball_tensors_count = 3;
