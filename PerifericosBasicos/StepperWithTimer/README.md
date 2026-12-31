# Motor a Pasos con Timer (StepperWithTimer) en MSPM0

[![License](https://img.shields.io/badge/License-MIT-blue.svg)](https://opensource.org/licenses/MIT)
[![MSPM0](https://img.shields.io/badge/Platform-MSPM0G3507-red)](https://www.ti.com/product/MSPM0G3507)
[![SDK](https://img.shields.io/badge/MSPM0_SDK-2.12.00.08-lightgrey)](https://www.ti.com/tool/MSPM0-SDK)

## Índice
- [Motor a Pasos con Timer (StepperWithTimer) en MSPM0](#motor-a-pasos-con-timer-stepperwithtimer-en-mspm0)
  - [Índice](#índice)
  - [Introducción](#introducción)
  - [¿Qué es un motor a pasos y para qué sirve?](#qué-es-un-motor-a-pasos-y-para-qué-sirve)
  - [Características Principales](#características-principales)
  - [Componentes Requeridos](#componentes-requeridos)
- [Funcionamiento del Motor 28BYJ-48](#funcionamiento-del-motor-28byj-48)
  - [Paso completo (full-step)](#paso-completo-full-step)
  - [Medio paso (half-step)](#medio-paso-half-step)
  - [Comparación de los dos modos](#comparación-de-los-dos-modos)
- [Cálculo de los Parámetros](#cálculo-de-los-parámetros)
  - [a) Timer con pasos de 1 µs](#a-timer-con-pasos-de-1-µs)
  - [b) De RPM a microsegundos](#b-de-rpm-a-microsegundos)
  - [c) De grados a medios pasos](#c-de-grados-a-medios-pasos)
- [Configuración del Proyecto en CCS](#configuración-del-proyecto-en-ccs)
  - [1. Crear el Proyecto](#1-crear-el-proyecto)
  - [2. Configurar los Pines del Motor](#2-configurar-los-pines-del-motor)
  - [3. Configurar el Timer](#3-configurar-el-timer)
  - [4. Configurar el LED](#4-configurar-el-led)
  - [5. Generar el Código](#5-generar-el-código)
  - [6. Conexiones Físicas](#6-conexiones-físicas)
- [Implementación del Control](#implementación-del-control)
  - [Retardo en microsegundos: `delay_us()`](#retardo-en-microsegundos-delay_us)
  - [Velocidad: `stepper_set_rpm()`](#velocidad-stepper_set_rpm)
  - [Activar las bobinas: `stepper_half_drive()` y `stepper_full_drive()`](#activar-las-bobinas-stepper_half_drive-y-stepper_full_drive)
  - [Girar un ángulo: `stepper_step_angle()`](#girar-un-ángulo-stepper_step_angle)
  - [Apagar las bobinas: `reset_stepper_pins()`](#apagar-las-bobinas-reset_stepper_pins)
  - [Bucle principal](#bucle-principal)
- [Cargar el Programa en la Placa](#cargar-el-programa-en-la-placa)
- [¿Por qué funciona así?](#por-qué-funciona-así)
- [Limitaciones](#limitaciones)
- [Equivalencia con STM32 HAL](#equivalencia-con-stm32-hal)
- [Resultado Esperado](#resultado-esperado)
- [Estructura del Directorio](#estructura-del-directorio)
- [Próximas Implementaciones](#próximas-implementaciones)
- [Referencias](#referencias)
- [Licencia](#licencia)

## Introducción
Este proyecto controla un **motor a pasos 28BYJ-48** con la **WeAct MSPM0G3507 Core Board** y un driver **ULN2003**. El objetivo es aprender a mover el motor en **paso completo** y en **medio paso**, a fijar su velocidad en RPM con un **timer** y a girar un ángulo concreto.

Es la versión MSPM0 del [tutorial de StepperWithTimer en STM32](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/StepperWithTimer). Las secuencias del motor y las funciones `stepper_*` son las mismas; cambian dos cosas:
- **La configuración del timer.** Los 32 MHz se dividen en dos etapas (8 × 4) para contar microsegundos, en lugar de un solo `PSC` de 71.
- **El retardo.** `delay_us()` para el contador antes de ponerlo a cero, porque DriverLib advierte que no se debe escribir mientras cuenta.

>[!Tip]
>Este tutorial parte del [TimerInterrupt](/PerifericosBasicos/TimerInterrupt/README.md), donde se explican el divisor, el *prescaler* y `LOAD`. Si no lo has hecho, empieza por ahí: aquí solo se aplican las fórmulas.

## ¿Qué es un motor a pasos y para qué sirve?
Un motor normal gira sin parar mientras tiene corriente. Un **motor a pasos** avanza un ángulo pequeño y fijo (un **paso**) cada vez que se lo ordenas. Contando los pasos sabes cuánto ha girado, sin necesidad de un sensor. Por eso se usa en impresoras 3D, máquinas CNC, persianas y válvulas.

Este tutorial no introduce un periférico nuevo: combina **GPIO** (para activar las bobinas del motor) y un **timer** (para medir el tiempo entre un paso y el siguiente).

**Pasos generales para moverlo**
1. En SysConfig, configura cuatro pines como salida y un timer que cuente microsegundos (pasos [2](#2-configurar-los-pines-del-motor) y [3](#3-configurar-el-timer)).
2. Conecta esos pines a un **driver**, el circuito que da al motor la corriente que el chip no puede dar.
3. Activa las bobinas en el orden de una tabla. Recorrerla al revés invierte el giro.
4. Espera un poco entre paso y paso: cuanto menos esperes, más rápido gira.

>[!Tip]
>Si algún término no te suena, búscalo en el [glosario](/PerifericosBasicos/README.md#glosario).

## Características Principales
- ✅ Control del motor en modo **full-step** (2048 pasos por vuelta) y **half-step** (4096).
- ✅ Retardos en microsegundos con un timer de hardware (`TIMG0` a 1 MHz).
- ✅ Velocidad configurable en **RPM**.
- ✅ Giro por ángulos, con una resolución de medio paso (≈ 0,088°).
- ✅ Giro en sentido horario y antihorario.
- ✅ Bobinas apagadas en reposo, para que el motor y el driver no se calienten.

## Componentes Requeridos
- [Code Composer Studio 12.8.1](https://www.ti.com/tool/CCSTUDIO) con TI Clang 3.2.2.LTS.
- [MSPM0 SDK 2.12.00.08](https://www.ti.com/tool/MSPM0-SDK) y [SysConfig 1.28.0](https://www.ti.com/tool/SYSCONFIG).
- Placa WeAct MSPM0G3507 Core Board V1.0 (MSPM0G3507SRHBR, VQFN-32).
- WCH-LinkE en modo DAP y [TI OpenOCD](https://www.ti.com/tool/download/CCSTUDIO-OPENOCD) 1.5.2 (igual que en el [Blink](/PerifericosBasicos/HelloWorld/README.md#cargar-el-programa-en-la-placa)).
- **Motor a pasos 28BYJ-48** de 5 V.
- **Módulo driver ULN2003**.
- **Fuente de 5 V** para el motor (500 mA o más).
- Cables de conexión.
- Cable USB-C para alimentar la placa.

# Funcionamiento del Motor 28BYJ-48
Un motor a pasos no gira de forma continua: avanza un ángulo fijo cada vez que cambia la combinación de bobinas activas. El 28BYJ-48 tiene **cuatro bobinas** (A, B, C y D), y el eje de salida va detrás de una **reductora**, un juego de engranajes. El motor da unas **64** vueltas por cada una del eje, que a cambio gira con más **torque** (fuerza de giro) y en pasos más finos.

El micro no puede alimentar las bobinas directamente, porque cada una consume mucho más de lo que entrega un GPIO. El **ULN2003** hace de interruptor: un `1` en `INx` conecta la bobina correspondiente a GND y circula corriente por ella.

En las tablas siguientes, A, B, C y D corresponden a `IN1`, `IN2`, `IN3` e `IN4`. La columna `step` es el valor que reciben las funciones del código.

## Paso completo (full-step)
Siempre hay **dos bobinas activas** a la vez, lo que da el **mayor torque**. El motor necesita 2048 pasos por vuelta: 2048 / 4 = **512 secuencias**.

| `step` | A (`IN1`) | B (`IN2`) | C (`IN3`) | D (`IN4`) |
|---|---|---|---|---|
| `0` | **1** | **1** | 0 | 0 |
| `1` | 0 | **1** | **1** | 0 |
| `2` | 0 | 0 | **1** | **1** |
| `3` | **1** | 0 | 0 | **1** |

## Medio paso (half-step)
Se alternan **una y dos bobinas activas**. Entre cada dos pasos completos aparece una posición intermedia, así que la resolución se duplica, pero el **torque es menor**. El motor necesita 4096 medios pasos por vuelta: 4096 / 8 = **512 secuencias**.

| `step` | A (`IN1`) | B (`IN2`) | C (`IN3`) | D (`IN4`) |
|---|---|---|---|---|
| `0` | **1** | 0 | 0 | 0 |
| `1` | **1** | **1** | 0 | 0 |
| `2` | 0 | **1** | 0 | 0 |
| `3` | 0 | **1** | **1** | 0 |
| `4` | 0 | 0 | **1** | 0 |
| `5` | 0 | 0 | **1** | **1** |
| `6` | 0 | 0 | 0 | **1** |
| `7` | **1** | 0 | 0 | **1** |

El sentido de giro depende del orden en que se recorre la tabla: de arriba abajo gira hacia un lado y de abajo arriba, hacia el otro.

## Comparación de los dos modos

| | Full-step | Half-step |
|---|---|---|
| Bobinas activas | Siempre 2 | 1 y 2, alternadas |
| Pasos por secuencia | 4 | 8 |
| Pasos por vuelta | 2048 | 4096 |
| Ángulo por paso | ≈ 0,176° | ≈ 0,088° |
| Torque | Mayor | Menor |
| Movimiento | Más vibración | Más suave |

# Cálculo de los Parámetros

## a) Timer con pasos de 1 µs
Para medir microsegundos, el contador debe avanzar una vez por microsegundo, es decir, a **1 MHz**. Con `BUSCLK` a 32 MHz, el divisor total es:

$$N = DIV \times PRESC = \frac{f_{BUSCLK}}{f_{timer}} = \frac{32\,000\,000}{1\,000\,000} = 32$$

Aquí se reparte como $DIV = 8$ y $PRESC = 4$. Cualquier otra pareja cuyo producto sea 32 da el mismo resultado (por ejemplo, 1 × 32).

El periodo se fija en el **máximo de 16 bits** para que el contador recorra todo su rango antes de volver a cero:

$$LOAD = T \times f_{timer} - 1 = 65{,}536\ ms \times 1\ MHz - 1 = 65\,535$$

Así, el valor del contador es directamente el número de microsegundos transcurridos, y el retardo más largo es de unos **65,5 ms**.

## b) De RPM a microsegundos
Un minuto tiene 60 000 000 µs. A una velocidad de $RPM$ vueltas por minuto y con 4096 medios pasos por vuelta, el tiempo entre medios pasos es:

$$t_{paso} = \frac{60\,000\,000}{4096 \times RPM}\ \mu s$$

| RPM | Tiempo entre medios pasos | Duración de una vuelta |
|---|---|---|
| 1 | 14 648 µs | 60 s |
| 5 | 2929 µs | 12 s |
| 10 | 1464 µs | 6 s |
| **13** (este proyecto) | **1126 µs** | **4,6 s** |
| 15 | 976 µs | 4 s |

El caso más lento (1 RPM) cabe de sobra en los 65 535 µs del timer.

>[!Important]
>El 28BYJ-48 a 5 V suele perder pasos por encima de unas **15 RPM**: vibra o se queda parado, aunque el programa siga avanzando. El límite exacto depende del motor, de la carga y de la fuente.

## c) De grados a medios pasos

$$pasos = \frac{\acute{a}ngulo \times 4096}{360}$$

| Ángulo | Medios pasos |
|---|---|
| 45° | 512 |
| 90° | 1024 |
| 180° | 2048 |
| 360° | 4096 |

Si el resultado no es entero, el código lo redondea al medio paso más cercano: el error es de 0,044° como máximo en cada llamada.

# Configuración del Proyecto en CCS

## 1. Crear el Proyecto
Sigue los pasos 1 a 3 del [Blink](/PerifericosBasicos/HelloWorld/README.md#configuración-del-proyecto-en-ccs) con estos nombres:

  | Elemento | Nombre original | Nombre nuevo |
  |---|---|---|
  | Proyecto | `empty_mspm0g3507_nortos_ticlang` | `StepperWithTimer` |
  | Código fuente | `empty_mspm0g3507.c` | `main.c` |
  | Configuración | `empty_mspm0g3507.syscfg` | `StepperWithTimer.syscfg` |

  No te olvides de cambiar el encapsulado a **`VQFN-32(RHB)`**.

  >[!Note]
  >Este proyecto compila con la optimización por defecto (`-O2`). Si vas a depurar paso a paso, bájala a **`0`** como en el [paso 4 del Blink](/PerifericosBasicos/HelloWorld/README.md#4-desactivar-la-optimización).

  >[!Tip]
  >¿Prefieres partir del proyecto ya hecho? Impórtalo como se explica en [Usar un proyecto ya hecho](/PerifericosBasicos/README.md#usar-un-proyecto-ya-hecho). Los pasos siguientes te servirán para entender su configuración.

## 2. Configurar los Pines del Motor
  - En SysConfig, añade un módulo `GPIO` y ponle como nombre **`STEPPER`**.
  - En `Group Pins`, pulsa `ADD` hasta tener cuatro pines y configúralos:

  | `Name` | `Direction` | `Initial Value` | `Assigned Port` | `Assigned Pin` | Pin del chip |
  |---|---|---|---|---|---|
  | `IN1` | `Output` | `Cleared` | `PORTA` | `5` | 9 |
  | `IN2` | `Output` | `Cleared` | `PORTA` | `6` | 10 |
  | `IN3` | `Output` | `Cleared` | `PORTA` | `3` | 7 |
  | `IN4` | `Output` | `Cleared` | `PORTA` | `4` | 8 |

  Con `Cleared`, las cuatro bobinas arrancan apagadas.

  >[!Note]
  >`PA3` a `PA6` son también los pines de los cristales externos (`LFXT` y `HFXT`). En la WeAct quedan libres porque la placa no lleva cristales. En otra placa, compruébalo antes de usarlos.

## 3. Configurar el Timer
En `SysConfig` → `TIMER` pulsa `ADD` y rellena estos campos:

  | Campo | Valor | Por qué |
  |---|---|---|
  | `Name` | `TIMER_DELAY` | SysConfig forma con él la macro `TIMER_DELAY_INST` |
  | `Timer Clock Source` | `BUSCLK` | 32 MHz |
  | `Timer Clock Divider` | `Divided by 8` | Primera etapa: 32 MHz → 4 MHz |
  | `Timer Clock Prescaler` | `4` | Segunda etapa: 4 MHz → 1 MHz |
  | `Timer Mode` | `Periodic Up Counting` | El contador sube desde 0, como en la versión STM32 |
  | `Desired Timer Period` | `65.536 ms` | `LOAD` = 65 535, el máximo de 16 bits |
  | `Start Timer` | ❌ | Lo arranca `delay_us()` |
  | `Enable Interrupts` | Ninguna | El programa lee el contador directamente |
  | `PinMux` | `TIMG0` | |

  Comprueba que `Timer Clock Frequency` dice **`1.00 MHz`**. Si no, todos los retardos y la velocidad del motor saldrán mal en la misma proporción.

## 4. Configurar el LED
Añade otro módulo `GPIO` llamado **`GPIO_LEDS`** con un pin **`BLUE`**: salida en `PA0`, `Initial Value` = `Cleared`.

  `main.c` no lo usa, pero sirve de indicador: el LED azul es activo en bajo, así que con `Cleared` se **enciende** en cuanto termina `SYSCFG_DL_init()`. Si lo prefieres apagado, cambia el valor inicial a `Set`.

  Comprueba en el dibujo del chip que los pines 1 (`PA0`) y 7 a 10 (`PA3` a `PA6`) están en verde.

## 5. Generar el Código
Compila con `Ctrl + B`. En `Debug/syscfg/ti_msp_dl_config.h` aparecen las macros del motor y del timer:

  ```C
  #define TIMER_DELAY_INST              (TIMG0)
  #define TIMER_DELAY_INST_LOAD_VALUE   (65535U)

  #define STEPPER_PORT                  (GPIOA)
  #define STEPPER_IN1_PIN               (DL_GPIO_PIN_5)
  #define STEPPER_IN2_PIN               (DL_GPIO_PIN_6)
  #define STEPPER_IN3_PIN               (DL_GPIO_PIN_3)
  #define STEPPER_IN4_PIN               (DL_GPIO_PIN_4)
  ```

  Y en `ti_msp_dl_config.c`, la configuración del timer:

  ```C
  static const DL_TimerG_ClockConfig gTIMER_DELAYClockConfig = {
      .clockSel    = DL_TIMER_CLOCK_BUSCLK,
      .divideRatio = DL_TIMER_CLOCK_DIVIDE_8,   // DIV
      .prescale    = 3U,                        // PRESC − 1
  };

  static const DL_TimerG_TimerConfig gTIMER_DELAYTimerConfig = {
      .period     = TIMER_DELAY_INST_LOAD_VALUE,
      .timerMode  = DL_TIMER_TIMER_MODE_PERIODIC_UP,
      .startTimer = DL_TIMER_STOP,              // Start Timer sin marcar
  };
  ```

  `.prescale` vale `3` y no `4` porque guarda el valor del registro (`PRESC − 1`).

## 6. Conexiones Físicas

  | WeAct MSPM0G3507 | Módulo ULN2003 | Fuente de 5 V |
  |---|---|---|
  | `PA5` | `IN1` | — |
  | `PA6` | `IN2` | — |
  | `PA3` | `IN3` | — |
  | `PA4` | `IN4` | — |
  | `GND` | `-` (GND) | `GND` |
  | — | `+` (5 V) | `5V` |

  El motor se conecta al módulo con su conector blanco, que solo entra en una posición.

  >[!Important]
  >Los pines **no van en orden**: `IN1` e `IN2` van a `PA5` y `PA6`, e `IN3` e `IN4`, a `PA3` y `PA4`. Si los conectas de `PA3` a `PA6` seguidos, la secuencia es incorrecta y el motor no gira bien.

  >[!Caution]
  >- Alimenta el motor con la **fuente de 5 V**, nunca desde el pin de 3,3 V de la placa.
  >- Une los **GND** de la fuente, el módulo y la placa. Sin un GND común, el ULN2003 no reconoce las señales del micro.
  >- No conectes ni desconectes el motor con el módulo alimentado.

  Las entradas del ULN2003 funcionan con los 3,3 V del MSPM0, así que no hace falta un adaptador de niveles.

# Implementación del Control
Esta sección explica las partes principales. El código completo está en [`main.c`](/PerifericosBasicos/StepperWithTimer/StepperWithTimer/main.c).

>[!Important]
>Si creaste el proyecto desde cero, **copia todo el contenido de [`main.c`](/PerifericosBasicos/StepperWithTimer/StepperWithTimer/main.c) en el tuyo** (borra antes el del ejemplo) y vuelve a compilar. Los fragmentos de esta sección están recortados para explicarlos y no compilan por separado.

```C
#define STEPS_PER_REV 4096      // Medios pasos (half-step) por vuelta
#define CLOCKWISE 0
#define COUNTER_CLOCKWISE 1
```

## Retardo en microsegundos: `delay_us()`

```C
void delay_us(GPTIMER_Regs *timer, uint16_t us)
{
    // El contador solo se puede escribir con el timer parado (nota de DL_Timer_setTimerCount)
    DL_TimerG_stopCounter(timer);
    DL_TimerG_setTimerCount(timer, 0);
    DL_TimerG_startCounter(timer);
    while(DL_TimerG_getTimerCount(timer) < us);
}
```

Para el contador, lo pone a cero, lo arranca y espera a que llegue a `us`. Como cada cuenta dura 1 µs, no hay que convertir nada.

>[!Important]
>La documentación de DriverLib advierte que escribir el contador **mientras está contando** puede provocar un comportamiento impredecible. Por eso se para antes, un paso que la versión STM32 no necesita con `__HAL_TIM_SET_COUNTER()`.

>[!Note]
>- El retardo máximo es de **65 535 µs**, el límite de `uint16_t` y del contador. Para esperas más largas, el proyecto usa `DELAY_MS()`.
>- `delay_us()` **bloquea** el programa: mientras espera, `main()` no hace nada más.

## Velocidad: `stepper_set_rpm()`

```C
void stepper_set_rpm (int rpm)
{
    if (rpm < 1) rpm = 1; // Evita división por cero y desbordamiento de uint16_t
    delay_us(TIMER_DELAY_INST, 60000000/STEPS_PER_REV/rpm);
}
```

A pesar de su nombre, no guarda una velocidad: **espera el tiempo de un medio paso**. Por eso hay que llamarla después de cada paso.

>[!Warning]
>El retardo está calculado para **half-step**. En full-step cada paso avanza el doble, así que hay que llamarla **dos veces por paso**. Con una sola llamada, el motor intentaría girar al doble de la velocidad indicada y probablemente perdería pasos.

## Activar las bobinas: `stepper_half_drive()` y `stepper_full_drive()`
Cada función recibe un número de paso y aplica la fila correspondiente de su [tabla](#funcionamiento-del-motor-28byj-48). Se muestra un caso de cada una:

```C
void stepper_half_drive (int step)              // step: 0 a 7
{
    if(step < 0 || step > 7) return; // Validación
    switch (step)
    {
    case 0:                                     // Una bobina: A
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN1_PIN);     // IN1
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN2_PIN);   // IN2
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN3_PIN);   // IN3
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN4_PIN);   // IN4
        break;
    /* ... casos 1 a 7 ... */
    }
}

void stepper_full_drive(int step)               // step: 0 a 3
{
    switch(step)
    {
    case 0:                                     // Dos bobinas: A y B
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN1_PIN);     // IN1
        DL_GPIO_setPins(STEPPER_PORT, STEPPER_IN2_PIN);     // IN2
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN3_PIN);   // IN3
        DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN4_PIN);   // IN4
        break;
    /* ... casos 1 a 3 ... */
    }
}
```

Estas funciones solo cambian los pines y no esperan. Un número de paso fuera de rango se ignora y las bobinas quedan como estaban.

## Girar un ángulo: `stepper_step_angle()`

```C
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
```

- **`phase` es `static`.** Recuerda en qué fila de la tabla se quedó el motor. Si un ángulo no completa una secuencia de 8, la siguiente llamada continúa desde ahí.
- **`+7` en lugar de `-1`.** La tabla tiene 8 posiciones y `% 8` hace que después de la 7 venga la 0, como en un reloj. Avanzar 7 posiciones deja en el mismo sitio que retroceder 1 (desde la 3: 3 + 7 = 10, y 10 % 8 = 2), pero así `phase` nunca es negativo: en C, `-1 % 8` da `-1`.
- **El ángulo debe ser positivo.** Con un ángulo negativo el motor no se mueve: para invertir el giro se usa `direction`.

Ejemplos de uso:

```C
stepper_step_angle(90, CLOCKWISE, 10);          // 90° en sentido horario a 10 RPM
stepper_step_angle(180, COUNTER_CLOCKWISE, 5);  // 180° en sentido antihorario a 5 RPM
```

## Apagar las bobinas: `reset_stepper_pins()`

```C
void reset_stepper_pins()
{
    DL_GPIO_clearPins(STEPPER_PORT, STEPPER_IN1_PIN | STEPPER_IN2_PIN | STEPPER_IN3_PIN | STEPPER_IN4_PIN);
}
```

Un motor a pasos consume corriente **aunque esté quieto** si sus bobinas siguen activas. Se llama a esta función al terminar cada movimiento para que no se caliente. A cambio, el motor deja de sujetar la posición de forma activa y solo lo frena la reductora.

## Bucle principal
El `while (1)` repite seis pruebas a 13 RPM, separadas por pausas con las bobinas apagadas:

| Prueba | Modo | Movimiento | Cómo se genera | Duración |
|---|---|---|---|---|
| 1 | Half-step | 180° horario | 256 secuencias, `j` de 7 a 0 | 2,3 s |
| 2 | Half-step | 180° antihorario | 256 secuencias, `j` de 0 a 7 | 2,3 s |
| 3 | Half-step | 4 × 90° horario | `stepper_step_angle()` | 4 × 1,15 s |
| 4 | Half-step | 4 × 90° antihorario | `stepper_step_angle()` | 4 × 1,15 s |
| 5 | Full-step | 180° horario | 256 secuencias, `j` de 3 a 0 | 2,3 s |
| 6 | Full-step | 180° antihorario | 256 secuencias, `j` de 0 a 3 | 2,3 s |

Hay una pausa de 1 s después de cada movimiento y de 2 s al final. El ciclo completo dura unos **31 s**.

La prueba 5 muestra cómo se usa el modo full-step, con las dos llamadas a `stepper_set_rpm()`:

```C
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
```

# Cargar el Programa en la Placa
Igual que en el [Blink](/PerifericosBasicos/HelloWorld/README.md#cargar-el-programa-en-la-placa), cambiando el nombre del `.out`:

```bash
openocd -f interface/cmsis-dap.cfg -c "cmsis-dap vid_pid 0x1a86 0x8012" \
        -c "adapter speed 1000" -f target/ti_mspm0.cfg \
        -c "program Debug/StepperWithTimer.out verify reset exit"
```

Si importaste el proyecto del repositorio, también puedes usar su script, desde la raíz:

```bash
./scripts/flash.sh StepperWithTimer
```

>[!Note]
>El motor empieza a girar **en cuanto termina la grabación** o se reinicia la placa. Deja el eje libre antes de grabar.

>[!Caution]
>**No mantengas pulsado el botón de `PA18` al grabar, al pulsar `NRST` ni al conectar la placa**: arrancaría el *bootloader* en lugar de tu programa (ver el [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md#cargar-el-programa-en-la-placa)).

# ¿Por qué funciona así?

- **El ritmo de los pasos es la velocidad.** Cada paso avanza siempre el mismo ángulo, así que la velocidad solo depende del tiempo entre uno y otro. No hace falta PWM.
- **Un timer y no `delay_cycles()`.** `delay_cycles()` cuenta ciclos de la CPU: si salta una interrupción, el tiempo de la ISR se suma al retardo. El timer sigue contando durante la ISR, así que el retardo se mantiene mientras la ISR termine antes de que se cumpla.
- **Cuenta hacia arriba.** Empezando en 0, el contador es directamente el tiempo transcurrido y basta con comparar `< us`. Contando hacia abajo habría que restar desde `LOAD`.
- **El periodo de 65,536 ms no es la velocidad.** Solo fija hasta dónde puede contar el timer. El tiempo entre pasos lo decide la comparación dentro de `delay_us()`.
- **Full-step y half-step tardan lo mismo.** A las mismas RPM, full-step da la mitad de pasos, pero espera el doble en cada uno.

# Limitaciones
- **El control es bloqueante.** Durante un giro, el programa no puede leer un botón ni atender otra tarea en `main()`. Las interrupciones sí funcionan.
- **No hay realimentación.** El programa cuenta los pasos que ordena, no los que el motor da. Si el eje se atasca, la posición real se pierde sin que el código lo sepa.
- **No hay rampa de aceleración.** El motor pasa de 0 a la velocidad final en el primer paso, lo que limita la velocidad máxima.
- **4096 es una aproximación.** En muchos 28BYJ-48 la reductora es en realidad de ≈ 63,68:1, es decir, unos **4076** medios pasos por vuelta. En ese caso, pedir 360° gira unos 1,8° de más. El error se acumula si siempre giras en el mismo sentido.
- **Mezclar funciones puede perder algún medio paso.** `phase` solo la actualiza `stepper_step_angle()`. Si mueves el motor con bucles propios, como en las pruebas 1, 2, 5 y 6, la siguiente llamada no parte de la posición real de las bobinas.

>[!Tip]
>Para calibrar tu motor, marca la posición del eje, ordena 10 vueltas en el mismo sentido y mide el desfase. Si se pasa unos 18°, cambia `STEPS_PER_REV` a `4076`. Los bucles de 256 secuencias no usan esa constante para contar pasos: allí el ángulo seguirá siendo aproximado.

# Equivalencia con STM32 HAL

| STM32 HAL | MSPM0 DriverLib | Nota |
|---|---|---|
| `TIM1` a 72 MHz | `TIMG0` a 32 MHz (`BUSCLK`) | |
| `Prescaler` = `71` | `Timer Clock Divider` = 8, `Timer Clock Prescaler` = 4 | 1 MHz en los dos casos |
| `Counter Period` = `0xFFFF` | `Desired Timer Period` = `65.536 ms` | `LOAD` = 65 535 |
| `Counter Mode` = `Up` | `Timer Mode` = `Periodic Up Counting` | |
| `HAL_TIM_Base_Start(&htim1)` en `main()` | `DL_TimerG_startCounter()` dentro de `delay_us()` | En MSPM0 no hay que arrancarlo aparte |
| `__HAL_TIM_SET_COUNTER(&htim1, 0)` | `DL_TimerG_stopCounter()` + `DL_TimerG_setTimerCount(timer, 0)` | Se para antes de escribir |
| `__HAL_TIM_GET_COUNTER(&htim1)` | `DL_TimerG_getTimerCount(timer)` | |
| `delay(us)` | `delay_us(TIMER_DELAY_INST, us)` | Recibe el timer como parámetro |
| `HAL_GPIO_WritePin(port, pin, GPIO_PIN_SET)` | `DL_GPIO_setPins(port, pin)` | Activa la bobina |
| `HAL_GPIO_WritePin(port, pin, GPIO_PIN_RESET)` | `DL_GPIO_clearPins(port, pin)` | Apaga la bobina |
| `HAL_Delay(1000)` | `DELAY_MS(1000)` | Basado en `delay_cycles()` |
| `IN1`-`IN4` en `PA1`-`PA4` | `IN1`-`IN4` en `PA5`, `PA6`, `PA3`, `PA4` | |

# Resultado Esperado

- El LED azul se enciende y el motor empieza a moverse de inmediato.
- Da media vuelta en un sentido, espera 1 s y vuelve.
- Da una vuelta completa en cuatro tramos de 90° y la deshace en otros cuatro.
- Repite la media vuelta de ida y vuelta en full-step, normalmente con más vibración.
- Espera 2 s y vuelve a empezar. Al final de cada ciclo, el eje queda prácticamente donde empezó.
- Los LEDs del módulo ULN2003 parecen encendidos a la vez mientras el motor gira, porque cambian muy rápido, y se apagan en las pausas.

**Si algo falla**
- **El motor vibra pero no gira**: el orden de los cables es incorrecto. Revisa que `IN3` e `IN4` van a `PA3` y `PA4`. Si está bien, baja la velocidad a 5 RPM.
- **No se mueve y los LEDs del módulo no encienden**: falta el GND común o la fuente de 5 V.
- **Los LEDs del módulo encienden pero el motor no se mueve**: revisa el conector del motor y que la fuente entregue corriente suficiente.
- **Gira al revés de lo indicado**: intercambia los valores de `CLOCKWISE` y `COUNTER_CLOCKWISE`, y ten en cuenta que el sentido cambia según mires el eje de frente o por detrás. En las pruebas 1, 2, 5 y 6, el sentido lo decide el orden del bucle.
- **Gira a otra velocidad**: comprueba en SysConfig que `Timer Clock Frequency` es `1.00 MHz`.
- **Funciona en half-step pero no en full-step**: comprueba que llamas dos veces a `stepper_set_rpm()` en cada paso.
- **La placa se reinicia al arrancar el motor**: la alimentación cae por el consumo de las bobinas. Usa una fuente separada para el motor.

# Estructura del Directorio

```
StepperWithTimer/
├── README.md
└── StepperWithTimer/             # Proyecto de Code Composer Studio
    ├── main.c                    # Control del motor y secuencia de pruebas
    └── StepperWithTimer.syscfg   # Configuración de pines y timer
```

# Próximas Implementaciones
- **Control no bloqueante**: dar cada paso en la interrupción de un timer (ver el [TimerInterrupt](/PerifericosBasicos/TimerInterrupt/README.md)) y dejar libre el `while (1)`.
- **Rampa de aceleración**: empezar despacio y reducir el tiempo entre pasos poco a poco.
- **Posición absoluta**: guardar la posición actual y ordenar "ve a 90°" en lugar de "gira 90°".
- **Referencia de inicio** (*homing*): usar un final de carrera para conocer la posición real al arrancar.
- **Control por teclado**: escribir el ángulo con el [MatrixKeypad](/PerifericosBasicos/MatrixKeypad/README.md).

# Referencias
- [MSPM0 G-Series Technical Reference Manual (SLAU846)](https://www.ti.com/lit/ug/slau846/slau846.pdf), capítulos *GPIO* y *TIMx*.
- [MSPM0G3507 Datasheet (SLASEX6)](https://www.ti.com/lit/ds/symlink/mspm0g3507.pdf), tabla de pines del VQFN-32.
- [ULN2003A Datasheet](https://www.ti.com/lit/ds/symlink/uln2003a.pdf).
- Documentación de DriverLib (incluida en el SDK): `~/ti/mspm0_sdk_2_12_00_08/docs/english/driverlib/mspm0g1x0x_g3x0x_api_guide/`, módulos GPIO, TIMER y TIMERG.
- [Repositorio de la WeAct MSPM0G3507 Core Board](https://github.com/WeActStudio/WeActStudio.MSPM0G3507CoreBoard) (esquemático y ejemplos).
- [Versión STM32 de este tutorial](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/StepperWithTimer).
- Código y explicación originales adaptados de [ControllersTech](https://controllerstech.com/interface-stepper-motor-with-stm32/).

# Licencia
Este proyecto está bajo la licencia MIT. Consulta el archivo [LICENSE](/LICENSE) para más detalles.
