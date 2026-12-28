#include "state_machine.h"
#include "../ROBOT/robot_params.h"
#include "../ODOM/odometry.h"
#include "../CTRL/speed_ctrl.h"
#include "../GYRO/gyro.h"
#include "../UART/uart.h"
#include "../LOG/event_log.h"
#include <stddef.h>
#include <stdint.h>

static sm_state_t s_state;
static float s_state_time;
static float s_search_angle;
static uint32_t s_capture_confirm;
static uint32_t s_capture_lost;
static bool s_capture_candidate;
static bool s_have_last_detection;
static ball_detection_t s_last_detection;
static bool s_downward_seen;
static bool s_side_exit_logged;
static bool s_side_exit_seen;
static uint32_t s_track_lost;
static bool s_have_goal_detection;
static ball_detection_t s_last_goal_detection;
static uint32_t s_goal_near_confirm;
static uint32_t s_goal_track_lost;
static float s_backoff_start_dist;
static bool s_backoff_done;
static float s_backoff_wait_s;
static uint32_t s_both_confirm;
static uint32_t s_ball_escape_confirm;

static void reset_capture_candidate(void)
{
    s_capture_confirm = 0U;
    s_capture_lost = 0U;
    s_capture_candidate = false;
    s_downward_seen = false;
}

static float yaw_rate(void)
{
    return gyro_is_ok() ? gyro_get_wz_radps() : g_odom.w_radps;
}

static float clampf(float value, float low, float high)
{
    if (value < low)
    {
        return low;
    }
    if (value > high)
    {
        return high;
    }
    return value;
}

static void track_ball_command(void)
{
    int32_t x_error;
    int32_t abs_error;
    float w_radps;
    float v_mps;

    if (!s_have_last_detection)
    {
        speed_ctrl_set_velocity(0.0f, 0.0f);
        return;
    }

    x_error = (int32_t) s_last_detection.cx - (int32_t) TRACK_CAMERA_CENTER_X;
    abs_error = (x_error < 0) ? -x_error : x_error;
    /* 图像 x 向右为正，机器人正角速度按当前底盘约定取反修正。 */
    w_radps = clampf(TRACK_W_SIGN * TRACK_X_KP_RADPS_PX * (float) x_error,
                     -TRACK_W_MAX_RADPS, TRACK_W_MAX_RADPS);
    v_mps = (abs_error > TRACK_X_DEADBAND_PX) ? TRACK_V_ALIGN_MPS : TRACK_V_APPROACH_MPS;
    speed_ctrl_set_velocity(v_mps, w_radps);
}

static void approach_goal_command(void)
{
    int32_t x_error;
    int32_t abs_error;
    float w_radps;
    float v_mps;

    if (!s_have_goal_detection)
    {
        speed_ctrl_set_velocity(0.0f, 0.0f);
        return;
    }

    x_error = (int32_t) s_last_goal_detection.goal_cx - (int32_t) TRACK_CAMERA_CENTER_X;
    abs_error = (x_error < 0) ? -x_error : x_error;
    w_radps = clampf(TRACK_W_SIGN * GOAL_APPROACH_X_KP_RADPS_PX * (float) x_error,
                     -GOAL_APPROACH_W_MAX_RADPS, GOAL_APPROACH_W_MAX_RADPS);
    v_mps = (abs_error > GOAL_APPROACH_X_DEADBAND_PX) ?
            GOAL_APPROACH_V_ALIGN_MPS : GOAL_APPROACH_V_MPS;
    speed_ctrl_set_velocity(v_mps, w_radps);
}

static void set_state(sm_state_t st)
{
    s_state = st;
    s_state_time = 0.0f;
    s_search_angle = 0.0f;
    reset_capture_candidate();
    s_have_last_detection = false;
    s_last_detection = (ball_detection_t) {0};
    s_side_exit_logged = false;
    s_side_exit_seen = false;
    s_track_lost = 0U;
    s_have_goal_detection = false;
    s_last_goal_detection = (ball_detection_t) {0};
    s_goal_near_confirm = 0U;
    s_goal_track_lost = 0U;
    s_backoff_start_dist = 0.0f;
    s_backoff_done = false;
    s_backoff_wait_s = 0.0f;
    s_both_confirm = 0U;
    s_ball_escape_confirm = 0U;
    if ((SM_GOAL_LOST == st) || (SM_GOAL_FOUND == st))
    {
        speed_ctrl_reset();
    }
    log_i("state -> %s\r\n", sm_state_name(st));
    event_log_event("STATE", sm_state_name(st));
    if (SM_FIND_GOAL == st)
    {
        log_i("goal detector active: in-place scan\r\n");
        event_log_event("GOAL", "SCAN_START");
    }
    else if (SM_APPROACH_GOAL == st)
    {
        log_i("goal detected, approach goal\r\n");
        event_log_event("GOAL", "APPROACH");
    }
    else if (SM_BACKOFF_GOAL == st)
    {
        s_backoff_start_dist = 0.5f * (g_odom.dist_l_m + g_odom.dist_r_m);
        log_i("goal near, back off %d cm then wait ball+goal in frame\r\n",
              (int) (GOAL_BACKOFF_DIST_M * 100.0f));
        event_log_event("GOAL", "BACKOFF");
    }
    else if (SM_GOAL_FOUND == st)
    {
        log_i("ball and goal in same frame, motors stopped\r\n");
        event_log_event("GOAL", "DELIVERED_STOP");
    }
}

void sm_init(void)
{
    s_state = SM_INIT;
    s_state_time = 0.0f;
    s_search_angle = 0.0f;
    reset_capture_candidate();
    s_have_last_detection = false;
    s_last_detection = (ball_detection_t) {0};
    s_side_exit_logged = false;
    s_side_exit_seen = false;
    s_track_lost = 0U;
    s_have_goal_detection = false;
    s_last_goal_detection = (ball_detection_t) {0};
    s_goal_near_confirm = 0U;
    s_goal_track_lost = 0U;
    s_backoff_start_dist = 0.0f;
    s_backoff_done = false;
    s_backoff_wait_s = 0.0f;
    s_both_confirm = 0U;
    s_ball_escape_confirm = 0U;
}

void sm_update(void)
{
    float dt = g_odom.dt_s;
    if (dt <= 0.0f)
    {
        return;
    }

    s_state_time += dt;

    switch (s_state)
    {
        case SM_INIT:
            speed_ctrl_set_velocity(0.0f, 0.0f);
            break;

        case SM_SEARCH_BALL:
            speed_ctrl_set_velocity(0.0f, SEARCH_BALL_W);
            s_search_angle += yaw_rate() * dt;
            if (s_search_angle >= (2.0f * ROBOT_PI_F))
            {
                s_search_angle = 0.0f;
                log_i("search_ball: 360 deg done, no ball\r\n");
            }
            break;

        case SM_TRACK_BALL:
            track_ball_command();
            break;

        case SM_CAPTURED:
            speed_ctrl_set_velocity(0.0f, 0.0f);
            if (s_state_time >= CAPTURED_HOLD_S)
            {
                set_state(SM_FIND_GOAL);
            }
            break;

        case SM_FIND_GOAL:
        {
            float full_rad = gyro_is_ok() ? FIND_GOAL_FULL_RAD : FIND_GOAL_FULL_RAD_ODOM;
            float ramp = s_state_time / FIND_GOAL_RAMP_S;

            if (ramp > 1.0f)
            {
                ramp = 1.0f;
            }
            speed_ctrl_set_velocity(0.0f, FIND_GOAL_W * ramp);
            s_search_angle += yaw_rate() * dt;
            if (s_search_angle >= full_rad)
            {
                set_state(SM_GOAL_LOST);
            }
            else if (s_state_time >= FIND_GOAL_TIMEOUT_S)
            {
                log_i("find_goal timeout, angle=%ld deg\r\n",
                      (long) (s_search_angle * 57.29578f));
                event_log_event("GOAL", "TIMEOUT");
                set_state(SM_GOAL_LOST);
            }
            break;
        }

        case SM_GOAL_LOST:
            speed_ctrl_set_velocity(0.0f, 0.0f);
#if GOAL_LOST_AUTO_SEARCH
            if (s_state_time >= GOAL_LOST_HOLD_S)
            {
                log_i("goal lost, search ball again\r\n");
                event_log_event("GOAL", "BACK_TO_SEARCH");
                set_state(SM_SEARCH_BALL);
            }
#endif
            break;

        case SM_APPROACH_GOAL:
            approach_goal_command();
            break;

        case SM_BACKOFF_GOAL:
            if (!s_backoff_done)
            {
                float now_dist = 0.5f * (g_odom.dist_l_m + g_odom.dist_r_m);
                float travel = s_backoff_start_dist - now_dist;

                if (travel >= GOAL_BACKOFF_DIST_M)
                {
                    s_backoff_done = true;
                    s_backoff_wait_s = 0.0f;
                    speed_ctrl_set_velocity(0.0f, 0.0f);
                    log_i("backoff done: %d cm, wait ball+goal in frame\r\n",
                          (int) (travel * 100.0f));
                    event_log_event("GOAL", "BACKOFF_DONE");
                    if (s_both_confirm >= GOAL_BOTH_CONFIRM_FRAMES)
                    {
                        log_i("ball and goal already in same frame during backoff\r\n");
                        event_log_event("GOAL", "BOTH_IN_FRAME");
                        set_state(SM_GOAL_FOUND);
                    }
                }
                else if (s_state_time >= GOAL_BACKOFF_TIMEOUT_S)
                {
                    log_i("backoff timeout, travel=%d cm\r\n", (int) (travel * 100.0f));
                    event_log_event("GOAL", "BACKOFF_TIMEOUT");
                    set_state(SM_GOAL_LOST);
                }
                else
                {
                    speed_ctrl_set_velocity(GOAL_BACKOFF_V_MPS, 0.0f);
                }
            }
            else
            {
                speed_ctrl_set_velocity(0.0f, 0.0f);
                s_backoff_wait_s += dt;
                if (s_backoff_wait_s >= GOAL_VERIFY_TIMEOUT_S)
                {
                    log_i("ball and goal not in same frame after backoff, retry search\r\n");
                    event_log_event("GOAL", "VERIFY_FAIL");
                    set_state(SM_GOAL_LOST);
                }
            }
            break;

        case SM_GOAL_FOUND:
            speed_ctrl_set_velocity(0.0f, 0.0f);
            break;

        default:
            speed_ctrl_set_velocity(0.0f, 0.0f);
            break;
    }
}

sm_state_t sm_get_state(void)
{
    return s_state;
}

const char * sm_state_name(sm_state_t st)
{
    switch (st)
    {
        case SM_INIT:        return "INIT";
        case SM_SEARCH_BALL: return "SEARCH_BALL";
        case SM_TRACK_BALL:  return "TRACK_BALL";
        case SM_CAPTURED:    return "CAPTURED";
        case SM_FIND_GOAL:   return "FIND_GOAL";
        case SM_GOAL_LOST:   return "GOAL_LOST";
        case SM_APPROACH_GOAL:return "APPROACH_GOAL";
        case SM_BACKOFF_GOAL:return "BACKOFF_GOAL";
        case SM_GOAL_FOUND:  return "GOAL_FOUND";
        default:             return "?";
    }
}

void sm_cmd_start_search(void)
{
    speed_ctrl_reset();
    set_state(SM_SEARCH_BALL);
}

void sm_cmd_captured(void)
{
    set_state(SM_CAPTURED);
}

void sm_cmd_reset(void)
{
    speed_ctrl_reset();
    set_state(SM_INIT);
}

void sm_cmd_ball_observation(const ball_detection_t * detection)
{
    bool at_side;
    bool at_bottom;
    bool moving_down = false;
    bool moving_to_side = false;

    if (NULL == detection)
    {
        reset_capture_candidate();
        s_have_last_detection = false;
        return;
    }
    /* 找球优先: 找门/对准球门阶段看到球(相机看不到框内, 说明球已从框里跑出来),
       连续 BALL_ESCAPE_CONFIRM_FRAMES 帧确认后立即中断去找球 */
    if ((SM_FIND_GOAL == s_state) || (SM_GOAL_LOST == s_state) || (SM_APPROACH_GOAL == s_state))
    {
        if (detection->found)
        {
            if (s_ball_escape_confirm < BALL_ESCAPE_CONFIRM_FRAMES)
            {
                s_ball_escape_confirm++;
            }
            if (s_ball_escape_confirm >= BALL_ESCAPE_CONFIRM_FRAMES)
            {
                log_i("ball escaped box: seen during %s cy=%d -> TRACK_BALL\r\n",
                      sm_state_name(s_state), (int) detection->cy);
                event_log_event("RECATCH", sm_state_name(s_state));
                set_state(SM_TRACK_BALL);
                /* 继续按 TRACK_BALL 处理本帧球检测 */
            }
            else
            {
                return;
            }
        }
        else
        {
            s_ball_escape_confirm = 0U;
        }
    }
    if (SM_APPROACH_GOAL == s_state)
    {
        if (detection->goal_found)
        {
            s_last_goal_detection = *detection;
            s_have_goal_detection = true;
            s_goal_track_lost = 0U;
            if (detection->goal_y2 >= GOAL_NEAR_Y2)
            {
                if (s_goal_near_confirm < GOAL_NEAR_CONFIRM_FRAMES)
                {
                    s_goal_near_confirm++;
                }
                if (s_goal_near_confirm >= GOAL_NEAR_CONFIRM_FRAMES)
                {
                    log_i("goal near: y2=%d, start backoff\r\n", (int) detection->goal_y2);
                    event_log_event("GOAL", "NEAR");
                    set_state(SM_BACKOFF_GOAL);
                }
            }
            else
            {
                s_goal_near_confirm = 0U;
            }
        }
        else
        {
            if (s_goal_track_lost < GOAL_TRACK_LOST_FRAMES)
            {
                s_goal_track_lost++;
            }
            if (s_goal_track_lost >= GOAL_TRACK_LOST_FRAMES)
            {
                log_i("goal lost while approaching, resume scan\r\n");
                event_log_event("GOAL", "APPROACH_LOST");
                set_state(SM_FIND_GOAL);
            }
        }
        return;
    }
    if (SM_GOAL_FOUND == s_state)
    {
        return;
    }
    if (SM_BACKOFF_GOAL == s_state)
    {
        if (detection->found && detection->goal_found)
        {
            if (s_both_confirm < GOAL_BOTH_CONFIRM_FRAMES)
            {
                s_both_confirm++;
            }
            if ((s_both_confirm >= GOAL_BOTH_CONFIRM_FRAMES) && s_backoff_done)
            {
                log_i("ball and goal in same frame: ball cx=%d cy=%d goal cx=%d cy=%d\r\n",
                      (int) detection->cx, (int) detection->cy,
                      (int) detection->goal_cx, (int) detection->goal_cy);
                event_log_event("GOAL", "BOTH_IN_FRAME");
                set_state(SM_GOAL_FOUND);
            }
        }
        return;
    }
    if (detection->goal_found &&
        ((SM_FIND_GOAL == s_state) || (SM_GOAL_LOST == s_state)))
    {
        log_i("goal found: score=%d cx=%d cy=%d -> approach\r\n",
              (int) (detection->goal_score * 100.0f),
              (int) detection->goal_cx, (int) detection->goal_cy);
        event_log_event("GOAL", "DETECTED");
        set_state(SM_APPROACH_GOAL);
        s_last_goal_detection = *detection;
        s_have_goal_detection = true;
        s_goal_track_lost = 0U;
        s_goal_near_confirm = 0U;
        return;
    }
    if ((SM_SEARCH_BALL == s_state) && detection->found)
    {
        set_state(SM_TRACK_BALL);
    }
    if ((SM_SEARCH_BALL != s_state) && (SM_TRACK_BALL != s_state))
    {
        return;
    }

    if (!detection->found)
    {
        if (s_side_exit_seen)
        {
            if (!s_side_exit_logged)
            {
                event_log_event("CAPTURE", "SIDE_LOST_REJECT");
                s_side_exit_logged = true;
            }
            reset_capture_candidate();
            s_have_last_detection = false;
            if (SM_TRACK_BALL == s_state)
            {
                set_state(SM_SEARCH_BALL);
            }
            return;
        }
        if (s_capture_candidate)
        {
            if (s_capture_lost < BALL_CAPTURE_LOST_CONFIRM_FRAMES)
            {
                s_capture_lost++;
            }
            if (s_capture_lost >= BALL_CAPTURE_LOST_CONFIRM_FRAMES)
            {
                log_i("ball disappeared after downward bottom exit: captured\r\n");
                event_log_event("CAPTURE", "CONFIRMED_BOTTOM_LOST");
                sm_cmd_captured();
            }
        }
        else
        {
            reset_capture_candidate();
            s_have_last_detection = false;
            if (SM_TRACK_BALL == s_state)
            {
                if (s_track_lost < TRACK_LOST_CONFIRM_FRAMES)
                {
                    s_track_lost++;
                }
                if (s_track_lost >= TRACK_LOST_CONFIRM_FRAMES)
                {
                    log_i("ball lost while tracking, return to search\r\n");
                    event_log_event("TRACK", "BALL_LOST");
                    set_state(SM_SEARCH_BALL);
                }
            }
        }
        return;
    }

    s_track_lost = 0U;

    at_side = (detection->x1 <= BALL_CAPTURE_SIDE_MARGIN_X) ||
              (detection->x2 >= ((int16_t) BALL_CAMERA_WIDTH - 1 - BALL_CAPTURE_SIDE_MARGIN_X));
    at_bottom = (detection->cy >= BALL_CAPTURE_CY_MIN);
    if (s_have_last_detection)
    {
        moving_down = (detection->cy >= (s_last_detection.cy + BALL_CAPTURE_MIN_DOWN_STEP)) ||
                      (detection->y2 >= (s_last_detection.y2 + BALL_CAPTURE_MIN_DOWN_STEP));
        moving_to_side = ((detection->cx <= BALL_CAPTURE_SIDE_APPROACH_X) &&
                          (detection->cx + BALL_CAPTURE_MIN_DOWN_STEP < s_last_detection.cx)) ||
                         ((detection->cx >= ((int16_t) BALL_CAMERA_WIDTH - 1 - BALL_CAPTURE_SIDE_APPROACH_X)) &&
                          (detection->cx > s_last_detection.cx + BALL_CAPTURE_MIN_DOWN_STEP));
    }
    at_side = at_side || moving_to_side;

    if (at_side)
    {
        if (!s_side_exit_logged)
        {
            log_i("ball at side edge, reject capture candidate: x1=%d x2=%d\r\n",
                  (int) detection->x1, (int) detection->x2);
            event_log_event("CAPTURE", "SIDE_EDGE_REJECT");
            s_side_exit_logged = true;
        }
        s_side_exit_seen = true;
        reset_capture_candidate();
    }
    else if (at_bottom)
    {
        s_side_exit_logged = false;
        s_side_exit_seen = false;
        if (s_capture_confirm < BALL_CAPTURE_CONFIRM_FRAMES)
        {
            s_capture_confirm++;
        }
        if (moving_down)
        {
            s_downward_seen = true;
        }
        if (s_capture_confirm >= BALL_CAPTURE_CONFIRM_FRAMES)
        {
            if (s_downward_seen)
            {
                if (!s_capture_candidate)
                {
                    s_capture_candidate = true;
                    event_log_event("CAPTURE", "BOTTOM_CANDIDATE");
                }
            }
            else
            {
                reset_capture_candidate();
            }
        }
        s_capture_lost = 0U;
        log_i("ball bottom candidate: cy=%d y2=%d down=%d count=%lu\r\n",
              (int) detection->cy, (int) detection->y2, s_downward_seen ? 1 : 0,
              (unsigned long) s_capture_confirm);
    }
    else
    {
        /* 球回到画面内侧，或没有进入下沿区域，取消本次候选。 */
        reset_capture_candidate();
        s_side_exit_logged = false;
        s_side_exit_seen = false;
    }

    if (s_have_last_detection && at_bottom &&
        (detection->cy + BALL_CAPTURE_CY_JITTER < s_last_detection.cy))
    {
        reset_capture_candidate();
    }
    s_last_detection = *detection;
    s_have_last_detection = true;
}
