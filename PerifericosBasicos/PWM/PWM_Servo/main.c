/**
 * @file    main.c
 * @brief   PWM_Servo: control de dos servomotores con PWM a 50 Hz en la WeAct MSPM0G3507.
 *
 * PWM_0 (TIMG7): servo 1 en PA26 (canal 0) y servo 2 en PA27 (canal 1).
 * El timer cuenta a 1 MHz: el valor de comparación es el ancho del pulso en µs.
 */

/* Includes ------------------------------------------------------------------*/
#include "ti_msp_dl_config.h"

/* USER CODE BEGIN PD */
#define SERVO_MIN_US   1000U   /* Pulso para 0°.   Ajústalo a tu servo */
#define SERVO_MAX_US   2000U   /* Pulso para 180°. Ajústalo a tu servo */
/* USER CODE END PD */

/* USER CODE BEGIN PM */
#define DELAY_MS(ms)   delay_cycles((CPUCLK_FREQ / 1000) * (ms))
/* USER CODE END PM */

/* USER CODE BEGIN PFP */
static void Servo_SetAngle(GPTIMER_Regs *timer, DL_TIMER_CC_INDEX channel, uint32_t angle);
/* USER CODE END PFP */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
    SYSCFG_DL_init();   /* Reloj y PWM, todo lo configurado en PWM_Servo.syscfg */

    /* USER CODE BEGIN */
    DL_TimerG_startCounter(PWM_0_INST);      /* Arranca los dos canales a la vez */
    /* USER CODE END */

    /* Infinite loop */
    while (1)
    {
        /* Servo 1 en 0° y servo 2 en 180° */
        Servo_SetAngle(PWM_0_INST, GPIO_PWM_0_C0_IDX, 0);
        Servo_SetAngle(PWM_0_INST, GPIO_PWM_0_C1_IDX, 180);
        DELAY_MS(1000);

        /* Los dos en 90° */
        Servo_SetAngle(PWM_0_INST, GPIO_PWM_0_C0_IDX, 90);
        Servo_SetAngle(PWM_0_INST, GPIO_PWM_0_C1_IDX, 90);
        DELAY_MS(1000);

        /* Servo 1 en 180° y servo 2 en 0° */
        Servo_SetAngle(PWM_0_INST, GPIO_PWM_0_C0_IDX, 180);
        Servo_SetAngle(PWM_0_INST, GPIO_PWM_0_C1_IDX, 0);
        DELAY_MS(1000);
    }
}

/**
  * @brief  Mueve un servomotor al ángulo indicado.
  * @param  timer:   timer que genera el PWM (PWM_0_INST), a 1 MHz y con periodo de 20 ms.
  * @param  channel: canal del servo (GPIO_PWM_0_C0_IDX o GPIO_PWM_0_C1_IDX).
  * @param  angle:   ángulo, de 0 a 180 grados. Los valores mayores se limitan a 180.
  */
static void Servo_SetAngle(GPTIMER_Regs *timer, DL_TIMER_CC_INDEX channel, uint32_t angle)
{
    if (angle > 180) angle = 180;   /* Un pulso fuera de rango fuerza el servo contra su tope */

    uint32_t pulse_us = SERVO_MIN_US + angle * (SERVO_MAX_US - SERVO_MIN_US) / 180;
    DL_TimerG_setCaptureCompareValue(timer, pulse_us, channel);
}
