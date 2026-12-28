/**
 ****************************************************************************************************
 * @file        imu.c
 * @author      正点原子团队(ALIENTEK)
 * @version     V1.0
 * @date        2026-03-25
 * @brief       姿态解算 代码
 * @license     Copyright (c) 2020-2032, 广州市星翼电子科技有限公司
 ****************************************************************************************************
 * @attention
 *
 * 实验平台:正点原子 ATK-DNRA8P1开发板
 * 在线视频:www.yuanzige.com
 * 技术论坛:www.openedv.com
 * 公司网址:www.alientek.com
 * 购买地址:openedv.taobao.com
 *
 ****************************************************************************************************
 */

#include "imu.h"

#define ACCZ_SAMPLE     80                      /* 采样数 */

static float Kp = 10.0f;                        /* 比例增益 */
static float Ki = 0.02f;                        /* 积分增益 */
static float exInt = 0.0f, eyInt = 0.0f, ezInt = 0.0f;      /* 积分误差累计 */

static float q0 = 1.0f, q1 = 0.0f, q2 = 0.0f, q3 = 0.0f;    /* 四元数 */
static float rMat[3][3];                        /* 旋转矩阵 */

static float maxError = 0.0f;                   /* 最大误差 */
static bool  isGravityCalibrated = false;       /* 是否校准完成 */
static float baseAcc[3] = {0.0f, 0.0f, 1.0f};   /* 静态加速度 */

/* 卡尔曼滤波器变量 */
static float q_angle   = 0.030f;    /* 过程噪声 */
static float q_bias    = 0.003f;    /* 陀螺仪噪声 */
static float r_measure = 0.60f;     /* 测量噪声 */

static float angle = 0.0f;          /* 角度 */
static float bias  = 0.0f;          /* 偏置 */
static float P[2][2] = { { 0, 0 }, { 0, 0 } };  /* 协方差矩阵 */

/**
 * @brief   卡尔曼滤波算法
 * @param   newAngle : 欧拉角
 * @param   newRate : 陀螺仪测量值
 * @param   dt : 时间步长
 * @retval  无
 */
void kalman_filter(float newAngle, float newRate, float dt)
{
    /* 预测更新 */
    angle += dt * (newRate - bias);
    P[0][0] += dt * (dt * P[1][1] + q_angle);
    P[0][1] -= dt * P[1][1];
    P[1][0] -= dt * P[1][1];
    P[1][1] += q_bias * dt;

    /* 计算卡尔曼增益 */
    float S = P[0][0] + r_measure;
    float K[2];
    K[0] = P[0][0] / S;
    K[1] = P[1][0] / S;

    /* 更新 */
    float y = newAngle - angle;
    angle += K[0] * y;
    bias += K[1] * y;

    /* 更新协方差矩阵 */
    float P00_temp = P[0][0];
    float P01_temp = P[0][1];

    P[0][0] -= K[0] * P00_temp;
    P[0][1] -= K[0] * P01_temp;
    P[1][0] -= K[1] * P00_temp;
    P[1][1] -= K[1] * P01_temp;
}

static void compute_rotation_matrix(void);
static void calibrate_gravity(float* acc);
static float inv_sqrt(float x);

/**
 * @brief   计算旋转矩阵
 * @param   无
 * @retval  无
 */
void compute_rotation_matrix(void)
{
    float q1q1 = q1 * q1, q2q2 = q2 * q2, q3q3 = q3 * q3;
    float q0q1 = q0 * q1, q0q2 = q0 * q2, q0q3 = q0 * q3;
    float q1q2 = q1 * q2, q1q3 = q1 * q3, q2q3 = q2 * q3;

    rMat[0][0] = 1.0f - 2.0f * (q2q2 + q3q3);
    rMat[0][1] = 2.0f * (q1q2 - q0q3);
    rMat[0][2] = 2.0f * (q1q3 + q0q2);

    rMat[1][0] = 2.0f * (q1q2 + q0q3);
    rMat[1][1] = 1.0f - 2.0f * (q1q1 + q3q3);
    rMat[1][2] = 2.0f * (q2q3 - q0q1);

    rMat[2][0] = 2.0f * (q1q3 - q0q2);
    rMat[2][1] = 2.0f * (q2q3 + q0q1);
    rMat[2][2] = 1.0f - 2.0f * (q1q1 + q2q2);
}

/**
 * @brief   加速度校准
 * @param   acc:加速度传感器值
 * @retval  无
 */
void calibrate_gravity(float *acc)
{
    static unsigned short cnt = 0;
    static float accZMin = 1.5f, accZMax = 0.5f;
    static float sumAcc[3] = {0.0f};

    if (cnt == 0)
    {
        accZMin = acc[2];
        accZMax = acc[2];
        for (unsigned char i = 0; i < 3; i++)
            sumAcc[i] = 0.0f;
    }

    for (unsigned char i = 0; i < 3; i++)
        sumAcc[i] += acc[i];

    if (acc[2] < accZMin) accZMin = acc[2];
    if (acc[2] > accZMax) accZMax = acc[2];

    if (++cnt >= ACCZ_SAMPLE)
    {
        cnt = 0;
        maxError = accZMax - accZMin;
        if (maxError < 100.0f)
        {
            for (unsigned char i = 0; i < 3; i++)
                baseAcc[i] = sumAcc[i] / ACCZ_SAMPLE;
            isGravityCalibrated = true;
        }
        for (unsigned char i = 0; i < 3; i++)
            sumAcc[i] = 0.0f;
    }
}

/**
 * @brief       获取欧拉角数据
 * @note        姿态解算融合, 核心算法，互补滤波算法，卡尔曼滤波算法
 *              尽量保证该函数的调用频率为: IMU_DELTA_T , 否则YAW会相应的偏大/偏小
 * @param       gyro:3轴陀螺仪数据
 * @param       acc:3轴加速度数据
 * @param       rpy:欧拉角存放buf
 * @param       dt:调用频率
 * @retval      无
 */
void imu_get_eulerian_angles(float acc[3], float gyro[3], float *rpy, float dt)
{
    float normalise;
    float ex, ey, ez;
    float halfT = 0.5f * dt;
    float accBuf[3] = {0.0f};

    /* 加速度计输出有效时，利用加速度计补偿陀螺仪 */
    if (acc[0] != 0.0f || acc[1] != 0.0f || acc[2] != 0.0f)
    {
        /* 单位化加速计测量值 */
        normalise = inv_sqrt(acc[0] * acc[0] + acc[1] * acc[1] + acc[2] * acc[2]);
        acc[0] *= normalise;
        acc[1] *= normalise;
        acc[2] *= normalise;

        /* 加速计读取的方向与重力加速计方向的差值，用向量叉乘计算 */
        ex = acc[1] * rMat[2][2] - acc[2] * rMat[2][1];
        ey = acc[2] * rMat[2][0] - acc[0] * rMat[2][2];
        ez = acc[0] * rMat[2][1] - acc[1] * rMat[2][0];

        /* 误差累计，与积分常数相乘 */
        exInt += Ki * ex * dt;
        eyInt += Ki * ey * dt;
        ezInt += Ki * ez * dt;

        /* 用叉积误差来做PI修正陀螺零偏，即抵消陀螺读数中的偏移量 */
        gyro[0] += Kp * ex + exInt;
        gyro[1] += Kp * ey + eyInt;
        gyro[2] += Kp * ez + ezInt;
    }

    /* 一阶近似算法，四元数运动学方程的离散化形式和积分 */
    float q0Last = q0, q1Last = q1, q2Last = q2, q3Last = q3;
    q0 += (-q1Last * gyro[0] - q2Last * gyro[1] - q3Last * gyro[2]) * halfT;
    q1 += ( q0Last * gyro[0] + q2Last * gyro[2] - q3Last * gyro[1]) * halfT;
    q2 += ( q0Last * gyro[1] - q1Last * gyro[2] + q3Last * gyro[0]) * halfT;
    q3 += ( q0Last * gyro[2] + q1Last * gyro[1] - q2Last * gyro[0]) * halfT;

    /* 单位化四元数 */
    normalise = inv_sqrt(q0 * q0 + q1 * q1 + q2 * q2 + q3 * q3);
    q0 *= normalise;
    q1 *= normalise;
    q2 *= normalise;
    q3 *= normalise;

    compute_rotation_matrix();

    /* 计算欧拉角 */
    rpy[0] = asinf(rMat[2][0]) * RAD2DEG;
    rpy[1] = atan2f(rMat[2][1], rMat[2][2]) * RAD2DEG;
    rpy[2] = atan2f(rMat[1][0], rMat[0][0]) * RAD2DEG;

    /* 使用卡尔曼滤波器来更新 YAW */
    kalman_filter(rpy[2], gyro[2], dt);

    /* 返回经过滤波的角度 */
    rpy[2] = angle;

    if (!isGravityCalibrated)
    {
        accBuf[2] = acc[0] * rMat[2][0] + acc[1] * rMat[2][1] + acc[2] * rMat[2][2];
        calibrate_gravity(accBuf);
    }
}

/**
 * @brief   开方函数
 * @param   x : 待开方的值
 * @retval  开方结果
 */
float inv_sqrt(float x)
{
    return 1.0f / sqrtf(x);
}
