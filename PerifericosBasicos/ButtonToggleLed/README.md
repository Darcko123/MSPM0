# Botón y LED (ButtonToggleLed) en MSPM0

[![License](https://img.shields.io/badge/License-MIT-blue.svg)](https://opensource.org/licenses/MIT)
[![MSPM0](https://img.shields.io/badge/Platform-MSPM0G3507-red)](https://www.ti.com/product/MSPM0G3507)
[![SDK](https://img.shields.io/badge/MSPM0_SDK-2.12.00.08-lightgrey)](https://www.ti.com/tool/MSPM0-SDK)

## Índice
- [Botón y LED (ButtonToggleLed) en MSPM0](#botón-y-led-buttontoggleled-en-mspm0)
  - [Índice](#índice)
  - [Introducción](#introducción)
  - [¿Qué es una entrada digital y para qué sirve?](#qué-es-una-entrada-digital-y-para-qué-sirve)
  - [Características Principales](#características-principales)
  - [Componentes Requeridos](#componentes-requeridos)
- [Configuración del Proyecto en CCS](#configuración-del-proyecto-en-ccs)
  - [1. Crear el Proyecto](#1-crear-el-proyecto)
  - [2. Configurar los LEDs](#2-configurar-los-leds)
  - [3. Configurar el Pin del Botón](#3-configurar-el-pin-del-botón)
  - [4. Configurar el SysTick](#4-configurar-el-systick)
  - [5. Generar el Código](#5-generar-el-código)
  - [6. Conexiones Físicas](#6-conexiones-físicas)
- [Contador de Milisegundos con SysTick](#contador-de-milisegundos-con-systick)
  - [¿Por qué hace falta?](#por-qué-hace-falta)
  - [Implementación de `millis()`](#implementación-de-millis)
  - [Desbordamiento a los 49,7 días](#desbordamiento-a-los-497-días)
- [Implementación del Control por Botón](#implementación-del-control-por-botón)
  - [Leer el botón con `DL_GPIO_readPins()`](#leer-el-botón-con-dl_gpio_readpins)
  - [1. Lectura Básica (Sin Anti-Rebote)](#1-lectura-básica-sin-anti-rebote)
  - [2. Anti-Rebote con `millis()`](#2-anti-rebote-con-millis)
  - [3. Detección de Flanco de Subida](#3-detección-de-flanco-de-subida)
  - [4. Pulsación Corta y Pulsación Larga](#4-pulsación-corta-y-pulsación-larga)
  - [Código completo de `main.c`](#código-completo-de-mainc)
- [Cargar el Programa en la Placa](#cargar-el-programa-en-la-placa)
- [¿Por qué funciona así?](#por-qué-funciona-así)
- [Equivalencia con STM32 HAL](#equivalencia-con-stm32-hal)
- [Resultado Esperado](#resultado-esperado)
- [Estructura del Directorio](#estructura-del-directorio)
- [Próximas Implementaciones](#próximas-implementaciones)
- [Referencias](#referencias)
- [Licencia](#licencia)

## Introducción
Este proyecto lee el botón integrado en la placa **WeAct MSPM0G3507 Core Board** (`PA18`) y lo usa para controlar dos LEDs: el LED azul integrado (`PA0`) y un LED externo (`PA14`).

El objetivo del tutorial es aprender a configurar un pin como **entrada** con SysConfig, leerlo con `DL_GPIO_readPins()` y resolver dos problemas que aparecen en cuanto se usa un botón real: el **rebote** mecánico y la **medición de tiempo**. DriverLib no tiene un equivalente a `HAL_GetTick()`, así que se construye uno con el **SysTick**.

>[!Tip]
>Este tutorial parte del [Blink (Hola Mundo)](/PerifericosBasicos/HelloWorld/README.md). Si no lo has hecho, empieza por ahí: aquí no se repiten la creación del proyecto, el IOMUX ni las funciones de salida (`setPins`, `clearPins`, `togglePins`).

## ¿Qué es una entrada digital y para qué sirve?
Una **entrada digital** es un pin GPIO que el programa **lee** en lugar de controlar. Devuelve un `1` si en el pin hay 3,3 V y un `0` si hay 0 V. Sirve para botones, interruptores y sensores que solo responden sí o no.

Una entrada necesita siempre algo que fije su valor. Si el pin queda "al aire" (con el botón suelto, por ejemplo), lee unos y ceros al azar. De eso se encarga una resistencia ***pull-down*** (lo lleva a 0) o ***pull-up*** (lo lleva a 1).

**Pasos generales para leer un botón**
1. En SysConfig, añade un módulo `GPIO` con el pin como `Input` y elige la resistencia, si el circuito no la trae ([paso 3](#3-configurar-el-pin-del-botón)).
2. Llama a `SYSCFG_DL_init()` al principio de `main()`.
3. Lee el pin con `DL_GPIO_readPins()` y compáralo con `0`.
4. Filtra los rebotes: un botón real cambia varias veces cada vez que lo pulsas.

>[!Tip]
>Si algún término no te suena, búscalo en el [glosario](/PerifericosBasicos/README.md#glosario).

## Características Principales
- ✅ Configuración de `PA18` como entrada digital (con la resistencia *pull-down* externa de la placa).
- ✅ Lectura de un pin con `DL_GPIO_readPins()` y por qué no devuelve `1`.
- ✅ Configuración del **SysTick** en SysConfig para interrumpir cada 1 ms.
- ✅ Un contador de milisegundos propio (`millis()`), el equivalente a `HAL_GetTick()`.
- ✅ Anti-rebote (*debounce*) por software.
- ✅ Detección de flancos y de pulsaciones cortas y largas.

## Componentes Requeridos
- [Code Composer Studio 12.8.1](https://www.ti.com/tool/CCSTUDIO) con TI Clang 3.2.2.LTS.
- [MSPM0 SDK 2.12.00.08](https://www.ti.com/tool/MSPM0-SDK) y [SysConfig 1.28.0](https://www.ti.com/tool/SYSCONFIG).
- Placa WeAct MSPM0G3507 Core Board V1.0 (MSPM0G3507SRHBR, VQFN-32).
- WCH-LinkE en modo DAP y [TI OpenOCD](https://www.ti.com/tool/download/CCSTUDIO-OPENOCD) 1.5.2 (igual que en el [Blink](/PerifericosBasicos/HelloWorld/README.md#cargar-el-programa-en-la-placa)).
- Un LED y una resistencia de 330 Ω (para el LED externo).
- Protoboard y cables.
- Cable USB-C para alimentar la placa.

# Configuración del Proyecto en CCS

## 1. Crear el Proyecto
Sigue los pasos 1 a 4 del [Blink](/PerifericosBasicos/HelloWorld/README.md#configuración-del-proyecto-en-ccs) con estos nombres:

  | Elemento | Nombre original | Nombre nuevo |
  |---|---|---|
  | Proyecto | `empty_mspm0g3507_nortos_ticlang` | `ButtonToggleLed` |
  | Código fuente | `empty_mspm0g3507.c` | `main.c` |
  | Configuración | `empty_mspm0g3507.syscfg` | `ButtonToggleLed.syscfg` |

  No te olvides de cambiar el encapsulado a **`VQFN-32(RHB)`** y de bajar la optimización a **`0`**.

  >[!Tip]
  >¿Prefieres partir del proyecto ya hecho? Impórtalo como se explica en [Usar un proyecto ya hecho](/PerifericosBasicos/README.md#usar-un-proyecto-ya-hecho). Los pasos siguientes te servirán para entender su configuración.

## 2. Configurar los LEDs
Añade un módulo `GPIO` (como en el paso 5 del Blink) con el nombre **`GPIO_LEDS`** y dos pines. Para añadir el segundo pin, pulsa `ADD` dentro de `Group Pins`.

  | Campo | Pin 1 | Pin 2 | Por qué |
  |---|---|---|---|
  | `Name` | `BLUE` | `EXT` | Generan `GPIO_LEDS_BLUE_PIN` y `GPIO_LEDS_EXT_PIN` |
  | `Direction` | `Output` | `Output` | Son LEDs |
  | `Initial Value` | `Set` | `Cleared` | Los dos arrancan **apagados**: el azul es activo en bajo y el externo, activo en alto |
  | `Assigned Port` | `PORTA` | `PORTA` | |
  | `Assigned Pin` | `0` | `14` | `PA0` y `PA14` |

  ![Grupo GPIO_LEDS con los pines BLUE y EXT; EXT como salida en PA14 con Initial Value Cleared](images/LedExtConfiguration.png)

  >[!Note]
  >A diferencia del Blink, aquí el LED azul arranca **apagado** (`Set`). Así, al encender la placa, los dos LEDs están apagados hasta que pulsas el botón.

  >[!Tip]
  >`PA14` es un pin de propósito general que no se usa en los siguientes tutoriales (UART, PWM, I2C, SPI, ADC). Si prefieres otro, cámbialo en SysConfig: el código no cambia porque usa la macro `GPIO_LEDS_EXT_PIN`. Evita `PA0`/`PA1` (*open-drain*, no pueden dar 3,3 V), `PA18` (botón) y `PA19`/`PA20` (SWD).

## 3. Configurar el Pin del Botón
El botón de la WeAct (el marcado como `BSL/A18`) está conectado entre `PA18` y 3,3 V, y la placa ya trae una resistencia **pull-down externa** hacia tierra:

  ```
  3,3 V ──[BTN]──┬── PA18      Suelto   → la pull-down lleva PA18 a 0 V → lee 0
                 │             Pulsado  → el botón lleva PA18 a 3,3 V   → lee 1
                [R] pull-down
                 │
                GND
  ```

  Es decir, el botón es **activo en alto**: lee `1` cuando está pulsado. Es el mismo montaje *pull-down* del tutorial de STM32, pero con la resistencia ya soldada en la placa.

  - Añade otro módulo `GPIO` (pulsa `ADD` junto a `GPIO` en la columna izquierda) y configúralo:

  | Campo | Valor | Por qué |
  |---|---|---|
  | `Name` (grupo) | `GPIO_BUTTONS` | |
  | `Name` (pin) | `USER` | Genera `GPIO_BUTTONS_USER_PIN` |
  | `Direction` | `Input` | Es un botón |
  | `Assigned Port` | `PORTA` | |
  | `Assigned Pin` | `18` | `PA18` |
  | `Internal Resistor` | `No Resistor` | La pull-down ya es externa (está dentro de `Digital IOMUX Features`) |

  ![Grupo GPIO_BUTTONS con el pin USER como entrada en PA18](images/ButtonConfiguration.png)

  >[!Note]
  >Si usas un botón externo **sin** resistencia en otro pin, pon `Internal Resistor` en `Pull-Down Resistor` (o `Pull-Up Resistor` si lo conectas a GND, y entonces leerá `0` al pulsarlo). Activar la pull-down interna en `PA18` tampoco hace daño: queda en paralelo con la externa.

  >[!Warning]
  >`Input Filter` (también en `Digital IOMUX Features`) **no sirve como anti-rebote**. Filtra pulsos de 1, 3 u 8 ciclos de ULPCLK, es decir, de nanosegundos, y el rebote de un botón dura milisegundos. El anti-rebote se hace por software (ver más abajo).

  Comprueba en el dibujo del chip que los pines 1 (`PA0`), 18 (`PA14`) y 22 (`PA18`) están en verde. Con los del SWD, el contador debe decir `GPIO Used 5/28`.

  ![Mapa de pines del VQFN-32 con los pines 1, 18, 22, 23 y 24 asignados y GPIO Used 5/28](images/MapaPines.png)

## 4. Configurar el SysTick
El SysTick es un *timer* de 24 bits que forma parte del núcleo Cortex-M0+ (no del MSPM0), así que lo tienen todos los Cortex-M. Se usará para generar una interrupción cada 1 ms.

  - En la columna izquierda, busca `SYSTICK` (dentro de `MSPM0 Driver Library`) y haz clic en `ADD`. Puedes usar el buscador de la parte superior.
  - Configúralo:

  | Campo | Valor | Por qué |
  |---|---|---|
  | `Initialize Period` | ✅ | Para poder fijar el periodo |
  | `Period (In MCLK Cycles)` | `32000` | 32 MHz × 1 ms = 32 000 ciclos |
  | `Calculated Period` | `1.00 ms` | Solo lectura: comprueba que sale 1 ms |
  | `Enable SysTick Interrupt` | ✅ | Para que se ejecute `SysTick_Handler()` |
  | `Interrupt Priority` | `Default` | |
  | `Enable SysTick And Start Counting` | ✅ | Arranca dentro de `SYSCFG_DL_init()` |

  ![Módulo SYSTICK con periodo de 32000 ciclos, Calculated Period de 1.00 ms e interrupción habilitada](images/SystickConfiguration.png)

  El cálculo es el mismo que el de los retardos del Blink:

  $$\text{periodo} = f_{MCLK} \times t = 32\,000\,000 \ \tfrac{\text{ciclos}}{\text{s}} \times 0{,}001 \ \text{s} = 32\,000 \ \text{ciclos}$$

  >[!Warning]
  >El periodo se escribe en ciclos, no en milisegundos. Si más adelante subes el reloj a 80 MHz, tienes que cambiarlo a `80000`. Si no, `millis()` contará 2,5 veces más rápido de lo real. Revisa siempre que `Calculated Period` diga `1.00 ms`.

## 5. Generar el Código
Compila con `Ctrl + B`. En `Debug/syscfg/ti_msp_dl_config.c` aparecen dos funciones nuevas (comentarios añadidos):

  ```C
  SYSCONFIG_WEAK void SYSCFG_DL_GPIO_init(void)
  {
      DL_GPIO_initDigitalInputFeatures(GPIO_BUTTONS_USER_IOMUX, // IOMUX: PA18 como entrada
           DL_GPIO_INVERSION_DISABLE, DL_GPIO_RESISTOR_NONE,    // Sin invertir, sin resistencia interna
           DL_GPIO_HYSTERESIS_DISABLE, DL_GPIO_WAKEUP_DISABLE);
      DL_GPIO_initDigitalOutput(GPIO_LEDS_BLUE_IOMUX);          // IOMUX: PA0 como GPIO
      DL_GPIO_initDigitalOutput(GPIO_LEDS_EXT_IOMUX);           // IOMUX: PA14 como GPIO
      DL_GPIO_clearPins(GPIOA, GPIO_LEDS_EXT_PIN);              // EXT: Initial Value = Cleared
      DL_GPIO_setPins(GPIOA, GPIO_LEDS_BLUE_PIN);               // BLUE: Initial Value = Set
      DL_GPIO_enableOutput(GPIOA, GPIO_LEDS_BLUE_PIN | GPIO_LEDS_EXT_PIN);
  }

  SYSCONFIG_WEAK void SYSCFG_DL_SYSTICK_init(void)
  {
      /*
       * Initializes the SysTick period to 1.00 ms,
       * enables the interrupt, and starts the SysTick Timer
       */
      DL_SYSTICK_config(32000);
  }
  ```

  Fíjate en dos cosas:
  - Para la entrada no hay `enableOutput`: un pin GPIO es entrada mientras no se habilite su salida. Lo único que hace falta es configurar el IOMUX.
  - Aquí aparece `GPIOA` en lugar de `GPIO_LEDS_PORT`. Cuando dos grupos comparten puerto, SysConfig agrupa sus pines en una sola llamada y usa el nombre genérico. Las macros `GPIO_LEDS_PORT` y `GPIO_BUTTONS_PORT` siguen existiendo en `ti_msp_dl_config.h` y son las que debes usar en tu código.

  `DL_SYSTICK_config()` es un alias de `SysTick_Config()` de CMSIS: carga el periodo, habilita la interrupción y arranca el contador en una sola llamada.

## 6. Conexiones Físicas
El botón (`PA18`) y el LED azul (`PA0`) ya están en la placa. Solo hay que conectar el LED externo:

  ```
  PA14 ──[330 Ω]──▶|── GND      PA14 = 1 → LED encendido
                  LED           PA14 = 0 → LED apagado
  ```

  - La pata larga del LED (ánodo) va a la resistencia y la corta (cátodo) a `GND`. En la placa, `PA14` es el pin rotulado **`A14`** y `GND`, cualquiera de los **`G`**.
  - Con un LED rojo (≈ 2 V) circulan unos (3,3 V − 2 V) / 330 Ω ≈ 4 mA, una corriente segura para el pin.

  >[!Note]
  >Este LED es activo en **alto**, al revés que el azul: aquí el pin **da** la corriente (*source*). `PA14` es un pin estándar (*push-pull*), así que puede llevar la salida a 3,3 V, cosa que `PA0` no puede.

# Contador de Milisegundos con SysTick

## ¿Por qué hace falta?
En STM32, `HAL_Init()` configura el SysTick y la HAL ofrece `HAL_GetTick()`, que devuelve los milisegundos desde el arranque. **DriverLib no tiene nada equivalente**: no hay un *tick* global ni una función que lo lea. Si quieres medir tiempo sin bloquear la CPU (anti-rebote, pulsación larga, tareas periódicas), tienes que construirlo tú.

`delay_cycles()` no sirve para esto: **espera**, pero no **mide**. Con un contador que avanza solo (en una interrupción) puedes preguntar "¿cuánto ha pasado desde X?" mientras el programa sigue haciendo otras cosas.

## Implementación de `millis()`
```C
volatile uint32_t g_msTicks = 0;   // Milisegundos desde el arranque

void SysTick_Handler(void)          // El hardware la llama cada 1 ms
{
    g_msTicks++;
}

uint32_t millis(void)
{
    return g_msTicks;
}
```

Así funciona:
1. `SYSCFG_DL_init()` arranca el SysTick con un periodo de 32 000 ciclos.
2. Cada vez que el contador llega a 0 (cada 1 ms), la CPU interrumpe lo que esté haciendo y ejecuta `SysTick_Handler()`.
3. `SysTick_Handler()` incrementa `g_msTicks` y la CPU vuelve a donde estaba.
4. Desde `main()`, `millis()` lee el valor en cualquier momento.

>[!Warning]
>El nombre **`SysTick_Handler`** tiene que ser exacto. La tabla de vectores del archivo de arranque (`startup_mspm0g350x_ticlang.c`) lo declara como *weak*: si lo escribes mal (`Systick_Handler`, `SysTickHandler`…), el código compila sin errores pero la interrupción salta a `Default_Handler()`, que es un `while (1)` vacío. El programa se queda colgado en el primer milisegundo.

>[!Important]
>`g_msTicks` debe ser **`volatile`**. La modifica la interrupción, no el código de `main()`, así que el compilador no lo ve. Sin `volatile`, al activar la optimización puede leerla una sola vez, guardarla en un registro de la CPU y no volver a mirarla nunca: un bucle `while (millis() - inicio < 50)` no terminaría jamás.

>[!Note]
>No hace falta desactivar las interrupciones para leer `g_msTicks`: en el Cortex-M0+ una lectura de 32 bits es una sola instrucción, así que la interrupción no puede ocurrir a medias. Con una variable de 64 bits sí haría falta.

## Desbordamiento a los 49,7 días
`g_msTicks` es un `uint32_t`, así que vuelve a 0 después de 2³² ms:

$$\frac{4\,294\,967\,296 \ \text{ms}}{1000 \times 60 \times 60 \times 24} \approx 49{,}7 \ \text{días}$$

Esto no rompe las comparaciones si **siempre restas** el instante anterior al actual:

```C
if (millis() - lastPress > DEBOUNCE_MS)   // ✅ Correcto incluso al desbordar
if (millis() > lastPress + DEBOUNCE_MS)   // ❌ Falla al desbordar
```

La resta de enteros sin signo es modular: si `lastPress = 4 294 967 290` y `millis()` ya volvió a `4`, `4 - 4 294 967 290` da `10` en un `uint32_t`, que es justo el tiempo transcurrido. Es la misma regla que con `HAL_GetTick()`.

# Implementación del Control por Botón

Todas las implementaciones usan estas definiciones al principio de `main.c`:

```C
#define DELAY_MS(ms)          delay_cycles((CPUCLK_FREQ / 1000) * (ms))   // Del Blink
#define DEBOUNCE_MS           50      // Tiempo de anti-rebote
#define LONG_PRESS_MS         1000    // A partir de aquí, pulsación larga
#define BUTTON_IS_PRESSED()   (DL_GPIO_readPins(GPIO_BUTTONS_PORT, GPIO_BUTTONS_USER_PIN) != 0)
```

## Leer el botón con `DL_GPIO_readPins()`
```C
uint32_t DL_GPIO_readPins(
    gpio,   // Puerto GPIO (ej: GPIO_BUTTONS_PORT)
    pins    // Máscara de pines (ej: GPIO_BUTTONS_USER_PIN)
);          // Devuelve la máscara con los bits de los pines que están en alto
```

`DL_GPIO_readPins()` no devuelve `0` o `1`. Lee el registro de entrada de **todo el puerto** (`DIN31_0`) y lo filtra con la máscara, así que devuelve los bits de los pines pedidos que están en alto:

| Botón | `DL_GPIO_readPins(GPIO_BUTTONS_PORT, GPIO_BUTTONS_USER_PIN)` | En binario |
|---|---|---|
| Suelto | `0` | `0000 0000 0000 0000 0000` |
| Pulsado | `DL_GPIO_PIN_18` = `0x40000` | `0100 0000 0000 0000 0000` |

>[!Warning]
>Nunca compares el resultado con `1`. `if (DL_GPIO_readPins(...) == 1)` **nunca se cumple** para `PA18`, porque al pulsar devuelve `0x40000`. Compara con `!= 0` (como hace `BUTTON_IS_PRESSED()`) o con la propia máscara: `== GPIO_BUTTONS_USER_PIN`. Con `PA0` funcionaría por casualidad, igual que pasaba con `writePinsVal()` en el Blink.

## 1. Lectura Básica (Sin Anti-Rebote)
La versión más directa: mientras el botón esté pulsado, invierte el LED y espera un poco.

```C
while (1) {
    if (BUTTON_IS_PRESSED()) {
        DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
        DELAY_MS(250);   // Sin esta espera, el LED cambiaría miles de veces por pulsación
    }
}
```

Funciona, pero tiene dos problemas:
- Si mantienes el botón pulsado, el LED parpadea cada 250 ms: reacciona al **nivel**, no a la **pulsación**.
- Durante los 250 ms la CPU no hace nada más.

## 2. Anti-Rebote con `millis()`
Al pulsar un botón mecánico, los contactos rebotan durante unos milisegundos antes de quedarse fijos. Sin filtrarlo, el programa ve varias pulsaciones en lugar de una (arriba = `1`, pulsado; abajo = `0`, suelto):

```
                       ┌───────────────────────┐
Lo que haces:     ─────┘                       └───────────

                       ┌┐┌┐┌───────────────────┐┌┐┌┐
Lo que lee PA18:  ─────┘└┘└┘                   └┘└┘└───────
                       └─┬─┘                   └─┬─┘
                      rebote                  rebote
                     (< 50 ms)               (< 50 ms)
```

Esta versión ignora el botón durante `DEBOUNCE_MS` después de cada cambio del LED, usando `millis()` en lugar de un retardo bloqueante:

```C
uint32_t lastToggle = 0;

while (1) {
    if (BUTTON_IS_PRESSED() && (millis() - lastToggle > DEBOUNCE_MS)) {
        DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
        lastToggle = millis();
    }
    DELAY_MS(10);   // Leer el botón cada 10 ms es suficiente
}
```

Ya no se cuentan los rebotes, pero sigue reaccionando al nivel: si mantienes pulsado, el LED cambia cada 50 ms.

## 3. Detección de Flanco de Subida
Para que cada pulsación cambie el LED **una sola vez**, hay que detectar el momento en que el botón pasa de suelto a pulsado (**flanco de subida**). Para eso se guarda el estado de la lectura anterior y se compara con el actual:

| Lectura anterior | Lectura actual | Evento |
|---|---|---|
| `0` | `0` | Sigue suelto |
| `0` | `1` | **Flanco de subida: se acaba de pulsar** |
| `1` | `1` | Sigue pulsado |
| `1` | `0` | Flanco de bajada: se acaba de soltar |

```C
bool buttonState     = false;
bool lastButtonState = false;

while (1) {
    buttonState = BUTTON_IS_PRESSED();

    if (buttonState && !lastButtonState) {   // Flanco de subida
        DELAY_MS(DEBOUNCE_MS);               // Esperar a que pasen los rebotes
        if (BUTTON_IS_PRESSED()) {           // ¿Sigue pulsado? Entonces es real
            DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
        }
    }
    lastButtonState = buttonState;

    DELAY_MS(10);
}
```

`bool`, `true` y `false` vienen de `<stdbool.h>`, que ya incluye `ti_msp_dl_config.h` a través de DriverLib.

## 4. Pulsación Corta y Pulsación Larga
Para distinguir una pulsación corta de una larga hay que medir cuánto tiempo pasa entre el flanco de subida (pulsar) y el de bajada (soltar). Aquí es donde `millis()` resulta imprescindible:

- **Pulsar** (flanco de subida): se guarda `millis()` en `pressStart`.
- **Soltar** (flanco de bajada): la duración es `millis() - pressStart`.
- **Pulsación corta** (< 1 s): invierte el LED azul.
- **Pulsación larga** (≥ 1 s): invierte el LED externo.

```C
bool     buttonState     = false;
bool     lastButtonState = false;
uint32_t pressStart      = 0;

while (1) {
    buttonState = BUTTON_IS_PRESSED();

    if (buttonState && !lastButtonState) {          // Flanco de subida: se pulsa
        pressStart = millis();
        DELAY_MS(DEBOUNCE_MS);                      // Anti-rebote al pulsar
    }

    if (!buttonState && lastButtonState) {          // Flanco de bajada: se suelta
        uint32_t pressDuration = millis() - pressStart;

        if (pressDuration < LONG_PRESS_MS) {
            DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);   // Corta
        } else {
            DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_EXT_PIN);    // Larga
        }
        DELAY_MS(DEBOUNCE_MS);                      // Anti-rebote al soltar
    }

    lastButtonState = buttonState;
    DELAY_MS(10);
}
```

>[!Note]
>El botón también rebota al **soltarlo**. Por eso hay un `DELAY_MS(DEBOUNCE_MS)` en los dos flancos. Sin el segundo, un rebote al soltar después de una pulsación larga se leería como una nueva pulsación de unos pocos milisegundos (corta) y cambiaría también el LED azul.

>[!Tip]
>Si los LEDs cambian solos o una pulsación cuenta doble, sube `DEBOUNCE_MS`: lo normal es que un botón rebote menos de 30 ms, pero los hay peores, sobre todo si están gastados. Si notas el botón lento, bájalo. `LONG_PRESS_MS` también se puede ajustar a tu gusto.

## Código completo de `main.c`
Está en [`main.c`](/PerifericosBasicos/ButtonToggleLed/ButtonToggleLed/main.c) y junta `millis()` con la implementación 4. Aquí se omiten la cabecera y las marcas `USER CODE`. Para probar una de las otras tres, sustituye el contenido del `while (1)` y declara sus variables (como `lastToggle`) justo antes de él.

```C
#include "ti_msp_dl_config.h"

#define DELAY_MS(ms)          delay_cycles((CPUCLK_FREQ / 1000) * (ms))   // Del Blink
#define DEBOUNCE_MS           50      // Tiempo de anti-rebote
#define LONG_PRESS_MS         1000    // A partir de aquí, pulsación larga
#define BUTTON_IS_PRESSED()   (DL_GPIO_readPins(GPIO_BUTTONS_PORT, GPIO_BUTTONS_USER_PIN) != 0)

volatile uint32_t g_msTicks = 0;   // Milisegundos desde el arranque

uint32_t millis(void);             // Prototipo: la definición está después de main()

int main(void)
{
    SYSCFG_DL_init();   // Reloj, GPIO y SysTick, todo lo configurado en ButtonToggleLed.syscfg

    bool     buttonState     = false;
    bool     lastButtonState = false;
    uint32_t pressStart      = 0;

    while (1) {
        buttonState = BUTTON_IS_PRESSED();

        if (buttonState && !lastButtonState) {          // Se pulsa
            pressStart = millis();
            DELAY_MS(DEBOUNCE_MS);
        }

        if (!buttonState && lastButtonState) {          // Se suelta
            uint32_t pressDuration = millis() - pressStart;

            if (pressDuration < LONG_PRESS_MS) {
                DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);   // Corta: LED azul
            } else {
                DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_EXT_PIN);    // Larga: LED externo
            }
            DELAY_MS(DEBOUNCE_MS);
        }

        lastButtonState = buttonState;
        DELAY_MS(10);   // Leer el botón cada 10 ms
    }
}

void SysTick_Handler(void)
{
    g_msTicks++;
}

uint32_t millis(void)
{
    return g_msTicks;
}
```

>[!Note]
>El `main.c` del repositorio incluye además una cabecera de documentación y marcas `USER CODE BEGIN/END` (al estilo de CubeMX) que aquí se omiten. El código es el mismo.

# Cargar el Programa en la Placa
Igual que en el [Blink](/PerifericosBasicos/HelloWorld/README.md#cargar-el-programa-en-la-placa), cambiando el nombre del `.out`:

```bash
openocd -f interface/cmsis-dap.cfg -c "cmsis-dap vid_pid 0x1a86 0x8012" \
        -c "adapter speed 1000" -f target/ti_mspm0.cfg \
        -c "program Debug/ButtonToggleLed.out verify reset exit"
```

Si importaste el proyecto del repositorio, también puedes usar su script, desde la raíz:

```bash
./scripts/flash.sh ButtonToggleLed
```

Para depurar paso a paso, deja abierto el servidor GDB en otra terminal ([cómo se hace](/PerifericosBasicos/HelloWorld/README.md#depurar-paso-a-paso)) y ejecuta:

```bash
gdb-multiarch Debug/ButtonToggleLed.out -ex "target extended-remote :3333" -ex "monitor reset halt" -ex "break main" -ex "continue"
```

>[!Tip]
>Para comprobar que el SysTick funciona, pon un *breakpoint* en `SysTick_Handler` o detén el programa y escribe `print g_msTicks` en GDB: debe valer aproximadamente los milisegundos que lleva el programa corriendo (sin contar el tiempo detenido).

>[!Caution]
>**No mantengas pulsado el botón al grabar, al pulsar `NRST` ni al conectar la placa.** `PA18` es también el pin de invocación del BSL: si está en alto cuando el chip se reinicia (*reset*), arranca el *bootloader* en lugar de tu programa. Esa es justo la vía de rescate del Blink, pero aquí puede pasar sin querer. Si ocurre, suelta el botón y pulsa `NRST`.

# ¿Por qué funciona así?

- **La entrada no necesita `enableOutput`.** Un pin GPIO es entrada mientras no se habilite su salida (`DOE31_0`). Lo que sí es imprescindible es el IOMUX: `DL_GPIO_initDigitalInputFeatures()` pone el pin en modo GPIO y habilita su *buffer* de entrada (`INENA` en el registro `PINCM40` de `PA18`). Sin eso, `DIN31_0` siempre leería `0`.
- **`DL_GPIO_readPins()` lee todo el puerto.** Es literalmente `gpio->DIN31_0 & pins`. Por eso devuelve una máscara y por eso puedes leer varios botones a la vez: `DL_GPIO_readPins(GPIOA, PIN_A | PIN_B)`.
- **¿Por qué pull-down y no pull-up?** En la WeAct, el botón comparte pin con el BSL, que se invoca con un **nivel alto** en `PA18` durante el arranque. Para que no se active solo, el pin tiene que estar en bajo cuando nadie lo pulsa, y de ahí la pull-down externa. La consecuencia es que el botón es activo en alto.
- **El SysTick es parte del núcleo.** Lo define ARM, no TI, y lo controlan los registros `SysTick->LOAD`, `SysTick->VAL` y `SysTick->CTRL` de CMSIS. Por eso la interrupción se llama `SysTick_Handler` en cualquier Cortex-M y el código de `millis()` funcionaría igual en un STM32 sin HAL.
- **Límite del SysTick.** El contador es de 24 bits, así que el periodo máximo es 2²⁴ = 16 777 216 ciclos (unos 524 ms a 32 MHz). Para 1 ms sobra.
- **Los retardos y el SysTick conviven.** `delay_cycles()` es un bucle de CPU y el SysTick sigue contando mientras tanto. La interrupción alarga ligeramente cada `DELAY_MS()` (unos pocos ciclos por milisegundo), una diferencia despreciable aquí.

# Equivalencia con STM32 HAL

| STM32 HAL | MSPM0 DriverLib | Nota |
|---|---|---|
| `HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_10) == GPIO_PIN_SET` | `DL_GPIO_readPins(GPIO_BUTTONS_PORT, GPIO_BUTTONS_USER_PIN) != 0` | Devuelve la máscara, no `0`/`1` |
| `GPIO_Input` en CubeMX | `Direction` = `Input` en SysConfig | |
| `GPIO Pull-up/Pull-down` = `Pull-Down` | `Internal Resistor` = `Pull-Down Resistor` | En la WeAct no hace falta: es externa |
| `HAL_GetTick()` | `millis()` (propia) | No existe en DriverLib |
| SysTick configurado por `HAL_Init()` | Módulo `SYSTICK` en SysConfig | Periodo en ciclos: `32000` = 1 ms |
| `SysTick_Handler()` → `HAL_IncTick()` (en `stm32f4xx_it.c`) | `SysTick_Handler()` → `g_msTicks++` (en `main.c`) | |
| `HAL_Delay(10)` | `DELAY_MS(10)` | Ver el [Blink](/PerifericosBasicos/HelloWorld/README.md#retardos-con-delay_cycles) |
| `GPIO_PIN_SET` / `GPIO_PIN_RESET` | `true` / `false` (tras comparar con `!= 0`) | |

# Resultado Esperado

- Al grabar, los dos LEDs arrancan **apagados**.
- **Pulsación corta** (menos de 1 s): al **soltar** el botón, el LED azul cambia de estado.
- **Pulsación larga** (1 s o más): al **soltar** el botón, el LED externo cambia de estado. El azul no cambia.
- Mientras mantienes el botón pulsado no ocurre nada: la decisión se toma al soltarlo, porque hasta entonces no se sabe cuánto va a durar la pulsación.
- Si **ningún LED responde** y el programa parece colgado: revisa el nombre de `SysTick_Handler`. Detén el programa con GDB: si está en `Default_Handler`, el nombre está mal escrito.
- Si **solo responde el LED azul**: revisa la conexión del LED externo (polaridad y resistencia) y que el pin asignado en SysConfig sea `PA14`.
- Si **todas las pulsaciones son largas** o **todas cortas**: comprueba que `Period (In MCLK Cycles)` es `32000` y que `Calculated Period` dice `1.00 ms`.
- Si una pulsación **cambia el LED dos veces** o cambian los dos LEDs: los rebotes se están colando. Sube `DEBOUNCE_MS`.
- Si nada funciona y tenías pulsado el botón al encender o al pulsar `NRST`: arrancó el *bootloader*. Suelta el botón y pulsa `NRST`.

# Estructura del Directorio

```
ButtonToggleLed/
├── README.md
├── images/                      # Capturas de SysConfig
└── ButtonToggleLed/             # Proyecto de Code Composer Studio
    ├── main.c                   # Lectura del botón y millis()
    └── ButtonToggleLed.syscfg   # Configuración de los pines y del SysTick
```

# Próximas Implementaciones
- [GPIO_Interrupt](/PerifericosBasicos/GPIO_Interrupt/): detectar el botón de `PA18` con una interrupción (`GROUP1_IRQHandler`) en lugar de leer el botón en el `while (1)`.
- Hacer el anti-rebote sin bloquear (sin `DELAY_MS()`), usando solo `millis()`.

# Referencias
- [MSPM0 G-Series Technical Reference Manual (SLAU846)](https://www.ti.com/lit/ug/slau846/slau846.pdf), capítulos *GPIO* e *IOMUX*, y la sección del SysTick en *Cortex-M0+ Processor*.
- [MSPM0G3507 Datasheet (SLASEX6)](https://www.ti.com/lit/ds/symlink/mspm0g3507.pdf), tabla de pines del VQFN-32.
- [MSPM0 Bootloader User's Guide (SLAU887)](https://www.ti.com/lit/ug/slau887/slau887.pdf), invocación del BSL por GPIO.
- Documentación de DriverLib (incluida en el SDK): `~/ti/mspm0_sdk_2_12_00_08/docs/english/driverlib/mspm0g1x0x_g3x0x_api_guide/`, módulos GPIO y SYSTICK.
- Ejemplos del SDK (son para la LaunchPad: copia la lógica, no los pines): `examples/nortos/LP_MSPM0G3507/driverlib/gpio_software_poll` y `systick_periodic_timer`.
- [Repositorio de la WeAct MSPM0G3507 Core Board](https://github.com/WeActStudio/WeActStudio.MSPM0G3507CoreBoard) (esquemático y ejemplos).
- [Versión STM32 de este tutorial](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/ButtonToggleLed).

# Licencia
Este proyecto está bajo la licencia MIT. Consulta el archivo [LICENSE](/LICENSE) para más detalles.
