/**
 * @file    main.c
 * @brief   Hola Mundo: parpadeo del LED azul (PA0) de la WeAct MSPM0G3507.
 *
 * El LED es activo en bajo: DL_GPIO_clearPins() lo enciende y
 * DL_GPIO_setPins() lo apaga.
 */

/* Includes ------------------------------------------------------------------*/
#include "ti_msp_dl_config.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* USER CODE BEGIN PM */
#define DELAY_MS(ms)  delay_cycles((CPUCLK_FREQ / 1000) * (ms))
/* USER CODE END PM */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
    SYSCFG_DL_init();   /* Reloj + GPIO, todo lo configurado en HolaMundo.syscfg */

    /* Infinite loop */
    /* USER CODE BEGIN WHILE */
    while (1) {
        // ======================================
        DL_GPIO_clearPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
        DELAY_MS(2000);
        DL_GPIO_setPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
        DELAY_MS(2000);
        // ======================================

        // ======================================
        DL_GPIO_writePinsVal(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN, 0);                    // Encender
        DELAY_MS(1000);
        DL_GPIO_writePinsVal(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN, GPIO_LEDS_BLUE_PIN);   // Apagar
        DELAY_MS(1000);
        // ======================================

        // ======================================
        DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
        DELAY_MS(200);
        DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
        DELAY_MS(200);
        // ======================================

        /* USER CODE END WHILE */
    }
}
