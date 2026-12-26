/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Controlador de teclado matricial 4x4 con salida UART
 ******************************************************************************
 * @description
 * Este programa implementa un escáner de teclado matricial 4x4 para el microcontrolador MSPM0.
 * Características:
 * - Antirrebote por software con retardo configurable
 * - Detección de pulsaciones de teclas con prevención de repetición
 * - Interfaz por UART con colores ANSI: tecla actual, historial, estadísticas y distribución
 *
 * Requisitos del terminal:
 * - Soporte de secuencias ANSI y UTF-8
 * - Tamaño mínimo de 35 filas x 58 columnas
 *
 * Configuración de hardware:
 * - Filas (R1-R4): Pines de salida configurados como push-pull
 * - Columnas (C1-C4): Pines de entrada con resistencias pull-up
 * - UART0: 115200 baudios, configuración 8N1
 *
 * Keypad Layout:
 *     C1   C2   C3   C4
 * R1  1    2    3    A
 * R2  4    5    6    B
 * R3  7    8    9    C
 * R4  *    0    #    D
 *
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "ti_msp_dl_config.h"
/* Private includes ----------------------------------------------------------*/
#include "stdio.h"
#include "string.h"
#include "ANSII_Codes.h"
/* USER CODE END Includes */

/* USER CODE BEGIN PD */

// Configuración del tiempo de debounce (en milisegundos)
#define DEBOUNCE_TIME       50      // Tiempo mínimo entre lecturas de teclas
#define KEY_REPEAT_TIME     200     // Tiempo antes de permitir la repetición de la misma tecla
#define KEY_RELEASE_TIME    500     // Tiempo de espera antes de borrar la última tecla

#define UI_REFRESH_TIME     500     // Cada cuánto se redibuja una sección, por si el terminal se abre tarde
#define HISTORY_SIZE        10      // Teclas en el historial (si cambia, ajustar el título y el ancho del recuadro)

/* USER CODE END PD */

/* USER CODE BEGIN PM */
#define DELAY_MS(ms)  delay_cycles((CPUCLK_FREQ / 1000) * (ms))

// Piezas de la interfaz
#define EOL           COLOR_RESET CLEAR_TO_LINE_END "\r\n"   // Borra restos de la línea y pasa a la siguiente
#define H_DOUBLE      "═══════════════════════════════════════════════"   // 47 columnas
#define H_SINGLE      "───────────────────────────────────────────────"   // 47 columnas
#define KEY(color, k) " " color k COLOR_WHITE "  │"
#define KEY_ROW(k1, k2, k3, k4)  COLOR_WHITE "║             │" k1 k2 k3 k4 "             ║" EOL
#define KEY_SEPARATOR            COLOR_WHITE "║             ├────┼────┼────┼────┤             ║" EOL
/* USER CODE END PM */

/* USER CODE BEGIN PV */
// Variables de seguimiento del estado del teclado
static uint32_t lastKeyTime = 0;  // Marca de tiempo de la última pulsación de tecla válida
static char lastKey = 0;          // Última tecla presionada
static uint8_t keyReleased = 1;   // Bandera para rastrear si se soltó la tecla

char pressedKey;      // Tecla actual
char keyPressed;      // Tecla devuelta por el último escaneo

// Variables de estado de la interfaz
static char keyHistory[HISTORY_SIZE];     // Buffer circular con las últimas teclas
static uint8_t historyIndex = 0;          // Siguiente posición a escribir en el historial
static uint32_t totalKeysPressed = 0;     // Cuenta total de teclas presionadas

// Partes fijas de la interfaz. Las filas 12 (historial) y 18 (total) se saltan con "\r\n":
// las escribe Terminal_Update()
static const char *const uiSections[] =
{
 // Título (filas 1-4)
 CURSOR_HIDE CURSOR_HOME
 COLOR_CYAN "╔" H_DOUBLE "╗" EOL
 COLOR_CYAN "║         " COLOR_DIM "MONITOR TECLADO MATRICIAL 4x4" COLOR_RESET COLOR_CYAN "         ║" EOL
 COLOR_CYAN "╠" H_DOUBLE "╣" EOL
 EOL,

 // Historial de teclas (filas 8-13)
 CURSOR_POS(8,1) EOL
 COLOR_BLUE "┌" H_SINGLE "┐" EOL
 COLOR_BLUE "│ " COLOR_BRIGHT_CYAN "HISTORIAL DE TECLAS (Últimas 10 teclas):" COLOR_BLUE "      │" EOL
 COLOR_BLUE "├" H_SINGLE "┤" EOL
 "\r\n"
 COLOR_BLUE "└" H_SINGLE "┘" EOL,

 // Estadísticas (filas 14-19)
 CURSOR_POS(14,1) EOL
 COLOR_MAGENTA "┌" H_SINGLE "┐" EOL
 COLOR_MAGENTA "│ " COLOR_BRIGHT_YELLOW "ESTADÍSTICAS:" COLOR_MAGENTA "                                 │" EOL
 COLOR_MAGENTA "├" H_SINGLE "┤" EOL
 "\r\n"
 COLOR_MAGENTA "└" H_SINGLE "┘" EOL,

 // Distribución del teclado y pie (filas 20-35)
 CURSOR_POS(20,1) EOL
 COLOR_WHITE "╔" H_DOUBLE "╗" EOL
 COLOR_WHITE "║            Distribución de teclado            ║" EOL
 COLOR_WHITE "╠" H_DOUBLE "╣" EOL
 COLOR_WHITE "║             ┌────┬────┬────┬────┐             ║" EOL
 KEY_ROW(KEY(COLOR_BLUE, "1"), KEY(COLOR_BLUE, "2"), KEY(COLOR_BLUE, "3"), KEY(COLOR_RED, "A"))
 KEY_SEPARATOR
 KEY_ROW(KEY(COLOR_BLUE, "4"), KEY(COLOR_BLUE, "5"), KEY(COLOR_BLUE, "6"), KEY(COLOR_RED, "B"))
 KEY_SEPARATOR
 KEY_ROW(KEY(COLOR_BLUE, "7"), KEY(COLOR_BLUE, "8"), KEY(COLOR_BLUE, "9"), KEY(COLOR_RED, "C"))
 KEY_SEPARATOR
 KEY_ROW(KEY(COLOR_RED, "*"), KEY(COLOR_BLUE, "0"), KEY(COLOR_RED, "#"), KEY(COLOR_RED, "D"))
 COLOR_WHITE "║             └────┴────┴────┴────┘             ║" EOL
 COLOR_WHITE "╚" H_DOUBLE "╝" EOL
 EOL
 COLOR_DIM COLOR_WHITE "  Estado: " COLOR_GREEN "ACTIVO" COLOR_WHITE
 " | Presiona cualquier tecla para probar..." COLOR_RESET CLEAR_TO_END
};
#define UI_SECTIONS   (sizeof(uiSections) / sizeof(uiSections[0]))

volatile uint32_t g_msTicks = 0;   // Milisegundos desde el arranque
/* USER CODE END PV */

/* USER CODE BEGIN PFP */

uint32_t millis(void);

/**
 * @brief Envía 'size' bytes por UART. Regresa cuando el último byte ha salido por la línea.
 */
static void UART_Transmit(UART_Regs *uart, const uint8_t *data, uint16_t size);

/**
 * @brief Envía por UART una cadena terminada en '\0'
 */
static void UART_Print(const char *text);

/**
 * @brief Limpia el terminal, vacía el historial y dibuja la interfaz completa
 */
static void Terminal_Init(void);

/**
 * @brief Actualiza las partes variables: tecla actual, historial y total
 * @param currentKey: tecla presionada actualmente, o 0 si no hay ninguna
 */
static void Terminal_Update(char currentKey);

/**
 * @brief Agrega una tecla al historial y la suma al total
 */
static void AddToHistory(char key);

/**
 * @brief Escanea el teclado de matriz 4x4 y devuelve la tecla presionada
 * @retval char: carácter ASCII de la tecla presionada, o 0 si no se presionó ninguna tecla
 */
char Read_Keypad(void);
/* USER CODE END PFP */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void)
{
    SYSCFG_DL_init();   /* Reloj + GPIO + UART, todo lo configurado en MatrixKeypad.syscfg */

    /* USER CODE BEGIN */

    char shownKey = 0;             // Tecla mostrada actualmente en pantalla
    uint32_t lastRefreshTime = 0;  // Marca de tiempo del último redibujado periódico
    uint8_t section = 0;           // Siguiente sección a redibujar

    Terminal_Init();

    /* USER CODE END */

    while (1)
    {
        // Escanea la matriz del teclado para detectar pulsaciones de teclas
        keyPressed = Read_Keypad();

        if (keyPressed != 0)
        {
            AddToHistory(keyPressed);
        }

        // Al pulsar o soltar una tecla se actualiza solo lo que cambia (~50 ms de UART). La interfaz
        // completa bloquearía ~280 ms sin escanear el teclado, así que se refresca por secciones.
        if (keyPressed != 0 || lastKey != shownKey)
        {
            Terminal_Update(lastKey);
            shownKey = lastKey;
        }
        else if ((millis() - lastRefreshTime) > UI_REFRESH_TIME)
        {
            lastRefreshTime = millis();

            if (section < UI_SECTIONS)
            {
                UART_Print(uiSections[section++]);
            }
            else
            {
                Terminal_Update(lastKey);
                section = 0;
            }
        }

        // Pequeña pausa para evitar uso excesivo de CPU
        DELAY_MS(10);
    }
}

/* USER CODE BEGIN */

/**
 *
 */
void SysTick_Handler(void)
{
    g_msTicks++;
}

/**
 *
 */
uint32_t millis(void)
{
    return g_msTicks;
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
 * @brief Envía por UART una cadena terminada en '\0'
 */
static void UART_Print(const char *text)
{
    UART_Transmit(UART_0_INST, (const uint8_t*)text, strlen(text));
}

/**
 * @brief Limpia el terminal, vacía el historial y dibuja la interfaz completa
 */
static void Terminal_Init(void)
{
    memset(keyHistory, '_', sizeof(keyHistory));   // '_' = posición vacía

    UART_Print(CLEAR_SCREEN);
    for (size_t i = 0; i < UI_SECTIONS; i++)
    {
        UART_Print(uiSections[i]);
    }
    Terminal_Update(0);
}

/**
 * @brief Actualiza las partes variables: tecla actual, historial y total
 * @param currentKey: tecla presionada actualmente, o 0 si no hay ninguna
 */
static void Terminal_Update(char currentKey)
{
    char text[8];   // Suficiente para "[c] " y para el total con '\0'

    // Tecla actual (filas 5-7)
    if (currentKey != 0)
    {
        snprintf(text, sizeof(text), "[%c]", currentKey);
        UART_Print(CURSOR_POS(5,1) COLOR_GREEN "╔" H_DOUBLE "╗" EOL
                   COLOR_GREEN "║ TECLA ACTUAL: " COLOR_BOLD COLOR_BRIGHT_YELLOW);
        UART_Print(text);
        UART_Print(COLOR_RESET COLOR_GREEN "                             ║" EOL
                   COLOR_GREEN "╚" H_DOUBLE "╝" EOL);
    }
    else
    {
        UART_Print(CURSOR_POS(5,1) COLOR_DIM "╔" H_DOUBLE "╗" EOL
                   COLOR_DIM "║ TECLA ACTUAL: " COLOR_WHITE "[Esperando...]" COLOR_DIM "                  ║" EOL
                   COLOR_DIM "╚" H_DOUBLE "╝" EOL);
    }

    // Historial, de la más nueva a la más antigua (fila 12)
    UART_Print(CURSOR_POS(12,1) COLOR_BLUE "│ " COLOR_YELLOW);
    for (int i = 0; i < HISTORY_SIZE; i++)
    {
        int idx = (historyIndex - 1 - i + HISTORY_SIZE) % HISTORY_SIZE;
        snprintf(text, sizeof(text), "[%c] ", keyHistory[idx]);
        UART_Print(text);
    }
    UART_Print(COLOR_BLUE "      │" EOL);

    // Total de teclas (fila 18). El módulo mantiene el número dentro de sus 5 columnas
    snprintf(text, sizeof(text), "%-5lu", (unsigned long)(totalKeysPressed % 100000));
    UART_Print(CURSOR_POS(18,1) COLOR_MAGENTA "│ Total de Teclas Presionadas:  " COLOR_BRIGHT_GREEN);
    UART_Print(text);
    UART_Print(COLOR_MAGENTA "           │" EOL);
}

/**
 * @brief Agrega una tecla al historial y la suma al total
 */
static void AddToHistory(char key)
{
    keyHistory[historyIndex] = key;
    historyIndex = (historyIndex + 1) % HISTORY_SIZE;
    totalKeysPressed++;
}

/**
 * @brief Escanea el teclado matricial 4x4 para detectar pulsaciones de teclas
 * @details Algoritmo de escaneo
 *          1. Configura todas las filas en HIGH
 *          2. Para cada fila
 *            a) Configura la fila actual en LOW
 *            b) Lee tolas las columnas
 *            c) Si la columna es LOW, la tecla presionada es [fila][columna]
 *            d) Restaura las filas en HIGH
 *          3. Implementa la eliminación de rebotes y la prevención de repetición
 *
 * @note El escaneo del teclado funciona así:
 *          - Poner una fila en LOW a la vez
 *          - Leer los pines de columna (con pull-ups)
 *          - Cuando se pulsa una tecla, conecta la fila con la columna
 *          - El LOW de la fila se propaga a la columna
 *          - Esto crea una lectura LOW en el pin de la columna
 *
 * @retval char: carácter ASCII de la tecla presionada, o 0 si no se presionó ninguna tecla
 */
char Read_Keypad(void)
{
    // Distribución del teclado
    static const char keyMap[4][4] =
    {
     {'1', '2', '3', 'A'}, // Fila 1
     {'4', '5', '6', 'B'}, // Fila 2
     {'7', '8', '9', 'C'}, // Fila 3
     {'*', '0', '#', 'D'}  // Fila 4
    };

    // Definiciones de puerto GPIO para cada fila
    GPIO_Regs* rowPorts[4] = {
                              ROWS_PORT,
                              ROWS_PORT,
                              ROWS_PORT,
                              ROWS_PORT
    };

    // Definiciones de pines GPIO paracada fila
    uint32_t rowPins[4] = {
                           ROWS_R1_PIN,
                           ROWS_R2_PIN,
                           ROWS_R3_PIN,
                           ROWS_R4_PIN
    };

    // Definiciones de puerto GPIO para cada columna
    GPIO_Regs* colPorts[4] ={
                             COLUMNS_PORT,
                             COLUMNS_PORT,
                             COLUMNS_PORT,
                             COLUMNS_PORT
    };

    // Definiciones de pines GPIO paracada columna
    uint32_t colPins[4] = {
                           COLUMNS_C1_PIN,
                           COLUMNS_C2_PIN,
                           COLUMNS_C3_PIN,
                           COLUMNS_C4_PIN
    };

    // Obtener la lectura del tiempo transcurrido
    uint32_t currentTime = millis();

    // COMPROBACIÓN DE REBOTES: Evitar lecturas demasiado frecuentes
    // Si no ha transcurrido suficiente tiempo desde la última lectura, volver inmediatamente
    if ((currentTime - lastKeyTime) < DEBOUNCE_TIME)
    {
        return 0;  // No leer si no ha pasado el tiempo de debounce
    }

    // INICIALIZACIÓN: Configura todos las filas en HIGH antes de escanear
    // Esto asegura empezar en un estadi conocido
    for(int i = 0; i < 4; i++)
    {
        DL_GPIO_setPins(rowPorts[i], rowPins[i]);
    }

    // CICLO DE ESCANEO PRINCIPAL: Verifica cada fila secuencialmente
    for(int row = 0; row < 4; row++)
    {
        // PASO 1: Activar fila actual (LOW)
        DL_GPIO_clearPins(rowPorts[row], rowPins[row]);

        // PASO 2: Pequeño delay para permitir que la señal se estabilice
        // Esto evita lecturas falsas debido a transitorios de conmutación GPIO
        DELAY_MS(1);

        // PASO 3: Lee todas las columnas por fila
        for(int col = 0; col < 4; col++)
        {
            // Comprobar si la columna está en LOW (la tecla presionada conecta la fila a la columna)
            if(DL_GPIO_readPins(colPorts[col], colPins[col]) == 0)
            {
                // Tecla detectada en la posición [fila][columna]
                pressedKey = keyMap[row][col];

                // LÓGICA DE PREVENCIÓN DE REPETICIÓN DE TECLAS:
                // Permitir la misma pulsación de tecla solo si:
                //    1. Es una tecla diferente a la anterior, O
                //    2. Ha transcurrido suficiente tiempo desde la última pulsación de la misma tecla
                if(pressedKey != lastKey || (currentTime - lastKeyTime) > KEY_REPEAT_TIME)
                {
                    // Actualizar el estado de las variables
                    lastKey = pressedKey;
                    lastKeyTime = currentTime;
                    keyReleased = 0;  // Marcar la tecla como presionada actualmente

                    // Restaurar todas las filas a HIGH
                    for(int i = 0; i < 4; i++)
                    {
                        DL_GPIO_setPins(rowPorts[i], rowPins[i]);
                    }

                    return pressedKey;  // Retorna la tecla presionada
                }
            }
        }

        // PASO 4: Restaurar fila actual a HIGH después de comprobar todas las columnas
        DL_GPIO_setPins(rowPorts[row], rowPins[row]);
    }

    // DETECCIÓN DE TECLA LIBERADA:
    // Si no se pulsa ninguna tecla y ha transcurrido suficiente tiempo, se borra la última tecla.
    // Esto permite volver a pulsar la misma tecla después de soltarla.
    if((currentTime - lastKeyTime) > KEY_RELEASE_TIME)
    {
        lastKey = 0;
        keyReleased = 1;
    }

    return 0;   // No hay tecla presionada
}
/* USER CODE END */
