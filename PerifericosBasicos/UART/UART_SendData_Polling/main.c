/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Ejemplo integral de transmisión UART en MSPM0
 *                   Incluye:
 *                     - Transmisión básica de texto
 *                     - Transmisión de números
 *                     - Uso de colores ANSI en terminal
 *                     - Formateo de variables con snprintf
 ******************************************************************************
 * @attention
 * Requiere:
 *  - UART0 configurado en modo asíncrono (SysConfig)
 *  - Baudrate 115200, 8N1
 *  - Pines: TX = PA10, RX = PA11, LED = PA0 (activo en bajo)
 ******************************************************************************
 */

/* Includes ------------------------------------------------------------------*/
#include "ti_msp_dl_config.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ANSII_Codes.h"
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* USER CODE BEGIN PM */
#define DELAY_MS(ms)  delay_cycles((CPUCLK_FREQ / 1000) * (ms))
/* USER CODE END PM */

/* USER CODE BEGIN PV */
uint8_t msg_basic[] = "Hello World\r\n";
uint8_t number_u8 = 123;
int     number_int = 65535;
char    buffer[40];   /* Buffer compartido por los ejemplos (incluye espacio para el '\0') */
/* USER CODE END PV */

/* USER CODE BEGIN PFP */

/**
 * @brief Envía 'size' bytes por UART. Regresa cuando el último byte ha salido por la línea.
 */
static void UART_Transmit(UART_Regs *uart, const uint8_t *data, uint16_t size);

/**
 * @brief Transmisión básica de texto fijo.
 */
void Example_BasicText(void);

/**
 * @brief Transmisión de un número entero de 0–255 (uint8_t).
 */
void Example_SendNumber_U8(uint8_t number);

/**
 * @brief Transmisión de un número entero grande (int).
 */
void Example_SendNumber_Int(int number);

/**
 * @brief Ejemplo de colores en terminal mediante secuencias ANSI.
 */
void Example_Colors(int number);

/* USER CODE END PFP */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void)
{
    SYSCFG_DL_init();   /* Reloj + GPIO + UART, todo lo configurado en UART_SendData_Polling.syscfg */

    /* Mensaje de inicio */
    uint8_t start_msg[] = "\r\n=== Ejemplo Integral UART MSPM0 ===\r\n";
    UART_Transmit(UART_0_INST,start_msg, strlen((char *)start_msg));

    /* Infinite loop */
    /* USER CODE BEGIN WHILE */
    while (1) {

        /* 1. Transmisión básica */
        Example_BasicText();
        DELAY_MS(1000);

        /* 2. Transmisión de número uint8_t */
        Example_SendNumber_U8(number_u8);
        DELAY_MS(1000);

        /* 3. Transmisión de número int */
        Example_SendNumber_Int(number_int);
        DELAY_MS(1000);

        /* 4. Transmisión con colores ANSI */
        Example_Colors(number_int);
        DELAY_MS(5000);
        /* USER CODE END WHILE */
    }
}

/**
 * @brief Envía 'size' bytes por UART. Regresa cuando el último byte ha salido por la línea.
 */
static void UART_Transmit(UART_Regs *uart, const uint8_t *data, uint16_t size)
{
    if (size == 0) return;   /* Sin datos no se generaría EOT y el while de abajo no terminaría */

    /* No usar DL_UART_Main_isBusy() ni DL_UART_Main_transmitDataBlocking() (que lo usa
     * tras cada byte): BUSY también se activa con actividad en RX. */
    DL_UART_Main_clearInterruptStatus(uart, DL_UART_MAIN_INTERRUPT_EOT_DONE);

    for (uint16_t i = 0; i < size; i++)
    {
        while (DL_UART_Main_isTXFIFOFull(uart));   /* Espera espacio en la FIFO de TX */
        DL_UART_Main_transmitData(uart, data[i]);
    }

    /* EOT: el último bit salió del registro de desplazamiento y la FIFO de TX está vacía */
    while (!DL_UART_Main_getRawInterruptStatus(uart, DL_UART_MAIN_INTERRUPT_EOT_DONE));
}

/**
 * @brief Transmisión básica de texto fijo.
 */
void Example_BasicText(void)
{
    DL_GPIO_clearPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
    UART_Transmit(UART_0_INST, msg_basic, strlen((char*)msg_basic));
    DELAY_MS(500);
    DL_GPIO_setPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
}

/**
 * @brief Transmisión de un número entero de 0–255 (uint8_t).
 */
void Example_SendNumber_U8(uint8_t number)
{
    DL_GPIO_clearPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
    snprintf(buffer, sizeof(buffer), "Numero uint8_t: %u\r\n", number);
    UART_Transmit(UART_0_INST, (uint8_t*)buffer, strlen(buffer));
    DELAY_MS(500);
    DL_GPIO_setPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
}

/**
 * @brief Transmisión de un número entero grande (int).
 */
void Example_SendNumber_Int(int number)
{
    DL_GPIO_clearPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
    snprintf(buffer, sizeof(buffer), "Numero int: %d\r\n", number);
    UART_Transmit(UART_0_INST, (uint8_t*)buffer, strlen(buffer));
    DELAY_MS(500);
    DL_GPIO_setPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
}

/**
 * @brief Ejemplo de colores en terminal mediante secuencias ANSI.
 */
void Example_Colors(int number)
{
    DL_GPIO_clearPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
    snprintf(buffer, sizeof(buffer), COLOR_RED    "Rojo:   %d\r\n"   COLOR_RESET, number);
    UART_Transmit(UART_0_INST, (uint8_t*)buffer, strlen(buffer));
    DELAY_MS(500);
    DL_GPIO_setPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);

    DL_GPIO_clearPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
    snprintf(buffer, sizeof(buffer), COLOR_GREEN  "Verde:  %d\r\n"   COLOR_RESET, number);
    UART_Transmit(UART_0_INST, (uint8_t*)buffer, strlen(buffer));
    DELAY_MS(500);
    DL_GPIO_setPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);

    DL_GPIO_clearPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
    snprintf(buffer, sizeof(buffer), COLOR_YELLOW "Amarillo: %d\r\n" COLOR_RESET, number);
    UART_Transmit(UART_0_INST, (uint8_t*)buffer, strlen(buffer));
    DELAY_MS(500);
    DL_GPIO_setPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);

    DL_GPIO_clearPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
    snprintf(buffer, sizeof(buffer), COLOR_BLUE   "Azul:   %d\r\n"   COLOR_RESET, number);
    UART_Transmit(UART_0_INST, (uint8_t*)buffer, strlen(buffer));
    DELAY_MS(500);
    DL_GPIO_setPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
}
