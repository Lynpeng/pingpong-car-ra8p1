#include "hal_data.h"
#include "../../BSP/UART/uart.h"
#include "../../BSP/CHASSIS/chassis.h"
#include "../../BSP/ODOM/odometry.h"
#include "../../BSP/CTRL/speed_ctrl.h"
#include "../../BSP/STATE/state_machine.h"
#include "../../BSP/GYRO/gyro.h"
#include "../../BSP/CAMERA/ov5640.h"
#include "../../BSP/AI/ball_detector.h"
#include "../../BSP/LOG/event_log.h"
#include "../../BSP/ROBOT/robot_params.h"
#include <stdio.h>

#define AUTO_DEMO           0U      /* 实机闭环由摄像头球框触发 */
#define USE_GYRO            1U      /* 1=用板载 QMI8658A 陀螺仪判真实转角(不受打滑影响); 0=退回编码器里程计 */
#define DEMO_SEARCH_RAD     (2.0f * 3.14159265f)

#define PIN_KEY0            BSP_IO_PORT_00_PIN_03   /* KEY0: 模拟球进框(captured) */
#define PIN_KEY1            BSP_IO_PORT_00_PIN_05   /* KEY1: 停车(reset) */
#define PIN_KEY2            BSP_IO_PORT_00_PIN_10   /* KEY2: 重新找球(search) */

static uint8_t s_demo_stage;
static float s_demo_angle;
static uint16_t s_camera_frame[2][BALL_CAMERA_WIDTH * BALL_CAMERA_HEIGHT]
    BSP_PLACE_IN_SECTION(".sdram") BSP_ALIGN_VARIABLE(64);
static volatile bool s_camera_ready;
static bool s_camera_open;
static bool s_detector_ready;
static bool s_startup_waiting;
static uint8_t s_camera_buffer;
static const capture_instance_t * s_camera_instance = &g_ceu_sxga;

static void start_search_request(const char * source)
{
    if (!event_log_is_enabled())
    {
        (void) event_log_init();
    }
    if (s_startup_waiting)
    {
        s_startup_waiting = false;
        log_i("startup delay bypassed by %s\r\n", source);
        event_log_event("STARTUP", "BYPASS");
    }
    sm_cmd_start_search();
}

static void stop_request(const char * source)
{
    s_startup_waiting = false;
    event_log_event("STOP", source);
    event_log_close();
    sm_cmd_reset();
}

void g_ceu_sxga_callback(capture_callback_args_t * p_args)
{
    if ((NULL != p_args) && (CEU_EVENT_FRAME_END == p_args->event))
    {
        s_camera_ready = true;
    }
}

static bool camera_ai_step(void)
{
    if (!s_camera_open || !s_detector_ready)
    {
        return false;
    }
    s_camera_ready = false;
    uint16_t * frame = s_camera_frame[s_camera_buffer];
    if (FSP_SUCCESS != R_CEU_CaptureStart(s_camera_instance->p_ctrl, frame))
    {
        log_e("camera capture start failed\r\n");
        return false;
    }
    uint32_t wait_ms = 0U;
    while (!s_camera_ready && (wait_ms++ < 200U))
    {
        R_BSP_SoftwareDelay(1U, BSP_DELAY_UNITS_MILLISECONDS);
        odometry_update();
        sm_update();
        speed_ctrl_update();
    }
    if (!s_camera_ready)
    {
        log_e("camera capture timeout\r\n");
        return false;
    }
    ball_detection_t detection;
    int rc = ball_detector_run_rgb565(frame, &detection);
    if (0 == rc)
    {
        sm_cmd_ball_observation(&detection);
        log_i("ball=%d score=%d cx=%d cy=%d y2=%d goal=%d gscore=%d gcx=%d gcy=%d state=%s\r\n",
              detection.found ? 1 : 0,
              (int) (detection.score * 100.0f), (int) detection.cx, (int) detection.cy,
              (int) detection.y2, detection.goal_found ? 1 : 0,
              (int) (detection.goal_score * 100.0f),
              (int) detection.goal_cx, (int) detection.goal_cy,
              sm_state_name(sm_get_state()));
    }
    else
    {
        log_e("ball detector run failed rc=%d\r\n", rc);
    }
    s_camera_buffer ^= 1U;
    return (0 == rc);
}

static bool key_down(bsp_io_port_pin_t pin)
{
    bsp_io_level_t lvl = BSP_IO_LEVEL_HIGH;
    R_IOPORT_PinRead(&g_ioport_ctrl, pin, &lvl);
    return (BSP_IO_LEVEL_LOW == lvl);
}

/* 5 ms 调一次, 连续 4 次低电平(20 ms)确认按下, 松手后才允许再次触发 */
static void key_scan(void)
{
    static uint8_t cnt[3] = {0U, 0U, 0U};
    static bool fired[3] = {false, false, false};
    static const bsp_io_port_pin_t pins[3] = {PIN_KEY0, PIN_KEY1, PIN_KEY2};

    for (uint8_t i = 0U; i < 3U; i++)
    {
        if (key_down(pins[i]))
        {
            if (cnt[i] < 4U)
            {
                cnt[i]++;
            }
            if ((cnt[i] >= 4U) && (!fired[i]))
            {
                fired[i] = true;
#if AUTO_DEMO
                s_demo_stage = 2U;
#endif
                if (0U == i)
                {
                    log_i("KEY0: captured\r\n");
                    sm_cmd_captured();
                }
                else if (1U == i)
                {
                    log_i("KEY1: stop\r\n");
                    stop_request("KEY1");
                }
                else
                {
                    log_i("KEY2: search\r\n");
                    start_search_request("KEY2");
                }
            }
        }
        else
        {
            cnt[i] = 0U;
            fired[i] = false;
        }
    }
}

static void handle_cmd(char c)
{
#if AUTO_DEMO
    s_demo_stage = 2U;
#endif
    switch (c)
    {
        case 's':
            start_search_request("UART");
            break;
        case 'c':
            sm_cmd_captured();
            break;
        case 'x':
            stop_request("UART");
            break;
        default:
            break;
    }
}

static void print_status(void)
{
    char event_value[128];

    log_i("st=%s th=%+ld gy=%+ld v=%+ldcm/s w=%+lddeg/s Lc=%+ld Rc=%+ld cnt=%ld/%ld\r\n",
          sm_state_name(sm_get_state()),
          (long)(g_odom.theta_rad * 57.29578f),
          (long)(gyro_get_yaw_rad() * 57.29578f),
          (long)(g_odom.v_mps * 100.0f),
          (long)(g_odom.w_radps * 57.29578f),
          (long)g_odom.left_cps, (long)g_odom.right_cps,
          (long)encoder_get_count(ENCODER_LEFT), (long)encoder_get_count(ENCODER_RIGHT));
    (void) snprintf(event_value, sizeof(event_value), "state=%s th=%ld v=%ld w=%ld",
                    sm_state_name(sm_get_state()),
                    (long)(g_odom.theta_rad * 57.29578f),
                    (long)(g_odom.v_mps * 100.0f),
                    (long)(g_odom.w_radps * 57.29578f));
    event_log_event("STATUS", event_value);
}

void hal_entry(void)
{
    if (FSP_SUCCESS != uart_init())
    {
        log_e("uart init failed\r\n");
    }
    if (FSP_SUCCESS != chassis_init())
    {
        log_e("chassis init failed\r\n");
        while (1)
        {
            R_BSP_SoftwareDelay(1000, BSP_DELAY_UNITS_MILLISECONDS);
        }
    }

    odometry_init();
    speed_ctrl_init();
    sm_init();
    (void) event_log_init();

    if (FSP_SUCCESS != ov5640_init())
    {
        log_e("OV5640 init failed\r\n");
    }
    else
    {
        ov5640_rgb565_mode();
        ov5640_focus_init();
        ov5640_light_mode(0);
        ov5640_color_saturation(3);
        ov5640_brightness(4);
        ov5640_contrast(3);
        ov5640_sharpness(33);
        ov5640_focus_constant();
        (void) ov5640_outsize_set(4U, 0U, BALL_CAMERA_WIDTH, BALL_CAMERA_HEIGHT);
        if (FSP_SUCCESS != R_CEU_Open(s_camera_instance->p_ctrl, s_camera_instance->p_cfg))
        {
            log_e("CEU open failed\r\n");
        }
        else
        {
            s_camera_open = true;
            log_i("camera ready\r\n");
        }
    }

    if (FSP_SUCCESS != g_rm_ethosu0.p_api->open(g_rm_ethosu0.p_ctrl, g_rm_ethosu0.p_cfg))
    {
        log_e("Ethos-U55 open failed\r\n");
    }
    else
    {
        ball_detector_init();
        s_detector_ready = true;
        log_i("ball detector ready\r\n");
    }

#if USE_GYRO
    log_i("gyro init ...\r\n");
    if (gyro_init())
    {
        log_i("gyro OK (QMI8658A)\r\n");
    }
    else
    {
        log_i("gyro init failed, fallback to wheel odometry\r\n");
    }
#endif

    log_i("ready. serial s/c/x or KEY0=captured KEY1=stop KEY2=search\r\n");
    sm_cmd_reset();
    s_startup_waiting = ((STARTUP_DELAY_ENABLE != 0U) && (STARTUP_DELAY_MS > 0U));
    event_log_event("STARTUP", s_startup_waiting ? "DELAY" : "IMMEDIATE");
    if (!s_startup_waiting)
    {
        start_search_request("CONFIG");
    }
#if AUTO_DEMO
    log_i("auto demo: SEARCH 1 turn -> CAPTURED -> FIND_GOAL -> GOAL_LOST\r\n");
#endif

    uint32_t ctrl_cycles = SystemCoreClock / CTRL_FREQ_HZ;
    uint32_t print_cycles = SystemCoreClock / 2U;
    uint32_t t_ctrl = DWT->CYCCNT;
    uint32_t t_print = DWT->CYCCNT;
    uint32_t t_ai = DWT->CYCCNT;
    uint32_t ai_cycles = SystemCoreClock / 5U;
    uint32_t t_startup = DWT->CYCCNT;
    uint32_t startup_cycles = (SystemCoreClock / 1000U) * STARTUP_DELAY_MS;

    while (1)
    {
        uint32_t now = DWT->CYCCNT;

        if (s_startup_waiting && ((int32_t)(now - t_startup) >= (int32_t)startup_cycles))
        {
            s_startup_waiting = false;
            log_i("startup delay done, starting ball search\r\n");
            event_log_event("STARTUP", "DONE");
            sm_cmd_start_search();
        }

        if ((int32_t)(now - t_ctrl) >= 0)
        {
            t_ctrl += ctrl_cycles;
            if ((int32_t)(now - t_ctrl) > (int32_t)(ctrl_cycles * 4U))
            {
                t_ctrl = now;
            }
            odometry_update();
#if USE_GYRO
            gyro_update();
#endif
            sm_update();
            speed_ctrl_update();
            key_scan();
#if AUTO_DEMO
            if (0U == s_demo_stage)
            {
                float wr = gyro_is_ok() ? gyro_get_wz_radps() : g_odom.w_radps;
                s_demo_angle += wr * g_odom.dt_s;
                if (s_demo_angle >= DEMO_SEARCH_RAD)
                {
                    s_demo_stage = 1U;
                    log_i("auto demo: 1 turn done, trigger CAPTURED\r\n");
                    sm_cmd_captured();
                }
            }
#endif
        }

        if (0U != (g_usart_rx_sta & 0x8000U))
        {
            char c = (char)g_usart_rx_buf[0];
            g_usart_rx_sta = 0U;
            handle_cmd(c);
        }

        if ((int32_t)(now - t_print) >= 0)
        {
            t_print += print_cycles;
            print_status();
        }

        if ((int32_t)(now - t_ai) >= 0)
        {
            t_ai += ai_cycles;
            sm_state_t st = sm_get_state();
            if (!s_startup_waiting && ((SM_SEARCH_BALL == st) || (SM_TRACK_BALL == st) ||
                                       (SM_FIND_GOAL == st) || (SM_GOAL_LOST == st) ||
                                       (SM_APPROACH_GOAL == st) || (SM_BACKOFF_GOAL == st)))
            {
                (void) camera_ai_step();
            }
        }
    }
}
