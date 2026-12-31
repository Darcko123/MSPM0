/**
 * @file    main.c
 * @brief   GPIO_Interrupt: dos botones que invierten dos LEDs por interrupción en la WeAct MSPM0G3507.
 *
 * - Botón de la placa (PA18): invierte el LED azul (PA0) al soltarlo (flanco de bajada).
 * - Botón externo (PA23, a 3V3): invierte el LED externo (PA14) al pulsarlo (flanco de subida).
 *
 * GROUP1_IRQHandler() identifica los pines pendientes, limpia sus banderas y
 * llama a un callback común por cada pin (equivalente a HAL_GPIO_EXTI_Callback()
 * en STM32). El anti-rebote usa millis(), que cuenta con el SysTick (1 ms).
 */

/* Includes ------------------------------------------------------------------*/
#include "ti_msp_dl_config.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* USER CODE BEGIN PD */
#define DEBOUNCE_MS 50   // Tiempo de anti-rebote
/* USER CODE END PD */

/* USER CODE BEGIN PV */
volatile uint32_t g_msTicks = 0;   // Milisegundos desde el arranque
static uint32_t lastKeyTick = 0;
static uint32_t lastBtnTick = 0;
/* USER CODE END PV */

/* USER CODE BEGIN PFP */
uint32_t millis(void);
static void GPIO_EXTI_Callback(uint32_t gpioPin);
/* USER CODE END PFP */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void)
{
    SYSCFG_DL_init();   /* Reloj, GPIO y SysTick, todo lo configurado en GPIO_Interrupt.syscfg */
    NVIC_EnableIRQ(GPIO_BUTTONS_INT_IRQN);  // Sin esto, GROUP1_IRQHandler() nunca se ejecuta

    /* Infinite loop */
    while (1) {
        __WFI();   // Dormir hasta la siguiente interrupción
    }
}

/* USER CODE BEGIN 4 */

/**
 * @brief  Milisegundos desde el arranque (equivalente a HAL_GetTick() en STM32).
 */
uint32_t millis(void)
{
    return g_msTicks;
}

/**
 * @brief  Callback ejecutado cuando un pin de GPIO_BUTTONS detecta un flanco.
 *         Equivalente a HAL_GPIO_EXTI_Callback() en STM32.
 * @param  gpioPin: pin que generó la interrupción.
 * @retval None
 */
static void GPIO_EXTI_Callback(uint32_t gpioPin)
{
    uint32_t now = millis();

    if (gpioPin == GPIO_BUTTONS_ButtonInterrupt_PIN && (now - lastKeyTick) > DEBOUNCE_MS)
    {
        lastKeyTick = now;
        DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
    }

    if (gpioPin == GPIO_BUTTONS_AUX_PIN && (now - lastBtnTick) > DEBOUNCE_MS)
    {
        lastBtnTick = now;
        DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_EXT_PIN);
    }
}

/* USER CODE END 4 */

/* Interrupt handlers --------------------------------------------------------*/
/* En STM32 estos viven en stm32xxxx_it.c (EXTIx_IRQHandler -> HAL_GPIO_EXTI_IRQHandler).
 * Aquí hacemos ese trabajo a mano: ver qué pines están pendientes (MIS), limpiar
 * sus banderas (DriverLib no lo hace) y llamar al callback por cada pin. */

/**
 * @brief  Interrupción del SysTick: el hardware la llama cada 1 ms.
 */
void SysTick_Handler(void)
{
    g_msTicks++;
}

void GROUP1_IRQHandler(void)
{
    switch (DL_Interrupt_getPendingGroup(DL_INTERRUPT_GROUP_1))         // 1. ¿Qué periférico del grupo?
    {
        case GPIO_BUTTONS_INT_IIDX:                                     //    GPIOA
        {
            uint32_t pending = DL_GPIO_getEnabledInterruptStatus(       // 2. ¿Qué pines? (MIS)
                    GPIO_BUTTONS_PORT, GPIO_BUTTONS_ButtonInterrupt_PIN | GPIO_BUTTONS_AUX_PIN);
            DL_GPIO_clearInterruptStatus(GPIO_BUTTONS_PORT, pending);   // 3. Limpiar sus banderas

            if (pending & GPIO_BUTTONS_ButtonInterrupt_PIN)             // 4. Un callback por pin
            {
                GPIO_EXTI_Callback(GPIO_BUTTONS_ButtonInterrupt_PIN);
            }
            if (pending & GPIO_BUTTONS_AUX_PIN)
            {
                GPIO_EXTI_Callback(GPIO_BUTTONS_AUX_PIN);
            }
            break;
        }
        default:                                                        // COMP, TRNG… (no se usan)
            break;
    }
}
