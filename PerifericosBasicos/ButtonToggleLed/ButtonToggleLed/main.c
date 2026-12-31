/**
 * @file    main.c
 * @brief   ButtonToggleLed: botón (PA18) que controla dos LEDs en la WeAct MSPM0G3507.
 *
 * - Pulsación corta (< LONG_PRESS_MS): invierte el LED azul integrado (PA0).
 * - Pulsación larga (>= LONG_PRESS_MS): invierte el LED externo (PA14).
 *
 * El botón es activo en alto (pull-down externa en la placa). El LED azul es
 * activo en bajo y el externo, activo en alto. millis() cuenta milisegundos
 * con la interrupción del SysTick (1 ms, configurado en SysConfig).
 */

/* Includes ------------------------------------------------------------------*/
#include "ti_msp_dl_config.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* USER CODE BEGIN PM */
#define DELAY_MS(ms)          delay_cycles((CPUCLK_FREQ / 1000) * (ms))   // Del Blink
#define DEBOUNCE_MS           50      // Tiempo de anti-rebote
#define LONG_PRESS_MS         1000    // A partir de aquí, pulsación larga
#define BUTTON_IS_PRESSED()   (DL_GPIO_readPins(GPIO_BUTTONS_PORT, GPIO_BUTTONS_USER_PIN) != 0)

/* USER CODE END PM */

/* USER CODE BEGIN PV */
volatile uint32_t g_msTicks = 0;   // Milisegundos desde el arranque
/* USER CODE END PV */

/* USER CODE BEGIN PFP */
uint32_t millis(void);
/* USER CODE END PFP */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
    SYSCFG_DL_init();   /* Reloj, GPIO y SysTick, todo lo configurado en ButtonToggleLed.syscfg */

    bool     buttonState     = false;
    bool     lastButtonState = false;
    uint32_t pressStart      = 0;

    /* Infinite loop */
    /* USER CODE BEGIN WHILE */
    while (1) {

        buttonState = BUTTON_IS_PRESSED();

        if (buttonState && !lastButtonState)    // Se pulsa
        {
            pressStart = millis();
            DELAY_MS(DEBOUNCE_MS);
        }

        if (!buttonState && lastButtonState)    // Se suelta
        {
            uint32_t pressDuration = millis() - pressStart;

            if (pressDuration < LONG_PRESS_MS)
            {
                DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);   // Corta: LED azul
            }
            else
            {
                DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_EXT_PIN);    // Larga: LED externo
            }
            DELAY_MS(DEBOUNCE_MS);
        }

        lastButtonState = buttonState;
        DELAY_MS(10);   // Delay para no saturar el CPU

        /* USER CODE END WHILE */
    }
}


/* USER CODE BEGIN*/
/**
  * @brief  Interrupción del SysTick: el hardware la llama cada 1 ms.
  */
void SysTick_Handler(void)
{
    g_msTicks++;
}

/**
  * @brief  Milisegundos desde el arranque (equivalente a HAL_GetTick() en STM32).
  */
uint32_t millis(void)
{
    return g_msTicks;
}
/* USER CODE END*/
