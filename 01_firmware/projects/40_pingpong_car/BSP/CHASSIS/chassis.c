#include "chassis.h"

fsp_err_t chassis_init(void)
{
    fsp_err_t err = motor_init();
    if (FSP_SUCCESS != err)
    {
        return err;
    }
    err = encoder_init();
    if (FSP_SUCCESS != err)
    {
        return err;
    }
    motor_enable();
    return FSP_SUCCESS;
}

void chassis_drive(int32_t linear, int32_t angular)
{
    int32_t left = linear + angular;
    int32_t right = linear - angular;
    motor_set(left, right);
}

void chassis_spin(int32_t speed)
{
    motor_set(-speed, speed);
}

void chassis_stop(void)
{
    motor_stop();
}

void chassis_brake(void)
{
    motor_brake();
}
