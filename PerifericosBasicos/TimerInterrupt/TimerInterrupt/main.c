/**
 * @file    main.c
 * @brief   TimerInterrupt: LEDs que parpadean con interrupciones de timer en la WeAct MSPM0G3507.
 *
 * - TIMER_BLUE (TIMG0): interrupción cada 200 ms (5 Hz), invierte el LED azul (PA0).
 * - TIMER_EXT  (TIMG6): interrupción cada 500 ms (2 Hz), invierte el LED externo (PA14).
 *
 * Cada timer tiene su propia ISR, que limpia la bandera leyendo IIDX y llama a
 * un callback común (equivalente a HAL_TIM_PeriodElapsedCallback() en STM32).
 * La CPU duerme con __WFI() entre interrupciones.
 */

/* Includes ------------------------------------------------------------------*/
#include "ti_msp_dl_config.h"

/* Private function prototypes -----------------------------------------------*/
static void Timer_PeriodElapsedCallback(GPTIMER_Regs *timer);

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
    /* Equivalente a HAL_Init() + SystemClock_Config() + MX_GPIO_Init() + MX_TIMx_Init() */
    SYSCFG_DL_init();

    /* Equivalente a HAL_TIM_Base_Start_IT(&htimx):
     * en el MSPM0 habilitar la línea en el NVIC y arrancar el contador son dos pasos */
    NVIC_EnableIRQ(TIMER_BLUE_INST_INT_IRQN);
    DL_TimerG_startCounter(TIMER_BLUE_INST);    // Inicia TIMG0

    NVIC_EnableIRQ(TIMER_EXT_INST_INT_IRQN);
    DL_TimerG_startCounter(TIMER_EXT_INST);     // Inicia TIMG6

    /* Infinite loop */
    while (1) {
        __WFI();                                // Dormir hasta la siguiente interrupción
    }
}

/* USER CODE BEGIN 4 */

/**
  * @brief  Callback ejecutado cuando un Timer llega a cero (fin de periodo).
  *         Equivalente a HAL_TIM_PeriodElapsedCallback() en STM32.
  * @param  timer: puntero al Timer que generó la interrupción.
  * @retval None
  */
static void Timer_PeriodElapsedCallback(GPTIMER_Regs *timer)
{
    // Alterna PA0 cuando TIMG0 genera la interrupción
    if (timer == TIMER_BLUE_INST)
    {
        DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
    }

    // Alterna PA14 cuando TIMG6 genera la interrupción
    if (timer == TIMER_EXT_INST)
    {
        DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_EXT_PIN);
    }
}

/* USER CODE END 4 */

/* Interrupt handlers --------------------------------------------------------*/
/* En STM32 estos viven en stm32xxxx_it.c (TIMx_IRQHandler -> HAL_TIM_IRQHandler).
 * Aquí hacemos ese trabajo a mano: leer IIDX (esto también limpia la bandera)
 * y llamar al callback común. */

void TIMER_BLUE_INST_IRQHandler(void)
{
    if (DL_TimerG_getPendingInterrupt(TIMER_BLUE_INST) == DL_TIMER_IIDX_ZERO)
    {
        Timer_PeriodElapsedCallback(TIMER_BLUE_INST);
    }
}

void TIMER_EXT_INST_IRQHandler(void)
{
    if (DL_TimerG_getPendingInterrupt(TIMER_EXT_INST) == DL_TIMER_IIDX_ZERO)
    {
        Timer_PeriodElapsedCallback(TIMER_EXT_INST);
    }
}
