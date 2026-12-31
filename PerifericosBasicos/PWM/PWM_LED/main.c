/**
 * @file    main.c
 * @brief   PWM_LED: brillo de un LED con PWM a 1 kHz en la WeAct MSPM0G3507.
 *
 * PWM_0 (TIMG7), canal 0 en PA26. El LED se enciende y se apaga de forma gradual.
 */

/* Includes ------------------------------------------------------------------*/
#include "ti_msp_dl_config.h"

/* USER CODE BEGIN PD */
#define FADE_STEP_MS   10U   /* Tiempo en cada nivel de brillo: 100 niveles x 10 ms = 1 s */
/* USER CODE END PD */

/* USER CODE BEGIN PM */
#define DELAY_MS(ms)   delay_cycles((CPUCLK_FREQ / 1000) * (ms))
/* USER CODE END PM */

/* USER CODE BEGIN PFP */
static void PWM_SetDuty(GPTIMER_Regs *timer, DL_TIMER_CC_INDEX channel, uint32_t percent);
/* USER CODE END PFP */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
    SYSCFG_DL_init();   /* Reloj y PWM, todo lo configurado en PWM_LED.syscfg */

    /* USER CODE BEGIN */
    DL_TimerG_startCounter(PWM_0_INST);      /* Equivalente a HAL_TIM_PWM_Start() */
    /* USER CODE END */

    /* Infinite loop */
    while (1)
    {
        for (uint32_t duty = 0; duty < 100; duty++)      /* Sube de 0 % a 99 % */
        {
            PWM_SetDuty(PWM_0_INST, GPIO_PWM_0_C0_IDX, duty);
            DELAY_MS(FADE_STEP_MS);
        }
        for (uint32_t duty = 100; duty > 0; duty--)      /* Baja de 100 % a 1 % */
        {
            PWM_SetDuty(PWM_0_INST, GPIO_PWM_0_C0_IDX, duty);
            DELAY_MS(FADE_STEP_MS);
        }
    }
}

/**
  * @brief  Cambia el ciclo de trabajo de un canal PWM (modo Edge-aligned Up Counting).
  * @param  timer:   timer que genera el PWM (PWM_0_INST).
  * @param  channel: canal (GPIO_PWM_0_C0_IDX).
  * @param  percent: ciclo de trabajo, de 0 a 100. Los valores mayores se limitan a 100.
  */
static void PWM_SetDuty(GPTIMER_Regs *timer, DL_TIMER_CC_INDEX channel, uint32_t percent)
{
    if (percent > 100) percent = 100;

    if (percent == 0)
    {
        /* Con CC = 0, "subir" y "bajar" coinciden en la misma cuenta: se fuerza la salida a bajo */
        DL_Timer_overrideCCPOut(timer, DL_TIMER_FORCE_OUT_LOW,
                                DL_TIMER_FORCE_CMPL_OUT_DISABLED, channel);
        return;
    }

    uint32_t period = DL_TimerG_getLoadValue(timer) + 1;   /* LOAD + 1 = PWM Period Count */

    DL_TimerG_setCaptureCompareValue(timer, period * percent / 100, channel);
    DL_Timer_overrideCCPOut(timer, DL_TIMER_FORCE_OUT_DISABLED,
                            DL_TIMER_FORCE_CMPL_OUT_DISABLED, channel);
}
