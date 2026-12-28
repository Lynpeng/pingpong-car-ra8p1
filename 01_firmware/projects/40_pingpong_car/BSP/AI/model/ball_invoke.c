#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "common_data.h"
#include "ethosu_driver.h"
#include "ball_invoke.h"
#include "ball_model_data.h"
#include "ball_command_stream.h"

#define BALL_ARENA_SIZE 1146608u
#define BALL_INPUT_OFFSET 409600u
#define BALL_SCORE_OFFSET 0u
#define BALL_BOX_OFFSET 4208u
#define BALL_INPUT_SIZE 307200u
#define BALL_SCORE_SIZE 4200u
#define BALL_BOX_SIZE 8400u
#define BALL_SCRATCH_SIZE 1146608u
#define BALL_FAST_SCRATCH_SIZE 0u

__attribute__((aligned(16))) static uint8_t ball_arena_storage[BALL_ARENA_SIZE];
uint8_t * ball_model_arena = ball_arena_storage;

int8_t * ball_model_input_ptr(void) { return (int8_t *) (ball_arena_storage + BALL_INPUT_OFFSET); }
int8_t * ball_model_scores_ptr(void) { return (int8_t *) (ball_arena_storage + BALL_SCORE_OFFSET); }
int8_t * ball_model_boxes_ptr(void) { return (int8_t *) (ball_arena_storage + BALL_BOX_OFFSET); }

int ball_model_invoke(bool clean_outputs)
{
    uint64_t base_addrs[6] = {0};
    size_t base_sizes[6] = {0};
    if (clean_outputs)
    {
        memset(ball_arena_storage + BALL_SCORE_OFFSET, 0, BALL_SCORE_SIZE);
        memset(ball_arena_storage + BALL_BOX_OFFSET, 0, BALL_BOX_SIZE);
    }
    base_addrs[0] = (uint64_t) (uintptr_t) ball_model_data;
    base_sizes[0] = ball_model_data_size;
    base_addrs[1] = (uint64_t) (uintptr_t) ball_arena_storage;
    base_sizes[1] = BALL_SCRATCH_SIZE;
    base_addrs[2] = (uint64_t) (uintptr_t) ball_arena_storage;
    base_sizes[2] = BALL_FAST_SCRATCH_SIZE;
    base_addrs[3] = (uint64_t) (uintptr_t) (ball_arena_storage + BALL_INPUT_OFFSET);
    base_sizes[3] = BALL_INPUT_SIZE;
    base_addrs[4] = (uint64_t) (uintptr_t) (ball_arena_storage + 4208u);
    base_sizes[4] = 8400u;
    base_addrs[5] = (uint64_t) (uintptr_t) (ball_arena_storage + 0u);
    base_sizes[5] = 4200u;
    return ethosu_invoke_v3(&g_ethosu0, (uint8_t *) ball_command_stream,
                            (int) ball_command_stream_size, base_addrs, base_sizes, 6, NULL);
}
