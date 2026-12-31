# Modulación por Ancho de Pulso (PWM) en MSPM0

[![License](https://img.shields.io/badge/License-MIT-blue.svg)](https://opensource.org/licenses/MIT)
[![MSPM0](https://img.shields.io/badge/Platform-MSPM0G3507-red)](https://www.ti.com/product/MSPM0G3507)
[![SDK](https://img.shields.io/badge/MSPM0_SDK-2.12.00.08-lightgrey)](https://www.ti.com/tool/MSPM0-SDK)

## Índice
- [Modulación por Ancho de Pulso (PWM) en MSPM0](#modulación-por-ancho-de-pulso-pwm-en-mspm0)
  - [Índice](#índice)
  - [Introducción](#introducción)
  - [¿Qué es el PWM y para qué sirve?](#qué-es-el-pwm-y-para-qué-sirve)
  - [Características Principales](#características-principales)
  - [Componentes Requeridos](#componentes-requeridos)
- [Conceptos Básicos](#conceptos-básicos)
  - [Frecuencia y ciclo de trabajo](#frecuencia-y-ciclo-de-trabajo)
  - [Cómo genera el PWM un timer](#cómo-genera-el-pwm-un-timer)
- [PWM en MSPM0](#pwm-en-mspm0)
  - [Elección del timer y de los pines](#elección-del-timer-y-de-los-pines)
  - [Modo ascendente o descendente](#modo-ascendente-o-descendente)
  - [Actualizar el ciclo de trabajo sin pulsos defectuosos](#actualizar-el-ciclo-de-trabajo-sin-pulsos-defectuosos)
- [Cálculo de los Parámetros](#cálculo-de-los-parámetros)
  - [a) Frecuencia](#a-frecuencia)
  - [b) Resolución](#b-resolución)
  - [c) Ciclo de trabajo del LED](#c-ciclo-de-trabajo-del-led)
  - [d) Ángulo del servomotor](#d-ángulo-del-servomotor)
- [Configuración del Proyecto en CCS](#configuración-del-proyecto-en-ccs)
  - [1. Crear el Proyecto](#1-crear-el-proyecto)
  - [2. Configurar el PWM](#2-configurar-el-pwm)
  - [3. Generar el Código](#3-generar-el-código)
  - [4. Conexiones Físicas](#4-conexiones-físicas)
- [Ejemplo 1: Brillo de un LED](#ejemplo-1-brillo-de-un-led)
  - [Código de `PWM_LED`](#código-de-pwm_led)
  - [Explicación de `PWM_LED`](#explicación-de-pwm_led)
- [Ejemplo 2: Control de Servomotores](#ejemplo-2-control-de-servomotores)
  - [Código de `PWM_Servo`](#código-de-pwm_servo)
  - [Explicación de `PWM_Servo`](#explicación-de-pwm_servo)
  - [Calibrar el servo](#calibrar-el-servo)
- [Cargar el Programa en la Placa](#cargar-el-programa-en-la-placa)
- [¿Por qué funciona así?](#por-qué-funciona-así)
- [Equivalencia con STM32 HAL](#equivalencia-con-stm32-hal)
- [Resultado Esperado](#resultado-esperado)
- [Estructura del Directorio](#estructura-del-directorio)
- [Próximas Implementaciones](#próximas-implementaciones)
- [Referencias](#referencias)
- [Licencia](#licencia)

## Introducción
Este tutorial genera señales **PWM** (*Pulse Width Modulation*) con los timers de la **WeAct MSPM0G3507 Core Board**. El timer cambia el pin por hardware: una vez arrancado, la señal sigue saliendo sin que la CPU intervenga.

Incluye dos ejemplos:
- **Brillo de un LED** (`PWM_LED`): PWM a 1 kHz. El LED se enciende y se apaga de forma gradual.
- **Control de dos servomotores** (`PWM_Servo`): PWM a 50 Hz. Es la versión MSPM0 del [tutorial de PWM en STM32](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/PWM), con la misma secuencia de movimientos.

Respecto a STM32 cambian tres cosas:
- **El reloj se divide en dos etapas**, como en los demás tutoriales de timers.
- **El modo por defecto cuenta hacia abajo**, y en él el valor de comparación funciona al revés que en STM32. Aquí se elige el modo ascendente.
- **El valor de comparación se aplica al instante** si no se indica lo contrario. Hay que pedir que espere al siguiente periodo, algo que la HAL de STM32 ya hace por ti.

>[!Tip]
>Este tutorial parte del [TimerInterrupt](/PerifericosBasicos/TimerInterrupt/README.md), donde se explican el divisor, el *prescaler* y `LOAD`. Si no lo has hecho, empieza por ahí: aquí solo se aplican las fórmulas.

## ¿Qué es el PWM y para qué sirve?
Un pin digital solo puede estar a 3,3 V o a 0 V. El **PWM** (modulación por ancho de pulso) consigue valores intermedios encendiéndolo y apagándolo muy rápido: si pasa la mitad del tiempo encendido, un LED se ve a media luz. Lo que cambia no es la tensión, sino **cuánto tiempo** está en alto.

Sirve para regular el brillo de un LED, la velocidad de un motor o la posición de un servomotor.

**Pasos generales para generar PWM**
1. En SysConfig, añade un módulo `TIMER - PWM`: elige la frecuencia y el pin de salida ([paso 2](#2-configurar-el-pwm)).
2. Llama a `SYSCFG_DL_init()` y arranca el timer con `DL_TimerG_startCounter()`. La señal ya sale sola.
3. Cambia el tiempo en alto cuando quieras con `DL_TimerG_setCaptureCompareValue()`.

>[!Tip]
>Si algún término no te suena, búscalo en el [glosario](/PerifericosBasicos/README.md#glosario).

## Características Principales
- ✅ Configuración del módulo `TIMER - PWM` de SysConfig.
- ✅ Cálculo de la frecuencia, la resolución y el ciclo de trabajo.
- ✅ Timer a 1 MHz: el valor de comparación es directamente el ancho del pulso en **microsegundos**.
- ✅ Cambio del ciclo de trabajo sincronizado con el periodo, sin pulsos defectuosos.
- ✅ Ciclo de trabajo de 0 % y 100 % sin casos raros.
- ✅ Dos canales independientes con un solo timer (`TIMG7`).
- ✅ Límites de pulso ajustables para calibrar los servos (los dos comparten los mismos límites).

## Componentes Requeridos
- [Code Composer Studio 12.8.1](https://www.ti.com/tool/CCSTUDIO) con TI Clang 3.2.2.LTS.
- [MSPM0 SDK 2.12.00.08](https://www.ti.com/tool/MSPM0-SDK) y [SysConfig 1.28.0](https://www.ti.com/tool/SYSCONFIG).
- Placa WeAct MSPM0G3507 Core Board V1.0 (MSPM0G3507SRHBR, VQFN-32).
- WCH-LinkE en modo DAP y [TI OpenOCD](https://www.ti.com/tool/download/CCSTUDIO-OPENOCD) 1.5.2 (igual que en el [Blink](/PerifericosBasicos/HelloWorld/README.md#cargar-el-programa-en-la-placa)).
- Protoboard, cables y cable USB-C para alimentar la placa.
- Para `PWM_LED`: 1 LED y 1 resistencia de 330 Ω.
- Para `PWM_Servo`: 1 o 2 servomotores de 50 Hz (SG90, MG90S…) y una **fuente de 5 V** para ellos (1 A o más).
- Opcional: osciloscopio o analizador lógico para medir la señal.

# Conceptos Básicos

## Frecuencia y ciclo de trabajo
Una señal PWM repite siempre el mismo periodo y solo cambia el tiempo que pasa en alto:

```
          ┌─────┐              ┌─────┐
   25 %   │     │              │     │
        ──┘     └──────────────┘     └──────────────
          ┌───────────────┐    ┌───────────────┐
   75 %   │               │    │               │
        ──┘               └────┘               └────
          |<---- T ----------->|
```

- **Frecuencia** ($f_{PWM} = 1/T$): cuántas veces por segundo se repite el periodo.
- **Ciclo de trabajo** (*duty cycle*, $D$): porcentaje del periodo que la señal pasa en alto.

Los dos ejemplos usan el PWM de forma distinta:

| | LED | Servomotor |
|---|---|---|
| Qué importa | El **porcentaje** en alto | La **duración** del pulso |
| Frecuencia | Cualquiera que el ojo no note (aquí, 1 kHz) | 50 Hz |
| Efecto | Más ciclo de trabajo, más brillo | Cada ancho de pulso corresponde a un ángulo |

## Cómo genera el PWM un timer
El timer cuenta de 0 a `LOAD` y vuelve a empezar. Un segundo registro, **`CC`** (*Capture/Compare*), marca cuándo baja la señal:

```
CTR:   0 → 1 → … → CC → … → LOAD → 0 → 1 → …
       ▲           ▲               ▲
     sube         baja            sube
Pin:   ┌───────────┐               ┌────────
     ──┘           └───────────────┘
```

- **`LOAD` fija la frecuencia.** Es el equivalente del `ARR` de STM32.
- **`CC` fija el ciclo de trabajo.** Es el equivalente del `CCR`.

Cada timer tiene un solo contador, pero varios canales con su propio `CC`. Por eso los canales de un mismo timer comparten frecuencia y pueden tener ciclos de trabajo distintos.

# PWM en MSPM0

## Elección del timer y de los pines
No todos los timers sirven igual. Para cambiar el ciclo de trabajo sin pulsos defectuosos hace falta un registro `CC` con copia intermedia (*shadow CC*), y `TIMG0` y `TIMG8` no lo tienen:

| Timer | Canales | *Prescaler* | *Shadow CC* | Pines (canal 0 / canal 1) en la WeAct |
|---|---|---|---|---|
| **`TIMG7`** | 2 | ✅ | ✅ | **`PA26` / `PA27`**, `PA23` / `PA24`, `PA17` / `PA18`, `PA3` / `PA4` |
| `TIMG6` | 2 | ✅ | ✅ | `PA5` / `PA6`, `PA21` / `PA22` |
| `TIMG12` | 2 | ❌ (32 bits) | ✅ | `PA14` / `PA25` |
| `TIMA0`, `TIMA1` | 4 y 2 | ✅ | ✅ | Varios. Útiles para motores: tienen tiempo muerto y entrada de fallo |
| `TIMG0`, `TIMG8` | 2 | ✅ | ❌ | Varios |

Este tutorial usa **`TIMG7`** en `PA26` y `PA27`, dos pines que no emplea ningún otro ejemplo.

>[!Note]
>- El LED externo de los tutoriales anteriores (`PA14`) solo puede salir por `TIMG12`. Por eso aquí cambia de pin.
>- `PA18` es el botón de la placa y el pin de arranque del *bootloader*: no lo uses como salida.

## Modo ascendente o descendente
SysConfig ofrece dos modos *edge-aligned* (alineados al borde: todos los pulsos empiezan justo al inicio del periodo). La señal sale igual, pero `CC` significa lo contrario:

| `PWM Mode` | La señal sube en | Baja en | Ciclo de trabajo | Si aumentas `CC` |
|---|---|---|---|---|
| `Edge-aligned Down Counting` (por defecto) | `LOAD` | `CC`, bajando | $1 - \frac{CC + 1}{LOAD + 1}$ | **Baja** |
| **`Edge-aligned Up Counting`** (este tutorial) | 0 | `CC`, subiendo | $\frac{CC}{LOAD + 1}$ | **Sube**, como en STM32 |

>[!Warning]
>Si dejas el modo por defecto y copias la lógica de STM32, el brillo del LED queda invertido. En el servo es peor: un pulso de 1 ms se convierte en uno de 19 ms.

## Actualizar el ciclo de trabajo sin pulsos defectuosos
Por defecto, un valor nuevo de `CC` se aplica **en cuanto se escribe**. Si el servo recibe un pulso de 2500 µs, el contador va por 1000 y escribes `CC = 500`, el contador ya pasó por 500: no baja la señal en todo ese periodo y sale un pulso de 20 ms.

La solución es la opción **`Channel Update Mode`** en la variante que empieza por `Capture Compare value has effect one TIMCLK cycle after timer counter reaches 0` (`TIMCLK` es el reloj con el que cuenta el timer, aquí 1 MHz). El valor nuevo espera en la copia intermedia y se aplica al empezar el siguiente periodo. En STM32 lo hace la HAL, que activa la precarga del `CCR` en `HAL_TIM_PWM_ConfigChannel()`.

>[!Note]
>Con esta opción, el **primer pulso** después de arrancar el timer puede no tener el ancho pedido, porque la copia aún no se ha transferido. En un LED o un servo no se nota. Tenlo en cuenta si controlas algo más delicado.

# Cálculo de los Parámetros

## a) Frecuencia
Los dos ejemplos usan el mismo reloj de timer: **1 MHz**, es decir, 1 µs por cuenta. Es el mismo reparto que en el [StepperWithTimer](/PerifericosBasicos/StepperWithTimer/README.md#a-timer-con-pasos-de-1-µs):

$$f_{timer} = \frac{f_{BUSCLK}}{DIV \times PRESC} = \frac{32\,000\,000}{8 \times 4} = 1\,000\,000\ Hz$$

El número de cuentas por periodo es:

$$n = LOAD + 1 = \frac{f_{timer}}{f_{PWM}}$$

| Ejemplo | $f_{PWM}$ | $n$ | `LOAD` |
|---|---|---|---|
| `PWM_LED` | 1 kHz | 1 000 000 / 1000 = **1000** | 999 |
| `PWM_Servo` | 50 Hz | 1 000 000 / 50 = **20 000** | 19 999 |

>[!Important]
>En el módulo PWM se escribe $n$ en `PWM Period Count`, **sin restar 1**: DriverLib lo hace al cargar `LOAD`. En STM32, en cambio, `Counter Period` lleva el valor ya restado.

## b) Resolución
$n$ es también el número de pasos en que puedes dividir el ciclo de trabajo. Cuanto más alta es la frecuencia del PWM, menos pasos quedan:

| $f_{PWM}$ | Pasos con $f_{timer}$ = 1 MHz | Pasos con $f_{timer}$ = 32 MHz (sin dividir) |
|---|---|---|
| 50 Hz | 20 000 | No cabe en 16 bits (640 000) |
| 1 kHz | 1000 (0,1 %) | 32 000 |
| 20 kHz | 50 (2 %) | 1600 (0,06 %) |

Para frecuencias altas, por ejemplo los 20 kHz habituales en motores de corriente continua, baja el divisor y el *prescaler*. En los timers de 16 bits, `PWM Period Count` admite como máximo 65 535.

## c) Ciclo de trabajo del LED

$$CC = \frac{D \times n}{100} \qquad\Rightarrow\qquad D = 25\ \%:\quad CC = \frac{25 \times 1000}{100} = 250$$

Los extremos merecen atención:
- **100 %**: `CC` = 1000. El contador solo llega a 999, así que la señal nunca baja.
- **0 %**: con `CC` = 0, "subir" y "bajar" coinciden en la misma cuenta. El manual no indica cuál gana, y en los foros de TI hay casos en que la salida queda en el nivel contrario. Para evitarlo, el código **fuerza la salida a bajo** con `DL_Timer_overrideCCPOut()`. `CCP` es el nombre que da TI al pin de salida de un canal, y las funciones `DL_Timer_…` sirven para cualquier tipo de timer.

## d) Ángulo del servomotor
Con 1 µs por cuenta, `CC` es directamente el ancho del pulso en microsegundos. El ángulo se convierte con una recta entre los dos extremos:

$$CC = 500 + \acute{a}ngulo \times \frac{2500 - 500}{180}$$

| Ángulo | Ancho de pulso | `CC` | Ciclo de trabajo | `CCR` en STM32 (2 µs por cuenta) |
|---|---|---|---|---|
| 0° | 0,5 ms | 500 | 2,5 % | 250 |
| 90° | 1,5 ms | 1500 | 7,5 % | 750 |
| 180° | 2,5 ms | 2500 | 12,5 % | 1250 |

Cada grado son unos 11,1 µs, así que la resolución de 1 µs sobra.

>[!Note]
>La tabla usa el recorrido completo, de 500 a 2500 µs. El ejemplo arranca con unos límites más prudentes, de **1000 a 2000 µs**, para no forzar el servo. Con ellos, un servo típico gira la mitad (unos 90°) hasta que los amplíes al [calibrarlo](#calibrar-el-servo).

# Configuración del Proyecto en CCS

Los dos ejemplos se configuran igual. Solo cambian el periodo, el número de canales y el ciclo de trabajo inicial.

## 1. Crear el Proyecto
Sigue los pasos 1 a 4 del [Blink](/PerifericosBasicos/HelloWorld/README.md#configuración-del-proyecto-en-ccs) con estos nombres:

  | Elemento | Nombre original | Nombre nuevo |
  |---|---|---|
  | Proyecto | `empty_mspm0g3507_nortos_ticlang` | `PWM_LED` (o `PWM_Servo`) |
  | Código fuente | `empty_mspm0g3507.c` | `main.c` |
  | Configuración | `empty_mspm0g3507.syscfg` | `PWM_LED.syscfg` (o `PWM_Servo.syscfg`) |

  No te olvides de cambiar el encapsulado a **`VQFN-32(RHB)`** y de bajar la optimización a **`0`**.

  >[!Tip]
  >¿Prefieres partir de los proyectos ya hechos? Impórtalos como se explica en [Usar un proyecto ya hecho](/PerifericosBasicos/README.md#usar-un-proyecto-ya-hecho). Los pasos siguientes te servirán para entender su configuración.

## 2. Configurar el PWM
En SysConfig, en la columna izquierda, busca `MSPM0 Driver Library` > **`TIMER - PWM`** y haz clic en `ADD`. Es un módulo distinto del `TIMER` de los tutoriales anteriores.

  | Campo | `PWM_LED` | `PWM_Servo` | Por qué |
  |---|---|---|---|
  | `Name` | `PWM_0` | `PWM_0` | SysConfig forma las macros con él: `PWM_0_INST`… |
  | `Timer Clock Source` | `BUSCLK` | `BUSCLK` | 32 MHz |
  | `Timer Clock Divider` | `Divided by 8` | `Divided by 8` | 32 MHz → 4 MHz |
  | `Timer Clock Prescale` | `4` | `4` | 4 MHz → 1 MHz |
  | `PWM Period Count` | `1000` | `20000` | 1 kHz / 50 Hz |
  | `Start Timer` | ❌ | ❌ | Se arranca en `main()` |
  | `PWM Mode` | `Edge-aligned Up Counting` | `Edge-aligned Up Counting` | `CC` funciona como en STM32 |
  | `PWM Channel(s)` | Solo el canal 0 | Canales 0 y 1 | Un canal por salida |

  Al marcar un canal aparece más abajo su propio apartado (`PWM Channel 0`, `PWM Channel 1`). En **cada canal** activo:

  | Campo | `PWM_LED` | `PWM_Servo` | Por qué |
  |---|---|---|---|
  | `Desired Duty Cycle (%)` | `0` | `7.5` | Valor inicial. Después lo cambia el programa |
  | `Invert Channel` | ❌ | ❌ | El pulso es el nivel alto |
  | `Channel Update Mode` | `… after timer counter reaches 0` | `… after timer counter reaches 0` | Sin pulsos defectuosos |

  >[!Warning]
  >Hay varias opciones de `Channel Update Mode` que contienen `reaches 0`. Elige la que **termina** ahí, sin `or in a LOAD event` ni `and repeat count is also 0`.

  Y en `PinMux`:

  | Campo | Valor |
  |---|---|
  | `Timer Peripheral` | `TIMG7` |
  | `Capture/Compare Pin 0` | `PA26` (pin 30) |
  | `Capture/Compare Pin 1` (solo `PWM_Servo`) | `PA27` (pin 31) |

  Comprueba los campos calculados:

  | Campo calculado | `PWM_LED` | `PWM_Servo` |
  |---|---|---|
  | `Calculated Clock Frequency (Hz)` | 1 MHz | 1 MHz |
  | `Calculated PWM Frequency (Hz)` | 1 kHz | 50 Hz |

  >[!Note]
  >- SysConfig avisa de que el periférico no conserva sus registros en `STOP` ni `STANDBY`. Es solo informativo: este tutorial no usa esos modos.
  >- Si aparece un error de *Shadow Capture Compare*, el timer elegido no lo admite. Comprueba que has puesto `TIMG7`.

## 3. Generar el Código
Compila con `Ctrl + B`. En `Debug/syscfg/ti_msp_dl_config.h` aparecen las macros (`PWM_LED` solo tiene las del canal 0):

  ```C
  #define PWM_0_INST              TIMG7
  #define PWM_0_INST_CLK_FREQ     1000000
  #define GPIO_PWM_0_C0_PIN       DL_GPIO_PIN_26
  #define GPIO_PWM_0_C0_IDX       DL_TIMER_CC_0_INDEX    // Canal 0
  #define GPIO_PWM_0_C1_PIN       DL_GPIO_PIN_27
  #define GPIO_PWM_0_C1_IDX       DL_TIMER_CC_1_INDEX    // Canal 1
  ```

  Y en `ti_msp_dl_config.c`, la inicialización. Esta es la de `PWM_Servo`, resumida al canal 0 y con comentarios añadidos:

  ```C
  static const DL_TimerG_ClockConfig gPWM_0ClockConfig = {
      .clockSel    = DL_TIMER_CLOCK_BUSCLK,
      .divideRatio = DL_TIMER_CLOCK_DIVIDE_8,            // DIV
      .prescale    = 3U                                  // PRESC − 1
  };

  static const DL_TimerG_PWMConfig gPWM_0Config = {
      .pwmMode           = DL_TIMER_PWM_MODE_EDGE_ALIGN_UP,
      .period            = 20000,                        // DriverLib carga LOAD = 19 999
      .isTimerWithFourCC = false,
      .startTimer        = DL_TIMER_STOP,                // Start Timer sin marcar
  };

  SYSCONFIG_WEAK void SYSCFG_DL_PWM_0_init(void) {
      DL_TimerG_setClockConfig(PWM_0_INST, (DL_TimerG_ClockConfig *) &gPWM_0ClockConfig);
      DL_TimerG_initPWMMode(PWM_0_INST, (DL_TimerG_PWMConfig *) &gPWM_0Config);
      /* ... control del contador y de la salida ... */

      DL_TimerG_setCaptCompUpdateMethod(PWM_0_INST,      // CC se aplica al empezar el periodo
          DL_TIMER_CC_UPDATE_METHOD_ZERO_EVT, DL_TIMERG_CAPTURE_COMPARE_0_INDEX);
      DL_TimerG_setCaptureCompareValue(PWM_0_INST, 1499, DL_TIMER_CC_0_INDEX);   // 7,5 %

      DL_TimerG_enableClock(PWM_0_INST);
      DL_TimerG_setCCPDirection(PWM_0_INST, DL_TIMER_CC0_OUTPUT | DL_TIMER_CC1_OUTPUT);
  }
  ```

  >[!Note]
  >SysConfig calcula `1499` y no `1500` porque considera que el pulso dura `CC + 1` cuentas, mientras que el manual lo describe como el tiempo de 0 a `CC`. La diferencia es de 1 µs: 0,09° en el servo y 0,1 % en el LED.

## 4. Conexiones Físicas

**`PWM_LED`**

  ```
  PA26 ──[330 Ω]──▶|── GND      LED externo (activo en alto)
                  LED
  ```

**`PWM_Servo`**

  | Cable del servo | Color habitual | Conexión |
  |---|---|---|
  | Señal, servo 1 | Naranja o amarillo | `PA26` |
  | Señal, servo 2 | Naranja o amarillo | `PA27` |
  | Alimentación | Rojo | `5V` de la **fuente externa** |
  | GND | Marrón o negro | `GND` de la fuente **y** `GND` de la placa |

  >[!Caution]
  >- No alimentes los servos desde el pin de 3,3 V de la placa. Al arrancar consumen cientos de mA y pueden reiniciar o dañar la placa.
  >- Une los **GND** de la fuente y de la placa. Sin un GND común, el servo no reconoce la señal.
  >- `PA26` y `PA27` no son tolerantes a 5 V: conecta a ellos solo el cable de señal.
  >- El servo se moverá en cuanto arranque el programa. Deja libre su recorrido.

  La mayoría de los servos de 5 V aceptan una señal de 3,3 V. Si el tuyo no responde, intercala un adaptador de niveles (un módulo que pasa la señal de 3,3 V a 5 V) en el cable de señal.

# Ejemplo 1: Brillo de un LED

## Código de `PWM_LED`
Está en [`main.c`](/PerifericosBasicos/PWM/PWM_LED/main.c). Aquí se omiten las marcas `USER CODE`:

```C
/**
 * @file    main.c
 * @brief   PWM_LED: brillo de un LED con PWM a 1 kHz en la WeAct MSPM0G3507.
 *
 * PWM_0 (TIMG7), canal 0 en PA26. El LED se enciende y se apaga de forma gradual.
 */

#include "ti_msp_dl_config.h"

#define DELAY_MS(ms)   delay_cycles((CPUCLK_FREQ / 1000) * (ms))
#define FADE_STEP_MS   10U   /* Tiempo en cada nivel de brillo: 100 niveles x 10 ms = 1 s */

static void PWM_SetDuty(GPTIMER_Regs *timer, DL_TIMER_CC_INDEX channel, uint32_t percent);

int main(void)
{
    SYSCFG_DL_init();
    DL_TimerG_startCounter(PWM_0_INST);      /* Equivalente a HAL_TIM_PWM_Start() */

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
```

## Explicación de `PWM_LED`
- **`DL_TimerG_startCounter()`** arranca el contador y, con él, la señal. Equivale a `HAL_TIM_PWM_Start()`, pero una sola llamada arranca todos los canales del timer.
- **`PWM_SetDuty()` lee el periodo del timer** en lugar de tenerlo escrito. Si cambias `PWM Period Count` en SysConfig, el código no cambia.
- **El 0 % se fuerza por software**, como se explica en el [apartado c](#c-ciclo-de-trabajo-del-led). Cualquier otro valor quita ese forzado y vuelve al PWM normal.
- **La CPU solo cambia el brillo.** Durante `DELAY_MS()` no hace nada y la señal sigue saliendo.

>[!Tip]
>El ojo no percibe el brillo de forma lineal: el LED parece subir muy rápido al principio y apenas cambiar al final. Para un efecto más uniforme, eleva el valor al cuadrado: `PWM_SetDuty(PWM_0_INST, GPIO_PWM_0_C0_IDX, duty * duty / 100);`.

# Ejemplo 2: Control de Servomotores

## Código de `PWM_Servo`
Está en [`main.c`](/PerifericosBasicos/PWM/PWM_Servo/main.c). Aquí se omiten las marcas `USER CODE`:

```C
/**
 * @file    main.c
 * @brief   PWM_Servo: control de dos servomotores con PWM a 50 Hz en la WeAct MSPM0G3507.
 *
 * PWM_0 (TIMG7): servo 1 en PA26 (canal 0) y servo 2 en PA27 (canal 1).
 * El timer cuenta a 1 MHz: el valor de comparación es el ancho del pulso en µs.
 */

#include "ti_msp_dl_config.h"

#define DELAY_MS(ms)   delay_cycles((CPUCLK_FREQ / 1000) * (ms))

#define SERVO_MIN_US   1000U   /* Pulso para 0°.   Ajústalo a tu servo */
#define SERVO_MAX_US   2000U   /* Pulso para 180°. Ajústalo a tu servo */

static void Servo_SetAngle(GPTIMER_Regs *timer, DL_TIMER_CC_INDEX channel, uint32_t angle);

int main(void)
{
    SYSCFG_DL_init();
    DL_TimerG_startCounter(PWM_0_INST);      /* Arranca los dos canales a la vez */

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
```

## Explicación de `PWM_Servo`
- **`Servo_SetAngle()`** equivale a `set_servo_angle()` de la versión STM32. Usa aritmética entera en lugar de `float`, porque el Cortex-M0+ no tiene unidad de punto flotante.
- **Orden de las operaciones**: primero se multiplica y después se divide. Al revés, la división entera perdería los decimales.
- **La función no espera a que el servo llegue.** Solo cambia el pulso; el servo tarda unas décimas de segundo en moverse. De eso se encarga `DELAY_MS(1000)`.
- **Un ángulo mayor de 180 se limita.** Un pulso demasiado largo empuja el servo contra su tope mecánico, donde se calienta y puede dañarse.

## Calibrar el servo
El ejemplo trae valores prudentes: `SERVO_MIN_US` = `1000` y `SERVO_MAX_US` = `2000`. Para recorrer los 180° hay que ampliarlos hasta cerca de 500 y 2500 µs (los de la versión STM32), pero **no todos los servos los alcanzan**: algunos llegan a su tope antes.

1. Graba el ejemplo tal cual y comprueba que los dos servos se mueven sin zumbar.
2. Amplía cada límite en pasos de 50 µs y observa el servo en 0° y en 180°. Después de cada cambio hay que compilar y grabar de nuevo.
3. Si zumba, vibra o se calienta en un extremo, está forzando el tope. Retrocede un paso.

>[!Note]
>El oscilador interno del MSPM0 puede desviarse hasta un 2,6 %, y el pulso se desvía en la misma proporción. En un pulso de 2500 µs son unos 65 µs, es decir, unos 6°. La calibración con tu placa y tu servo compensa también este error.

# Cargar el Programa en la Placa

>[!Warning]
>Con `PWM_Servo`, los servos se mueven **en cuanto termina la grabación** o se reinicia la placa. Deja libre su recorrido antes de grabar.

Compila el proyecto en CCS (`Ctrl + B`). Si importaste el proyecto del repositorio, usa su script, desde la raíz:

```bash
./scripts/flash.sh PWM_LED
```

Si lo creaste tú, usa OpenOCD desde la carpeta del proyecto:

```bash
openocd -f interface/cmsis-dap.cfg -c "cmsis-dap vid_pid 0x1a86 0x8012" \
        -c "adapter speed 1000" -f target/ti_mspm0.cfg \
        -c "program Debug/PWM_LED.out verify reset exit"
```

Para el otro ejemplo, cambia el nombre por `PWM_Servo`.

>[!Tip]
>Con el programa detenido en GDB, `print TIMG7->COUNTERREGS.LOAD` debe dar `999` en `PWM_LED` y `19999` en `PWM_Servo`. `print TIMG7->COUNTERREGS.CC_01[0]` muestra el valor de comparación del canal 0.

>[!Caution]
>**No mantengas pulsado el botón de `PA18` al grabar, al pulsar `NRST` ni al conectar la placa**: arrancaría el *bootloader* en lugar de tu programa (ver el [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md#cargar-el-programa-en-la-placa)).

# ¿Por qué funciona así?

- **El pin lo controla el timer, no el GPIO.** El IOMUX conecta `PA26` a la salida del canal 0 de `TIMG7`, como la *Alternate Function* de STM32. `DL_GPIO_setPins()` ya no tiene efecto sobre él.
- **No hay interrupciones.** El hardware sube y baja la señal al comparar el contador con `CC`. Por eso no hace falta `NVIC_EnableIRQ()`, y una ISR larga no altera el pulso.
- **El LED no se ve parpadear a 1 kHz.** Se enciende y se apaga mil veces por segundo, y el ojo percibe la media.
- **Los dos servos comparten timer.** Necesitan la misma frecuencia (50 Hz) y cada uno tiene su propio `CC`.
- **El periodo se cambia con cuidado.** Si quieres variar la frecuencia con el programa en marcha, activa `Enable Shadow Load` en SysConfig o para el contador antes. En `TIMG7`, escribir `LOAD` con el timer contando y sin esa opción no actualiza el periodo.

# Equivalencia con STM32 HAL

| STM32 HAL | MSPM0 DriverLib | Nota |
|---|---|---|
| `TIM2` a 100 MHz, canales 1 y 2 | `TIMG7` a 32 MHz, canales 0 y 1 | En MSPM0 los canales empiezan en 0 |
| `Prescaler` = `199` (2 µs por cuenta) | `Timer Clock Divider` = 8, `Timer Clock Prescale` = 4 (1 µs) | |
| `Counter Period` = `9999` | `PWM Period Count` = `20000` | En MSPM0 no se resta 1 |
| `PWM Generation CHx`, `PWM mode 1` | `PWM Mode` = `Edge-aligned Up Counting` | |
| `Pulse` | `Desired Duty Cycle (%)` o `Counter Compare Value` | Valor inicial |
| `Output compare preload` | `Channel Update Mode` | En MSPM0 hay que activarlo |
| `CH Polarity` | `Invert Channel` | |
| `HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1)` | `DL_TimerG_startCounter(PWM_0_INST)` | Arranca todos los canales |
| `HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_1)` | `DL_TimerG_stopCounter(PWM_0_INST)` | Para todos los canales |
| `__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, x)` | `DL_TimerG_setCaptureCompareValue(PWM_0_INST, x, GPIO_PWM_0_C0_IDX)` | El canal va al final |
| `__HAL_TIM_GET_AUTORELOAD(&htim2)` | `DL_TimerG_getLoadValue(PWM_0_INST)` | |
| `set_servo_angle(&htim2, TIM_CHANNEL_1, 90)` | `Servo_SetAngle(PWM_0_INST, GPIO_PWM_0_C0_IDX, 90)` | |

# Resultado Esperado

**`PWM_LED`**
- El LED se enciende poco a poco durante 1 s y se apaga durante otro segundo, de forma continua.
- En `PA26` se mide una señal de unos 1 kHz cuyo ancho cambia sin parar.

**`PWM_Servo`**, con un paso por segundo:

| Paso | Servo 1 (`PA26`) | Servo 2 (`PA27`) |
|---|---|---|
| 1 | 0° (1 ms) | 180° (2 ms) |
| 2 | 90° (1,5 ms) | 90° (1,5 ms) |
| 3 | 180° (2 ms) | 0° (1 ms) |

Hasta que [calibres los límites](#calibrar-el-servo), el giro real será menor: unos 90° entre los dos extremos.

Con un osciloscopio, la frecuencia se mantiene cerca de 50 Hz y solo cambia el ancho del pulso.

**Si algo falla**

| Síntoma | Causa probable | Qué revisar |
|---|---|---|
| No hay señal en el pin | El contador está parado, o el pin es otro | `DL_TimerG_startCounter()` y `PinMux` |
| El LED está siempre encendido o apagado | LED al revés, o ciclo de trabajo fijo | Polaridad del LED y que el programa no esté detenido |
| El brillo va al revés de lo esperado | Modo descendente, o LED conectado a 3,3 V en lugar de a GND | `PWM Mode` y la conexión del LED |
| El servo no se mueve ni hace fuerza | Falta la alimentación o el GND común | Fuente de 5 V y GND |
| El servo no se mueve, pero la señal es correcta | No reconoce los 3,3 V | Adaptador de niveles |
| El servo vibra o da un tirón al cambiar de ángulo | Alimentación insuficiente, o `CC` se aplica al instante | Fuente de 5 V y `Channel Update Mode` |
| El servo zumba en un extremo | Fuerza su tope mecánico | [Calibrar el servo](#calibrar-el-servo) |
| La placa se reinicia al mover los servos | Cae la tensión por su consumo | Alimentación separada para los servos |
| La frecuencia no es la esperada | Divisor o periodo incorrectos | `Calculated PWM Frequency (Hz)` |
| `use of undeclared identifier 'PWM_0_INST'` | El `Name` del módulo no es `PWM_0` | [Paso 2](#2-configurar-el-pwm) |

# Estructura del Directorio

```
PWM/
├── README.md
├── PWM_LED/                 # Proyecto de CCS: brillo de un LED a 1 kHz
│   ├── main.c
│   └── PWM_LED.syscfg       # Configuración del timer y del pin
└── PWM_Servo/               # Proyecto de CCS: dos servomotores a 50 Hz
    ├── main.c
    └── PWM_Servo.syscfg     # Configuración del timer y de los pines
```

# Próximas Implementaciones
- **Servo con potenciómetro**: leer el ángulo con el ADC, como en la [versión STM32](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/ServomotorPotentiometer).
- **Movimiento suave**: avanzar el servo grado a grado desde la interrupción de un timer, sin bloquear el `while (1)`.
- **Motor de corriente continua**: PWM a 20 kHz con un puente H.
- **Salidas complementarias con tiempo muerto** usando `TIMA0`.

# Referencias
- [MSPM0 G-Series Technical Reference Manual (SLAU846)](https://www.ti.com/lit/ug/slau846/slau846.pdf), capítulo *Timers (TIMx)*, secciones *Edge-Aligned PWM* y *Shadow Load and Shadow Compare*.
- [MSPM0G3507 Datasheet (SLASEX6)](https://www.ti.com/lit/ds/symlink/mspm0g3507.pdf), tabla *TIMx Configurations*, tabla de pines del VQFN-32 y precisión del SYSOSC.
- Foro de TI: [comportamiento con el valor de comparación en 0](https://e2e.ti.com/support/microcontrollers/arm-based-microcontrollers-group/arm-based-microcontrollers/f/arm-based-microcontrollers-forum/1497365/mspm0g3507-timer-in-compare-mode-issue-when-value-compared-equals-0) y [primer periodo con *shadow compare*](https://e2e.ti.com/support/microcontrollers/arm-based-microcontrollers-group/arm-based-microcontrollers/f/arm-based-microcontrollers-forum/1482025/mspm0g3507-duty-cycle-of-first-pwm-period-using-shadow-compare).
- Documentación de DriverLib (incluida en el SDK): `~/ti/mspm0_sdk_2_12_00_08/docs/english/driverlib/mspm0g1x0x_g3x0x_api_guide/`, módulos TIMER y TIMERG.
- Ejemplos del SDK (son para la LaunchPad: copia la lógica, no los pines): `examples/nortos/LP_MSPM0G3507/driverlib/timx_timer_mode_pwm_edge_sleep` y `timx_timer_mode_pwm_edge_sleep_shadow`.
- [Versión STM32 de este tutorial (PWM)](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/PWM).

# Licencia
Este proyecto está bajo la licencia MIT. Consulta el archivo [LICENSE](/LICENSE) para más detalles.
