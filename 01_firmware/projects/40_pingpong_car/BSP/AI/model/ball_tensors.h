#ifndef BALL_TENSORS_H
#define BALL_TENSORS_H
#include <stddef.h>
#include <stdint.h>
typedef struct { const char * name; uint32_t elem_size; uint32_t size; const char * kind; uint32_t offset; } ball_tensor_info_t;
extern const ball_tensor_info_t ball_tensors[3];
extern const size_t ball_tensors_count;
#endif
