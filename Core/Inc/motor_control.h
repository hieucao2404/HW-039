#ifndef __MOTOR_CONTROL_H
#define __MOTOR_CONTROL_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* definitions ---------------------------------------------------------------*/
// PWM Timer (TIM3)
#define TIM_PWM_HANDLE htim3
#define FORWARD_CHANNEL TIM_CHANNEL_1 // PA6
#define REVERSE_CHANNEL TIM_CHANNEL_2 // PA7
#define MAX_PWM_SPEED 65000

// Encoder Timer (TIM2)
#define TIM_ENCODER_HANDLE htim2

/* Variables -----------------------------------------------------------------*/
extern TIM_HandleTypeDef htim3; // PWM
extern TIM_HandleTypeDef htim2; // Encoder

/* Function Prototypes -------------------------------------------------------*/
void Motor_Init(void);
void Set_Motor_Speed(uint32_t channel, uint32_t speed);
void Motor_Stop(void);
int16_t Get_Encoder_Position(void);
void Reset_Encoder(void);
void Motor_Demo_With_Encoder(void);
uint8_t Get_Motor_State(void);
void Reset_Motor_State(void);

/* PWM-based control (no encoder dependency) */
void Motor_Run_Forward(uint32_t pwm_speed);
void Motor_Run_Reverse(uint32_t pwm_speed);
void Motor_PWM_Speed_Test(void);

/* UART debugging */
void Print_Encoder_Status(void);

/* Comprehensive demo (all modes) */
void Motor_Comprehensive_Demo(void);

#ifdef __cplusplus
}
#endif

#endif /* __MOTOR_CONTROL_H */