/**
 * @file    main.c
 * @brief   StepperWithTimer: control de un motor paso a paso 28BYJ-48 (driver ULN2003) en la WeAct MSPM0G3507.
 *
 * - Bobinas: IN1 = PA5, IN2 = PA6, IN3 = PA3, IN4 = PA4.
 * - TIMER_DELAY (TIMG0): cuenta en microsegundos y fija el tiempo entre pasos según las RPM.
 *
 * El programa repite una secuencia de pruebas en half-step y full-step, girando
 * en sentido horario y antihorario.
 */

/* Includes ------------------------------------------------------------------*/
#include "ti_msp_dl_config.h"

/* USER CODE BEGIN PD */
#define STEPS_PER_REV 4096  /**< Medios pasos (half-step) por vuelta del eje de salida */
#define CLOCKWISE 0
#define COUNTER_CLOCKWISE 1
/* USER CODE END PD */

/* USER CODE BEGIN PM */
#define DELAY_MS(ms)  delay_cycles((CPUCLK_FREQ / 1000) * (ms))
/* USER CODE END PM */

/* USER CODE BEGIN PFP */

/**
 * @brief Genera un retardo en microsegundos utilizando un timer (TIMER_DELAY, TIMG0).
 *
 * El timer debe estar configurado en SysConfig con:
 * - Reloj: BUSCLK a 32 MHz, dividido entre 8
 * - Prescaler: 4 (32 MHz / 8 / 4 = 1 MHz)
 * - Modo: Periodic Up, periodo de 65.536 ms (LOAD = 65535)
 *
 * Cada incremento del contador representa 1 microsegundo.
 *
 * @param timer Timer a utilizar.
 * @param us Tiempo del retardo en microsegundos.
 */
void delay_us(GPTIMER_Regs *timer, uint16_t us);

/**
 * @brief Espera el tiempo entre medios pasos correspondiente a las RPM deseadas.
 *
 * Calculado para half-step. En full-step (2048 pasos/rev) debe llamarse dos veces por paso.
 *
 * @param rpm Revoluciones por minuto deseadas (mínimo 1; valores menores se tratan como 1).
 */
void stepper_set_rpm(int rpm);


/**
 * @brief Activa las bobinas del motor en modo de medio paso (half-step).
 *
 * El medio paso proporciona mayor resolución (8 medios pasos por secuencia).
 *
 * @param step Número de paso actual (0 a 7).
 */
void stepper_half_drive(int step);


/**
 * @brief Activa las bobinas del motor en modo de paso completo (full-step).
 *
 * Este modo utiliza 4 pasos por secuencia.
 *
 * @param step Número de paso actual (0 a 3).
 */
void stepper_full_drive(int step);


/**
 * @brief Gira el motor una cantidad específica de grados, en la dirección y velocidad deseadas.
 *
 * Internamente usa el modo half-step (8 medios pasos por secuencia).
 *
 * @param angle Ángulo a girar en grados.
 * @param direction Dirección del giro (0 = horario, 1 = antihorario).
 * @param rpm Revoluciones por minuto deseadas.
 */
void stepper_step_angle(float angle, int direction, int rpm);

/**
 * @brief Resetea los pines del motor paso a paso a su estado inicial.
 */
void reset_stepper_pins();
/* USER CODE END PFP */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
    SYSCFG_DL_init();   /* Reloj, GPIO y timer, todo lo configurado en StepperWithTimer.syscfg */

    /* USER CODE BEGIN */
    reset_stepper_pins();
    /* USER CODE END */

    /* Infinite loop */
    while (1)
    {
        // 1. Prueba media vuelta (180 grados) en sentido horario
        for(int i = 0; i < 256; i++) // 256 secuencias x 8 = 2048 medios pasos para 180 grados
        {
            for(int j = 7; j >= 0; j--) // Se itera de 7 a 0 (8 pasos)
            {
                stepper_half_drive(j);
                stepper_set_rpm(13);
            }
        }
        reset_stepper_pins();
        DELAY_MS(1000);



        // 2. Prueba media vuelta (180 grados) en sentido antihorario
        for(int i = 0; i < 256; i++) // 256 secuencias x 8 = 2048 medios pasos para 180 grados
        {
            for(int j = 0; j < 8; j++) // Se itera de 0 a 7 (8 pasos)
            {
                stepper_half_drive(j);
                stepper_set_rpm(13);
            }
        }
        reset_stepper_pins();
        DELAY_MS(1000);


        // 3. Prueba de ángulo (90° horario)
        for(int i= 0; i < 4; i++)
        {
            stepper_step_angle(90, CLOCKWISE, 13);
            reset_stepper_pins();
            DELAY_MS(1000);
        }

        // 4. Prueba de ángulo (90° antihorario)
        for(int i = 0; i < 4; i++)
        {
            stepper_step_angle(90, COUNTER_CLOCKWISE, 13);
            reset_stepper_pins();
            DELAY_MS(1000);
        }

        // 5. Prueba full-step: media vuelta (180 grados) en sentido horario
        for(int i = 0; i < 256; i++) // 256 secuencias x 4 = 1024 pasos completos para 180 grados
        {
            for(int j = 3; j >= 0; j--) // Se itera de 3 a 0 (4 pasos)
            {
                stepper_full_drive(j);
                stepper_set_rpm(13); // Dos veces: un paso completo equivale a dos medios pasos
                stepper_set_rpm(13);
            }
        }
        reset_stepper_pins();
        DELAY_MS(1000);

        // 6. Prueba full-step: media vuelta (180 grados) en sentido antihorario
        for(int i = 0; i < 256; i++) // 256 secuencias x 4 = 1024 pasos completos para 180 grados
        {
            for(int j = 0; j < 4; j++) // Se itera de 0 a 3 (4 pasos)
            {
                stepper_full_drive(j);
                stepper_set_rpm(13); // Dos veces: un paso completo equivale a dos medios pasos
                stepper_set_rpm(13);
            }
        }
        reset_stepper_pins();

        DELAY_MS(2000);
    }
}

/* USER CODE BEGIN */
/**
 * @brief Genera un retardo en microsegundos utilizando un timer (TIMER_DELAY, TIMG0).
 *
 * El timer debe estar configurado en SysConfig con:
 * - Reloj: BUSCLK a 32 MHz, dividido entre 8
 * - Prescaler: 4 (32 MHz / 8 / 4 = 1 MHz)
 * - Modo: Periodic Up, periodo de 65.536 ms (LOAD = 65535)
 *
 * Cada incremento del contador representa 1 microsegundo.
 *
 * @param timer Timer a utilizar.
 * @param us Tiempo del retardo en microsegundos.
 */
void delay_us(GPTIMER_Regs *timer, uint16_t us)
{
    // El contador solo se puede escribir con el timer parado (nota de DL_Timer_setTimerCount)
    DL_TimerG_stopCounter(timer);
    DL_TimerG_setTimerCount(timer, 0);
    DL_TimerG_startCounter(timer);
    while(DL_TimerG_getTimerCount(timer) < us);
}

/**
 * @brief Espera el tiempo entre medios pasos correspondiente a las RPM deseadas.
 *
 * No guarda la velocidad: hay que llamarla después de cada paso (dos veces en full-step).
 *
 * @param rpm Revoluciones por minuto deseadas (mínimo 1; valores menores se tratan como 1).
 */
void stepper_set_rpm (int rpm)
{
    if (rpm < 1) rpm = 1; // Evita división por cero y desbordamiento de uint16_t
    delay_us(TIMER_DELAY_INST, 60000000/STEPS_PER_REV/rpm);
}

/**
 * @brief Activa las bobinas del motor en modo de medio paso (half-step).
 *
 * El medio paso proporciona mayor resolución (8 medios pasos por secuencia).
 *
 * @param step Número de paso actual (0 a 7).
 */
void stepper_half_drive (int step)
{
    if(step < 0 || step > 7) return; // Validación
    switch (step)
    {
    case 0:
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN1_PIN);     // IN1
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN2_PIN);   // IN2
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN3_PIN);   // IN3
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN4_PIN);   // IN4
        break;

    case 1:
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN1_PIN);     // IN1
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN2_PIN);     // IN2
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN3_PIN);   // IN3
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN4_PIN);   // IN4
        break;

    case 2:
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN1_PIN);   // IN1
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN2_PIN);     // IN2
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN3_PIN);   // IN3
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN4_PIN);   // IN4
        break;

    case 3:
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN1_PIN);   // IN1
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN2_PIN);     // IN2
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN3_PIN);     // IN3
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN4_PIN);   // IN4
        break;

    case 4:
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN1_PIN);   // IN1
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN2_PIN);   // IN2
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN3_PIN);     // IN3
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN4_PIN);   // IN4
        break;

    case 5:
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN1_PIN);   // IN1
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN2_PIN);   // IN2
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN3_PIN);     // IN3
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN4_PIN);     // IN4
        break;

    case 6:
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN1_PIN);   // IN1
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN2_PIN);   // IN2
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN3_PIN);   // IN3
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN4_PIN);     // IN4
        break;

    case 7:
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN1_PIN);     // IN1
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN2_PIN);   // IN2
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN3_PIN);   // IN3
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN4_PIN);     // IN4
        break;
    }
}

/**
 * @brief Activa las bobinas del motor en modo de paso completo (full-step).
 *
 * Este modo utiliza 4 pasos por secuencia.
 *
 * @param step Número de paso actual (0 a 3).
 */
void stepper_full_drive(int step)
{
    switch(step)
    {
    case 0:
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN1_PIN);	    // IN1
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN2_PIN);	    // IN2
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN3_PIN);	// IN3
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN4_PIN);	// IN4
        break;

    case 1:
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN1_PIN);	// IN1
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN2_PIN);	    // IN2
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN3_PIN);	    // IN3
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN4_PIN);	// IN4
        break;

    case 2:
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN1_PIN);	// IN1
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN2_PIN);	// IN2
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN3_PIN);	    // IN3
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN4_PIN);	    // IN4
        break;

    case 3:
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN1_PIN);	    // IN1
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN2_PIN);	// IN2
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN3_PIN);	// IN3
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN4_PIN);	    // IN4
        break;
    }
}


/**
 * @brief Gira el motor una cantidad específica de grados, en la dirección y velocidad deseadas.
 *
 * Internamente usa el modo half-step (8 medios pasos por secuencia).
 *
 * @param angle Ángulo a girar en grados.
 * @param direction Dirección del giro (0 = horario, 1 = antihorario).
 * @param rpm Revoluciones por minuto deseadas.
 */
void stepper_step_angle (float angle, int direction, int rpm)
{
    static int phase = 0; // Se conserva entre llamadas para no perder pasos si no se completa una secuencia
    int steps = (int)(angle * STEPS_PER_REV / 360.0f + 0.5f); // Redondeo al medio paso más cercano

    for (int i = 0; i < steps; i++)
    {
        phase = (phase + (direction == CLOCKWISE ? 7 : 1)) % 8; // +7 equivale a -1 (módulo 8)
        stepper_half_drive(phase);
        stepper_set_rpm(rpm);
    }
}

/**
 * @brief Resetea los pines del motor paso a paso a su estado inicial.
 */
void reset_stepper_pins()
{
    DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN1_PIN | STEPPER_IN2_PIN | STEPPER_IN3_PIN | STEPPER_IN4_PIN);
}
/* USER CODE END */
