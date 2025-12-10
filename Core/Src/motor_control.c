#include "motor_control.h"
#include <stdio.h>

/* UART Handle - you need to add huart1 or huart2 to main.h */
/* Uncomment and modify if you have UART configured */
// extern UART_HandleTypeDef huart1;

/* State machine definitions */
typedef enum {
  STATE_IDLE,
  STATE_MOVING_UP,
  STATE_MOVING_DOWN,
  STATE_STOPPED
} MotorState;

static MotorState motor_state = STATE_IDLE;
static uint32_t state_start_time = 0;
static const uint32_t TIMEOUT_MS =
    60000; // 60 second timeout per movement (increased from 30s)

/**
 * @brief Initialize PWM and Encoder Timers
 */
void Motor_Init(void) {
  // Start Motor PWM channels
  HAL_TIM_PWM_Start(&TIM_PWM_HANDLE, FORWARD_CHANNEL);
  HAL_TIM_PWM_Start(&TIM_PWM_HANDLE, REVERSE_CHANNEL);

  // Start Encoder Interface (All Channels = Both edges for higher precision)
  HAL_TIM_Encoder_Start(&TIM_ENCODER_HANDLE, TIM_CHANNEL_ALL);
}

/**
 * @brief Set Motor Speed safely
 */
void Set_Motor_Speed(uint32_t channel, uint32_t speed) {
  if (speed > MAX_PWM_SPEED)
    speed = MAX_PWM_SPEED;

  // Safety: Ensure opposing channel is OFF
  if (channel == FORWARD_CHANNEL) {
    __HAL_TIM_SET_COMPARE(&TIM_PWM_HANDLE, REVERSE_CHANNEL, 0);
  } else {
    __HAL_TIM_SET_COMPARE(&TIM_PWM_HANDLE, FORWARD_CHANNEL, 0);
  }

  __HAL_TIM_SET_COMPARE(&TIM_PWM_HANDLE, channel, speed);
}

/**
 * @brief Stop Motor
 */
void Motor_Stop(void) {
  __HAL_TIM_SET_COMPARE(&TIM_PWM_HANDLE, FORWARD_CHANNEL, 0);
  __HAL_TIM_SET_COMPARE(&TIM_PWM_HANDLE, REVERSE_CHANNEL, 0);
}

/**
 * @brief Get Current Encoder Position
 */
int16_t Get_Encoder_Position(void) {
  // Return counter value cast to signed 16-bit int
  // This allows it to count negative (e.g., 0 -> -1 -> -2)
  return (int16_t)__HAL_TIM_GET_COUNTER(&TIM_ENCODER_HANDLE);
}

/**
 * @brief Reset Encoder to 0
 */
void Reset_Encoder(void) { __HAL_TIM_SET_COUNTER(&TIM_ENCODER_HANDLE, 0); }

/**
 * @brief Get current motor state (for debugging/monitoring)
 * @return Motor state as integer (0=IDLE, 1=UP, 2=DOWN, 3=STOPPED)
 */
uint8_t Get_Motor_State(void) { return (uint8_t)motor_state; }

/**
 * @brief Reset motor state to IDLE
 */
void Reset_Motor_State(void) {
  motor_state = STATE_IDLE;
  Motor_Stop();
}
void Motor_Demo_With_Encoder(void) {
  // TARGET SETTINGS - Reduced from 5000/100 to be more achievable
  int16_t target_top = 3000;  // Target for UP movement (was 5000)
  int16_t target_bottom = 50; // Target for DOWN movement (was 100)
  int16_t current_pos = Get_Encoder_Position();
  uint32_t elapsed_time = HAL_GetTick() - state_start_time;

  switch (motor_state) {
  case STATE_IDLE:
    // Initialize: Reset encoder and start moving up
    Reset_Encoder();
    state_start_time = HAL_GetTick();
    motor_state = STATE_MOVING_UP;
    Set_Motor_Speed(FORWARD_CHANNEL, 30000); // Move UP (forward)
    break;

  case STATE_MOVING_UP:
    current_pos = Get_Encoder_Position();
    // Keep applying forward power
    Set_Motor_Speed(FORWARD_CHANNEL, 30000);
    // Check if target reached or timeout occurred
    if (current_pos >= target_top) {
      Motor_Stop();
      state_start_time = HAL_GetTick();
      motor_state = STATE_MOVING_DOWN;
    } else if (elapsed_time > TIMEOUT_MS) {
      // Timeout safety - motor stalled or encoder failed
      Motor_Stop();
      state_start_time = HAL_GetTick();
      motor_state = STATE_STOPPED;
    }
    break;

  case STATE_MOVING_DOWN:
    current_pos = Get_Encoder_Position();
    // Keep applying reverse power
    Set_Motor_Speed(REVERSE_CHANNEL, 30000);
    // Check if target reached or timeout occurred
    if (current_pos <= target_bottom) {
      Motor_Stop();
      state_start_time = HAL_GetTick();
      motor_state = STATE_IDLE; // Restart cycle
    } else if (elapsed_time > TIMEOUT_MS) {
      // Timeout safety - motor stalled or encoder failed
      Motor_Stop();
      state_start_time = HAL_GetTick();
      motor_state = STATE_STOPPED;
    }
    break;

  case STATE_STOPPED:
    // Error state - motor stopped due to timeout
    Motor_Stop();
    // Wait 2 seconds then retry
    if (elapsed_time > 2000) {
      motor_state = STATE_IDLE;
    }
    break;
  }
}

/**
 * @brief Run motor forward at specified PWM speed (PWM-based, no encoder)
 * @param pwm_speed PWM duty cycle (0-65000, where 65000 = 100%)
 */
void Motor_Run_Forward(uint32_t pwm_speed) {
  if (pwm_speed > MAX_PWM_SPEED)
    pwm_speed = MAX_PWM_SPEED;

  motor_state = STATE_IDLE; // Reset state machine
  Set_Motor_Speed(FORWARD_CHANNEL, pwm_speed);
}

/**
 * @brief Run motor backward at specified PWM speed (PWM-based, no encoder)
 * @param pwm_speed PWM duty cycle (0-65000, where 65000 = 100%)
 */
void Motor_Run_Reverse(uint32_t pwm_speed) {
  if (pwm_speed > MAX_PWM_SPEED)
    pwm_speed = MAX_PWM_SPEED;

  motor_state = STATE_IDLE; // Reset state machine
  Set_Motor_Speed(REVERSE_CHANNEL, pwm_speed);
}

/**
 * @brief Demo: PWM speed test - gradually increase speed
 * Useful for testing motor response without encoder dependency
 */
void Motor_PWM_Speed_Test(void) {
  static uint32_t test_speed = 0;
  static uint32_t last_time = 0;
  uint32_t current_time = HAL_GetTick();

  // Increase speed every 500ms up to max, then reset
  if (current_time - last_time > 500) {
    last_time = current_time;
    test_speed += 5000; // Increase by ~8% each step

    if (test_speed > MAX_PWM_SPEED) {
      test_speed = 0;
      Motor_Stop();
    } else {
      Motor_Run_Forward(test_speed);
    }
  }
}

/**
 * @brief Print encoder position to UART (for serial monitor)
 * Add this to your main loop to see real-time encoder counts
 */
void Print_Encoder_Status(void) {
  static uint32_t last_print = 0;
  uint32_t current_time = HAL_GetTick();

  // Print every 500ms to avoid flooding UART
  if (current_time - last_print > 500) {
    last_print = current_time;

    int16_t pos = Get_Encoder_Position();
    uint8_t state = Get_Motor_State();
    const char *state_name[] = {"IDLE", "UP", "DOWN", "STOPPED"};

    // Use sprintf to create buffer, then send via UART
    char buffer[100];
    int len = sprintf(buffer, "Pos: %5d | State: %s | Time: %u ms\r\n", pos,
                      state_name[state], (unsigned int)current_time);

    // Send via direct UART (this is more reliable than printf)
    extern UART_HandleTypeDef huart1;
    HAL_UART_Transmit(&huart1, (uint8_t *)buffer, len, 100);
  }
}

/**
 * @brief Demo with Encoder and UART Output
 * Shows encoder count on serial terminal
 */
void Motor_Comprehensive_Demo(void) {
  typedef enum {
    DEMO_PWM_FORWARD_LOW,  // Step 1: Forward at 30% speed
    DEMO_PWM_FORWARD_MED,  // Step 2: Forward at 60% speed
    DEMO_PWM_FORWARD_HIGH, // Step 3: Forward at 100% speed
    DEMO_PWM_REVERSE_LOW,  // Step 4: Reverse at 30% speed
    DEMO_PWM_REVERSE_HIGH, // Step 5: Reverse at 100% speed
    DEMO_ENCODER_CONTROL,  // Step 6: Encoder-based UP/DOWN
    DEMO_COMPLETE
  } DemoStep;

  static DemoStep demo_step = DEMO_PWM_FORWARD_LOW;
  static uint32_t step_start_time = 0;
  static uint32_t step_duration =
      3000; // 3 seconds per PWM test, longer for encoder
  uint32_t elapsed = HAL_GetTick() - step_start_time;

  switch (demo_step) {
  case DEMO_PWM_FORWARD_LOW:
    if (elapsed == 0) {
      // First time: initialize
      Motor_Run_Forward(20000); // 30% speed
      step_start_time = HAL_GetTick();
    }
    if (elapsed > step_duration) {
      demo_step = DEMO_PWM_FORWARD_MED;
      step_start_time = HAL_GetTick();
    }
    break;

  case DEMO_PWM_FORWARD_MED:
    if (elapsed == 0) {
      Motor_Run_Forward(40000); // 60% speed
      step_start_time = HAL_GetTick();
    }
    if (elapsed > step_duration) {
      demo_step = DEMO_PWM_FORWARD_HIGH;
      step_start_time = HAL_GetTick();
    }
    break;

  case DEMO_PWM_FORWARD_HIGH:
    if (elapsed == 0) {
      Motor_Run_Forward(65000); // 100% speed
      step_start_time = HAL_GetTick();
    }
    if (elapsed > step_duration) {
      demo_step = DEMO_PWM_REVERSE_LOW;
      step_start_time = HAL_GetTick();
    }
    break;

  case DEMO_PWM_REVERSE_LOW:
    if (elapsed == 0) {
      Motor_Run_Reverse(20000); // 30% speed
      step_start_time = HAL_GetTick();
    }
    if (elapsed > step_duration) {
      demo_step = DEMO_PWM_REVERSE_HIGH;
      step_start_time = HAL_GetTick();
    }
    break;

  case DEMO_PWM_REVERSE_HIGH:
    if (elapsed == 0) {
      Motor_Run_Reverse(65000); // 100% speed
      step_start_time = HAL_GetTick();
    }
    if (elapsed > step_duration) {
      demo_step = DEMO_ENCODER_CONTROL;
      step_start_time = HAL_GetTick();
      step_duration = 10000; // Encoder demo takes longer
      Motor_Stop();
    }
    break;

  case DEMO_ENCODER_CONTROL:
    // Run encoder-based control (UP/DOWN cycle)
    Motor_Demo_With_Encoder();
    // This will run indefinitely - uncomment next line to loop back to PWM
    // demos if (motor_state == STATE_IDLE && elapsed > step_duration * 2) {
    //   demo_step = DEMO_PWM_FORWARD_LOW;
    //   step_start_time = HAL_GetTick();
    // }
    break;

  case DEMO_COMPLETE:
    Motor_Stop();
    break;
  }
}