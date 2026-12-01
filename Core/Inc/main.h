/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.h
 * @brief          : Header for main.c file.
 *                   This file contains the common defines of the application.
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32h5xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "bno055.h"
#include "bno055_stm32.h"
#include "can_comm.h"
#include "kinematics_odometry.h"
#include "pid_controller.h"
#include "safety_fsm.h"
#include "uart_comm.h"

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

void HAL_TIM_MspPostInit(TIM_HandleTypeDef *htim);

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */
void Motor_Set_PWM(float u_FL, float u_FR, float u_RL, float u_RR);

/* Các biến toàn cục dùng chung giữa main.c và app_freertos.c */
extern Robot_Odometry_t robot_odom;
extern Safety_FSM_t robot_fsm;
extern PID_Controller_t pid_FL, pid_FR, pid_RL, pid_RR;

extern uint32_t last_cnt32_FL, last_cnt32_FR, last_cnt32_RL, last_cnt32_RR;
extern int32_t total_enc_FL, total_enc_FR, total_enc_RL, total_enc_RR;

extern uint8_t rx_buffer[RX_PACKET_SIZE];
extern uint8_t tx_buffer[TX_PACKET_SIZE];
extern Master_Cmd_Packet_t master_cmd;
extern Robot_Feedback_Packet_t robot_fb;

extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;
extern TIM_HandleTypeDef htim4;
extern TIM_HandleTypeDef htim5;
extern TIM_HandleTypeDef htim8;
extern TIM_HandleTypeDef htim12;
extern UART_HandleTypeDef huart4;
extern I2C_HandleTypeDef hi2c3;

/* Dữ liệu cảm biến IMU BNO055 */
typedef struct {
  bno055_vector_t euler;      // x: Heading, y: Roll, z: Pitch (độ)
  bno055_vector_t gyro;       // x: wx, y: wy, z: wz (deg/s)
  bno055_vector_t linear_acc; // x: ax, y: ay, z: az (m/s2, đã trừ trọng lực)
  bool is_initialized;        // Cờ báo khởi tạo thành công
  uint8_t init_code; // Mã trạng thái: 1=OK, 2=ERR_NACK, 3=ERR_BAD_ID,
                     // 4=ERR_BUS_BUSY
} BNO055_Sensor_Data_t;

extern BNO055_Sensor_Data_t bno055_data;
/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/

/* USER CODE BEGIN Private defines */
#define PWM_MAX_DUTY (2499.0f)

/* Bù vùng chết ma sát động cơ (Deadband Compensation):
 * - Giữ đủ 30% PWM (749.7f) khi chạy ổn định để khớp FEEDFORWARD_KV = 3400.0f
 * - Thu hẹp mượt tuyến tính trong vùng |ref_v| < PWM_DEADBAND_RAMP_VEL (0.05 m/s)
 *   và chỉ bù khi u cùng dấu với ref_v để xe giảm tốc/hãm mượt gần đích
 */
#define PWM_DEADBAND_PERCENT (0.30f)
#define PWM_DEADBAND (PWM_MAX_DUTY * PWM_DEADBAND_PERCENT)
#define PWM_DEADBAND_RAMP_VEL (0.05f)

/* =========================================================================
 * CẤU HÌNH CỰC TÍNH ĐỘNG CƠ (0: Giữ nguyên, 1: Đảo chiều chân IN1 / IN2)
 * Cho phép điều chỉnh phần mềm nếu đấu ngược cực đỏ/đen motor
 * ========================================================================= */
#define MOTOR_FL_INVERT (0)
#define MOTOR_FR_INVERT (0)
#define MOTOR_RL_INVERT (0)
#define MOTOR_RR_INVERT (0)

/* =========================================================================
 * CẤU HÌNH CỰC TÍNH ENCODER (0: Đếm tăng khi tiến, 1: Đảo dấu delta ticks)
 * ========================================================================= */
#define ENCODER_FL_INVERT (0)
#define ENCODER_FR_INVERT (1)
#define ENCODER_RL_INVERT (1)
#define ENCODER_RR_INVERT (0)

/* =========================================================================
 * CHẾ ĐỘ PHANH ĐỘNG CƠ KHI DỪNG:
 * 0: Thả trôi tự do (Coast mode: IN1=0, IN2=0 - an toàn và ổn định nhất)
 * 1: Hãm chủ động ngắn mạch (Active Brake: IN1=100%, IN2=100%)
 * ========================================================================= */
#define MOTOR_ACTIVE_BRAKE (0)
#define MAX_BRAKING_PWM_RATIO                                                  \
  (0.40f) /* Giới hạn xung phanh ngược tối đa 40% PWM */

/* =========================================================================
 * THÔNG SỐ ĐIỀU KHIỂN 2-DOF FEEDFORWARD & PID (Chương 11 Åström & Murray)
 * Kv danh định = (PWM_MAX - DEADBAND) / V_MAX ~ 3400.0f
 * ========================================================================= */
#define FEEDFORWARD_KV_FL (3400.0f)
#define FEEDFORWARD_KV_FR (3400.0f)
#define FEEDFORWARD_KV_RL (3400.0f)
#define FEEDFORWARD_KV_RR (3400.0f)

#define PID_KP (950.0f)
#define PID_KI (300.0f)
#define PID_I_MAX                                                              \
  (500.0f) /* Giới hạn khâu tích phân I (~20% PWM) đủ triệt sai số tĩnh mà     \
            * vẫn chặn windup */

/* Bù Feedforward ma sát trượt ngang khi xoay tại chỗ / vào cua 4WD Skid-Steer
 * Đơn vị: PWM ticks trên mỗi (rad/s) vận tốc góc đặt smoothed_w_ref
 */
#define ROT_SCRUB_FF_GAIN (350.0f)
#define ROT_SCRUB_FF_MAX (700.0f)

/* =========================================================================
 * THUẬT TOÁN CÂN BẰNG TỐC ĐỘ BÁNH TRƯỚC - BÁNH SAU (FRONT-REAR EQUALIZATION)
 * Triệt tiêu hiện tượng bánh trước và sau cùng bên ghì cắn nhau, rung gầm &
 * nóng motor
 * ========================================================================= */
#define FRONT_REAR_BAL_KP (250.0f)
#define FRONT_REAR_BAL_MAX (300.0f)

/* =========================================================================
 * BỘ ĐIỀU KHIỂN KHÓA GÓC HƯỚNG TUYỆT ĐỐI (TRUE HEADING-LOCK PID - THETA LOCK)
 * Tự động khóa cứng mũi xe bám đúng góc hướng mục tiêu khi chạy thẳng
 * ========================================================================= */
#define HEADING_LOCK_KP (3200.0f)
#define HEADING_LOCK_KI (450.0f)
#define HEADING_LOCK_KD (150.0f)
#define HEADING_LOCK_MAX_BIAS (350.0f)
#define HEADING_LOCK_I_MAX (0.60f)

/* =========================================================================
 * GIỚI HẠN GIA TỐC ĐẦU VÀO (ACCELERATION RATE LIMITER - CHỐNG TRƯỢT LỐP)
 * ========================================================================= */
#define MAX_LINEAR_ACCEL (0.50f) /* m/s^2: Tăng tốc êm khớp velocity_smoother (0.5) */
#define MAX_LINEAR_DECEL (1.50f) /* m/s^2: Giảm tốc/phanh nhanh hơn velocity_smoother (-1.2) */
#define MAX_LINEAR_DECEL_TO_ROT                                                \
  (2.00f) /* m/s^2: Hạ nhanh v về 0 khi chuyển sang xoay tại chỗ */
#define MAX_ANGULAR_ACCEL                                                      \
  (4.00f) /* rad/s^2: Không gây trễ chồng lên velocity_smoother */

/* =========================================================================
 * THÔNG SỐ HIỆU CHUẨN ĐỘNG HỌC ICR 4WD (Zuo et al. 2023)
 * Track Width hiệu dụng b† lớn hơn khoảng cách cơ khí (0.150m) do trượt ngang
 * ========================================================================= */
#define ODOM_CALIB_ALPHA_FL (1.000f)
#define ODOM_CALIB_ALPHA_FR (1.000f)
#define ODOM_CALIB_ALPHA_RL (1.000f)
#define ODOM_CALIB_ALPHA_RR (1.000f)
#define ODOM_CALIB_TRACK_WIDTH (0.190f) /* 190 mm */

/* =========================================================================
 * BÀI TEST TỰ ĐỘNG CHẨN ĐOÁN KHI BẬT NGUỒN (STARTUP SELF-TEST)
 * 0: Tắt chạy thử khi bật nguồn (Khuyến nghị khi đặt xe dưới sàn)
 * 1: Bật chạy thử độc lập 4 bánh khi bật nguồn (Kê xe hổng bánh trên bàn)
 * ========================================================================= */
#define ENABLE_STARTUP_SELF_TEST (0)
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
