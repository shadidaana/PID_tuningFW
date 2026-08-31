/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "usb_device.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stdio.h"
#include "usbd_cdc_if.h"
#include "cdc_cmd_parser.h"
#include "response_gen.h"
#include "relay_tuner.h"
#include "ai_tuner.h"


#include "pid_nn_wrapper.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef struct {
    float Kp;
    float Ki;
    float Kd;
    float Ts;   // seconds
    float u;    // last output
    float e1;   // e[k-1]
    float e2;   // e[k-2]
} PID_Inc;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
CRC_HandleTypeDef hcrc;

TIM_HandleTypeDef htim3;
TIM_HandleTypeDef htim4;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM4_Init(void);
static void MX_TIM3_Init(void);
static void MX_CRC_Init(void);
/* USER CODE BEGIN PFP */
void CDC_Send_TargetActual(float target, float actual);
void CDC_Collect_TargetActual(float target, float actual);
void CDC_Send_Batch(void);
static inline float PID_Inc_Update(PID_Inc *pid, float target, float actual);
static inline void PID_Inc_Init(PID_Inc *pid, float Kp, float Ki, float Kd, float Ts);
void Control_Init(void);


/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */





ResponseState g_resp;
CdcCmdState g_last;
//CdcCmdState *state;

extern volatile uint8_t g_estop;

//float target = 100.0;
//float actual = 98.5; // These would be your real PID variables

float p=0;
float set=0;
uint16_t rate=0;
static uint32_t tick_ms = 0;
float t_sec=0;
// Globals
PID_Inc pid;
volatile float target = 0.0f;
volatile float actual = 0.0f;
volatile float control = 0.0f;
extern volatile uint8_t g_pid_update_pending;

// config
#define CTRL_HZ 500
#define USB_HZ  50
#define SAMPLES_PER_BATCH (CTRL_HZ / USB_HZ)
#define DT_MS (1000 / CTRL_HZ)

static float t_buf[SAMPLES_PER_BATCH];
static float a_buf[SAMPLES_PER_BATCH];
static volatile uint16_t buf_idx = 0;
static volatile uint32_t t0_ms = 0;


extern  RelayTuneConfig g_tune_cfg;
extern  RelayTuneState  g_tune;
extern volatile TuneStatus g_tune_status;

extern  AITuneConfig g_ai_cfg;
extern  AITuneState  g_ai_tune;


/* Motor emulator*/
//typedef struct {
//    float omega;
//    float tau;
//} MotorModel;

//float Motor_Update(MotorModel *m,
//                   float omega_cmd,
//                   float Ts)
//{
//    m->omega += (Ts / m->tau) *
//                (omega_cmd - m->omega);
//
//    return m->omega;
//}
//
//MotorModel motor = {
//    .omega = 0.0f,
//    .tau = 0.05f
//};

typedef struct {
    float theta;   // position
    float omega;   // speed
    float J;       // inertia
    float B;       // damping
} MotorModel;

float Motor_Update(MotorModel *m,
                   float torque_cmd,
                   float Ts)
{
    // acceleration from Newton's law
    float domega = (torque_cmd - m->B * m->omega) / m->J;

    // integrate speed
    m->omega += domega * Ts;

    // integrate position
    m->theta += m->omega * Ts;

    return m->theta;
}

MotorModel motor = {
    .theta = 0.0f,
    .omega = 0.0f,
    .J   = 0.02f,
	.B=0.1f
};


/* Motor emulator*/


void CDC_Send_TargetActual(float target, float actual)
{
  char msg[64];
  int len = snprintf(msg, sizeof(msg), "%.3f,%.3f\n", target, actual);
  if (len < 0) {
    return;
  }

  // Transmit over USB CDC
  CDC_Transmit_FS((uint8_t *)msg, (uint16_t)len);
}

// Set once at startup: true only if the embedded NN model initialized
// successfully. TUNE=AI is refused while this is false, since every call
// to pid_nn_run_raw() would otherwise fail on an uninitialized network.
uint8_t g_ai_nn_ready = 0;

void Init_Tuner(void)
{
  RelayTune_Init(&g_tune_cfg);
  RelayTune_Stop(&g_tune);
  AITune_Init(&g_ai_cfg);
  AITune_Stop(&g_ai_tune);

  g_ai_nn_ready = (pid_nn_init() == 0);
}

void Init_App(void)
{
  Response_Init(&g_resp);
  Control_Init();
  Init_Tuner();
}

void Control_Loop(float Ts)
{
  CdcCmdState cur;
  CDC_CmdParser_CopyState(&cur);
  float Ku=0, Pu=0;

  if (cur.resp.seq != g_last.resp.seq) {
      Response_Start(&g_resp, &cur.resp);
      g_last.resp = cur.resp;
  }
  target= Response_Update(&g_resp, Ts);


  if (g_estop) {
       control = 0.0f;
       // Optional: immediately disable motor driver
       // MOTOR_Disable();  // e.g., set EN pin low
       return;
  }

  if (g_tune_status == TUNE_STATUS_START) {
    Send_Tune_Start();
    g_tune_status = TUNE_STATUS_NONE;
  }

  if (g_tune.active) {
    float u = 0;
    int res = RelayTune_Update(&g_tune, &g_tune_cfg, actual, t_sec, &u, &Ku, &Pu);

    if (res == 1) {
      float Kp, Ki, Kd;
      PID_FromKuPu(g_tune_cfg.rule, Ku, Pu, &Kp, &Ki, &Kd);
      pid.Kp = Kp; pid.Ki = Ki; pid.Kd = Kd;
      Send_Tune_Ok(Ku, Pu, Kp, Ki, Kd);
      RelayTune_Stop(&g_tune);
    }
    else if (res == -1) {
      Send_Tune_Err();
      RelayTune_Stop(&g_tune);
    }

    control = u;
//    return;
  }



  else {
	  control = PID_Inc_Update(&pid, target, actual);
  }


  actual = Motor_Update(&motor, control, Ts);

  if (g_ai_tune.active) {
    float Kp = 0, Ki = 0, Kd = 0;
    int res = AITune_Update(&g_ai_tune, &g_ai_cfg, actual, t_sec, &Kp, &Ki, &Kd);

    if (res == 1) {
      // Send_AITune_Ok() was already transmitted inside AITune_Update().
      pid.Kp = Kp; pid.Ki = Ki; pid.Kd = Kd;
    }
    else if (res == -1) {
      Send_Tune_Err();
    }
  }

  CDC_Collect_TargetActual(target,actual);
  // use sp in your PID
}


void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){

		if (htim->Instance == TIM4) {
//			CDC_Send_TargetActual(set, actual);
			CDC_Send_Batch();
		}


		if (htim->Instance == TIM3) {
				tick_ms += 2;                // 2 ms per tick
			    t_sec = tick_ms * 0.001f;
			    const CdcCmdState *state = CDC_CmdParser_GetState();
			    p = state->pid_p;
				  rate = state->rate_hz;
				  if (g_pid_update_pending ==1 ){
					  PID_Inc_Init(&pid, state->pid_p, state->pid_i, state->pid_d, 0.002f);
					  g_pid_update_pending = 0;
				  }
				  Control_Loop(0.002);
		}

}





// call this from your control-loop ISR (CTRL_HZ)
void CDC_Collect_TargetActual(float target, float actual)
{
  if (buf_idx == 0) {
    t0_ms = HAL_GetTick(); // time of first sample in batch
  }

  if (buf_idx < SAMPLES_PER_BATCH) {
    t_buf[buf_idx] = target;
    a_buf[buf_idx] = actual;
    buf_idx++;
  }
}

// call this from your USB send timer ISR (USB_HZ)
void CDC_Send_Batch(void)
{
  if (buf_idx == 0) {
    return;
  }

  // Build: B,<t0_ms>,<dt_ms>,<n>,t1,a1,t2,a2,...\n
  char msg[256];
  int len = 0;
  len += snprintf(msg + len, sizeof(msg) - len,
                  "B,%lu,%u,%u",
                  (unsigned long)t0_ms,
                  (unsigned)DT_MS,
                  (unsigned)buf_idx);

  for (uint16_t i = 0; i < buf_idx && len > 0; i++) {
    len += snprintf(msg + len, sizeof(msg) - len,
                    ",%.3f,%.3f",
                    t_buf[i], a_buf[i]);
    if (len >= (int)sizeof(msg)) {
      // avoid overflow
      len = (int)sizeof(msg) - 1;
      break;
    }
  }

  msg[len++] = '\n';
  CDC_Transmit_FS((uint8_t *)msg, (uint16_t)len);

  buf_idx = 0;
}





static inline void PID_Inc_Init(PID_Inc *pid, float Kp, float Ki, float Kd, float Ts)
{
    pid->Kp = Kp;
    pid->Ki = Ki;
    pid->Kd = Kd;
    pid->Ts = Ts;
    pid->u  = 0.0f;
    pid->e1 = 0.0f;
    pid->e2 = 0.0f;
}

static inline float PID_Inc_Update(PID_Inc *pid, float target, float actual)
{
    float e = target - actual;

    float du = pid->Kp * (e - pid->e1)
             + pid->Ki * pid->Ts * e
             + pid->Kd * (e - 2.0f * pid->e1 + pid->e2) / pid->Ts;

    pid->u += du;

    pid->e2 = pid->e1;
    pid->e1 = e;

    return pid->u;
}

void Control_Init(void)
{
    PID_Inc_Init(&pid, 1.2f, 0.5f, 0.01f, 0.002f); // Ts = 2 ms


//     RelayTune_Start(&g_tune); // only when you receive TUNE=RELAY
}






/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USB_DEVICE_Init();
  MX_TIM4_Init();
  MX_TIM3_Init();
  MX_CRC_Init();
  /* USER CODE BEGIN 2 */
  Init_App();
  HAL_TIM_Base_Start_IT(&htim4);
  HAL_TIM_Base_Start_IT(&htim3);


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    // AI-Tuner is driven by the TUNE=AI CDC command and runs inside
    // Control_Loop() / AITune_Update(); nothing needed here.
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief CRC Initialization Function
  * @param None
  * @retval None
  */
static void MX_CRC_Init(void)
{

  /* USER CODE BEGIN CRC_Init 0 */

  /* USER CODE END CRC_Init 0 */

  /* USER CODE BEGIN CRC_Init 1 */

  /* USER CODE END CRC_Init 1 */
  hcrc.Instance = CRC;
  if (HAL_CRC_Init(&hcrc) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN CRC_Init 2 */

  /* USER CODE END CRC_Init 2 */

}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 84-1;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 2000;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */

}

/**
  * @brief TIM4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM4_Init(void)
{

  /* USER CODE BEGIN TIM4_Init 0 */

  /* USER CODE END TIM4_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM4_Init 1 */

  /* USER CODE END TIM4_Init 1 */
  htim4.Instance = TIM4;
  htim4.Init.Prescaler = 84-1;
  htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim4.Init.Period = 20000-1;
  htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim4) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim4, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim4, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM4_Init 2 */

  /* USER CODE END TIM4_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
