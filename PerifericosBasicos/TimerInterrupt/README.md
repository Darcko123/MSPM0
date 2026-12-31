# Interrupciones por Timer (TimerInterrupt) en MSPM0

[![License](https://img.shields.io/badge/License-MIT-blue.svg)](https://opensource.org/licenses/MIT)
[![MSPM0](https://img.shields.io/badge/Platform-MSPM0G3507-red)](https://www.ti.com/product/MSPM0G3507)
[![SDK](https://img.shields.io/badge/MSPM0_SDK-2.12.00.08-lightgrey)](https://www.ti.com/tool/MSPM0-SDK)

## Índice
- [Interrupciones por Timer (TimerInterrupt) en MSPM0](#interrupciones-por-timer-timerinterrupt-en-mspm0)
  - [Índice](#índice)
  - [Introducción](#introducción)
  - [¿Qué es un timer y para qué sirve?](#qué-es-un-timer-y-para-qué-sirve)
  - [Características Principales](#características-principales)
  - [Componentes Requeridos](#componentes-requeridos)
- [Timers en MSPM0](#timers-en-mspm0)
  - [Timers disponibles en el MSPM0G3507](#timers-disponibles-en-el-mspm0g3507)
  - [Del reloj a la interrupción](#del-reloj-a-la-interrupción)
- [Cálculo de los Parámetros del Timer](#cálculo-de-los-parámetros-del-timer)
  - [a) Términos](#a-términos)
  - [b) Las fórmulas](#b-las-fórmulas)
  - [c) Límites del timer](#c-límites-del-timer)
  - [d) Procedimiento para cualquier periodo](#d-procedimiento-para-cualquier-periodo)
  - [e) Aplicación a este proyecto](#e-aplicación-a-este-proyecto)
  - [f) Cuando no cabe en 16 bits](#f-cuando-no-cabe-en-16-bits)
  - [g) Configuración final](#g-configuración-final)
- [Configuración del Proyecto en CCS](#configuración-del-proyecto-en-ccs)
  - [1. Crear el Proyecto](#1-crear-el-proyecto)
  - [2. Configurar los LEDs](#2-configurar-los-leds)
  - [3. Configurar los Timers](#3-configurar-los-timers)
  - [4. Generar el Código](#4-generar-el-código)
  - [5. Conexiones Físicas](#5-conexiones-físicas)
- [Implementación de la Interrupción](#implementación-de-la-interrupción)
  - [Habilitar y arrancar los timers](#habilitar-y-arrancar-los-timers)
  - [Estructura de la ISR de un timer](#estructura-de-la-isr-de-un-timer)
  - [Callback común](#callback-común)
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
Este proyecto hace parpadear **dos LEDs a frecuencias distintas** sin un solo retardo en el `while (1)`. Cada LED lo controla su propio timer, que genera una interrupción periódica:

| LED | Pin | Timer | Periodo |
|---|---|---|---|
| Azul (integrado) | `PA0` | `TIMG0` | 200 ms |
| Externo | `PA14` | `TIMG6` | 500 ms |

Es la versión MSPM0 del [tutorial de TimerInterrupt en STM32](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/TimerInterrupt), con los periodos de `TIM2` y `TIM3`. Cambian tres cosas: el reloj se divide en **dos etapas** (divisor + *prescaler*) en lugar de un solo `PSC`, el contador cuenta **hacia abajo** por defecto, y cada timer tiene **su propio vector** de interrupción. Para que el código se lea igual que en STM32, las dos ISR llaman a un *callback* común, `Timer_PeriodElapsedCallback()`, que hace el papel de `HAL_TIM_PeriodElapsedCallback()`.

>[!Tip]
>Este tutorial parte del [GPIO_Interrupt](/PerifericosBasicos/GPIO_Interrupt/README.md). Si no lo has hecho, empieza por ahí: aquí no se repiten `NVIC_EnableIRQ()`, los nombres *weak* de las ISR ni `__WFI()`.

## ¿Qué es un timer y para qué sirve?
Un **timer** (temporizador) es un contador que avanza solo, al ritmo del reloj del chip, mientras la CPU hace otra cosa. Funciona como un temporizador de cocina: le dices cuánto tiempo quieres, él descuenta y te avisa al llegar a cero. En modo **periódico** vuelve a empezar solo y avisa una y otra vez.

Sirve para parpadear un LED, leer un sensor cada segundo, medir cuánto dura algo o generar señales PWM. La ventaja frente a `DELAY_MS()` es que la CPU queda libre mientras el timer cuenta.

**Pasos generales para una tarea periódica**
1. En SysConfig, añade un módulo `TIMER` en modo `Periodic` y escribe el periodo que quieres ([paso 3](#3-configurar-los-timers)).
2. Elige el divisor y el *prescaler* para que ese periodo quepa en el contador (ver [Cálculo de los Parámetros](#cálculo-de-los-parámetros-del-timer)).
3. Habilita su interrupción (`Zero event`) en SysConfig y en `main()`, con `NVIC_EnableIRQ()`.
4. Arráncalo con `DL_TimerG_startCounter()`.
5. Escribe la tarea en su ISR, o en la función a la que llame.

>[!Note]
>La sección de cálculos es la más larga del tutorial. En una primera lectura puedes ir directamente a la [configuración final](#g-configuración-final), hacer funcionar el ejemplo y volver a los cálculos cuando quieras cambiar los periodos.

>[!Tip]
>Si algún término no te suena, búscalo en el [glosario](/PerifericosBasicos/README.md#glosario).

## Características Principales
- ✅ Configuración del módulo `TIMER` de SysConfig en modo **periódico**.
- ✅ Cálculo del divisor, el *prescaler* y el valor de carga (`LOAD`) para un periodo exacto.
- ✅ Límite de los contadores de **16 bits** y cómo detectarlo.
- ✅ Dos timers independientes (`TIMG0`, `TIMG6`), cada uno con su ISR.
- ✅ *Callback* común que identifica el timer por su instancia, igual que en STM32 HAL.
- ✅ Lectura y limpieza de la bandera con `DL_TimerG_getPendingInterrupt()`.
- ✅ Bajo consumo: la CPU duerme con `__WFI()` y solo despierta para invertir un LED.

## Componentes Requeridos
- [Code Composer Studio 12.8.1](https://www.ti.com/tool/CCSTUDIO) con TI Clang 3.2.2.LTS.
- [MSPM0 SDK 2.12.00.08](https://www.ti.com/tool/MSPM0-SDK) y [SysConfig 1.28.0](https://www.ti.com/tool/SYSCONFIG).
- Placa WeAct MSPM0G3507 Core Board V1.0 (MSPM0G3507SRHBR, VQFN-32).
- WCH-LinkE en modo DAP y [TI OpenOCD](https://www.ti.com/tool/download/CCSTUDIO-OPENOCD) 1.5.2 (igual que en el [Blink](/PerifericosBasicos/HelloWorld/README.md#cargar-el-programa-en-la-placa)).
- 1 LED y 1 resistencia de 330 Ω (el otro es el LED azul de la placa).
- Protoboard y cables.
- Cable USB-C para alimentar la placa.

# Timers en MSPM0

## Timers disponibles en el MSPM0G3507
El MSPM0G3507 tiene dos familias de timers: **TIMG** (*general purpose*) y **TIMA** (*advanced*, con más canales, tiempo muerto y fallos, pensados para PWM de motores). Para una interrupción periódica sirve cualquiera; en este tutorial se usan TIMG y se dejan los TIMA libres para PWM.

| Timer | Contador | Dominio de potencia (parte del chip en la que está) | `BUSCLK` | IRQ | Vector |
|---|---|---|---|---|---|
| `TIMG0` | 16 bits | PD0 | `ULPCLK` | 16 | `TIMG0_IRQHandler` |
| `TIMG8` | 16 bits | PD0 | `ULPCLK` | 2 | `TIMG8_IRQHandler` |
| `TIMG6` | 16 bits | PD1 | `MCLK` | 17 | `TIMG6_IRQHandler` |
| `TIMG7` | 16 bits | PD1 | `MCLK` | 20 | `TIMG7_IRQHandler` |
| `TIMG12` | **32 bits** | PD1 | `MCLK` | 21 | `TIMG12_IRQHandler` |
| `TIMA0` | 16 bits | PD1 | `MCLK` (o 2× `MCLK`) | 18 | `TIMA0_IRQHandler` |
| `TIMA1` | 16 bits | PD1 | `MCLK` | 19 | `TIMA1_IRQHandler` |

>[!Note]
>`BUSCLK` es el reloj del bus al que está conectado el timer: `ULPCLK` para los de PD0 y `MCLK` para los de PD1. Con la configuración por defecto de SysConfig (SYSOSC a 32 MHz, sin divisores) **los dos valen 32 MHz**, así que en este tutorial da igual. Si algún día subes `MCLK` a 80 MHz, `ULPCLK` queda limitado a 40 MHz y `TIMG0` dejará de contar al mismo ritmo que `TIMG6`. SysConfig lo tiene en cuenta: revisa siempre `Calculated Timer Clock Source`.

## Del reloj a la interrupción
```
BUSCLK ──► Divisor ──► Prescaler ──► Contador (LOAD → 0) ──► ZERO ──► RIS ──► MIS = RIS & IMASK ──► NVIC ──► TIMGx_IRQHandler()
32 MHz     ÷1 … ÷8     ÷1 … ÷256     cuenta hacia abajo     evento   bandera  ¿está habilitada?     ¿está habilitada?
```

En modo **`Periodic Down Counting`** el contador se carga con `LOAD`, baja de uno en uno a la frecuencia del timer y, al llegar a `0`, genera el evento **`ZERO`** y vuelve a cargar `LOAD` él solo. Un ciclo completo dura `LOAD + 1` cuentas (de `LOAD` a `0`, ambos incluidos).

| Registro | Qué hace | Función de DriverLib |
|---|---|---|
| `CLKSEL` | Fuente de reloj: `BUSCLK`, `MFCLK` o `LFCLK` | `DL_TimerG_setClockConfig()` |
| `CLKDIV` | Divisor de 1 a 8 | `DL_TimerG_setClockConfig()` |
| `CPS` | *Prescaler* de 8 bits (divide entre `CPS + 1`) | `DL_TimerG_setClockConfig()` |
| `LOAD` | Valor desde el que cuenta hacia abajo | `DL_TimerG_setLoadValue()` |
| `CTR` | Valor actual del contador | `DL_TimerG_getTimerCount()` |
| `IMASK` | Habilita cada evento como interrupción (`ZERO`, `LOAD`…) | `DL_TimerG_enableInterrupt()` |
| `IIDX` | Evento pendiente de mayor prioridad. **Leerlo limpia su bandera** | `DL_TimerG_getPendingInterrupt()` |

# Cálculo de los Parámetros del Timer
Para que un timer interrumpa cada $T$ segundos hay que encontrar **tres números**: el divisor ($DIV$), el *prescaler* ($PRESC$) y el valor de carga ($LOAD$). Esta sección explica qué es cada uno y da un procedimiento que sirve para cualquier periodo; al final se aplica a los 200 ms y 500 ms de este proyecto.

## a) Términos

| Símbolo | Qué es | Rango | En este proyecto |
|---|---|---|---|
| $f_{BUSCLK}$ | Frecuencia del reloj que **entra** al timer, antes de dividir | — | 32 MHz |
| $DIV$ | Primera etapa de división (`Timer Clock Divider`) | 1 a 8 | 8 |
| $PRESC$ | Segunda etapa de división (`Timer Clock Prescaler`). En SysConfig se escribe el divisor; en el registro `CPS` se guarda $PRESC - 1$ | 1 a 256 | 100 (registro: 99) |
| $N$ | Divisor total, $N = DIV \times PRESC$ | 1 a 2048 | 800 |
| $f_{timer}$ | Frecuencia a la que el contador da un paso (resta 1) | — | 40 kHz |
| $t_{tick}$ | Duración de un paso, $1/f_{timer}$. Es la **resolución**: todo periodo es un número entero de pasos | — | 25 µs |
| $T$ | Periodo deseado entre dos interrupciones | — | 200 ms / 500 ms |
| $n$ | Cuántos pasos caben en $T$: $n = T \times f_{timer}$ | 1 a 65 536 | 8 000 / 20 000 |
| $LOAD$ | **Valor de carga**: número desde el que el contador empieza a bajar. Vale $n - 1$ | 0 a 65 535 | 7 999 / 19 999 |
| `CTR` | Valor actual del contador | 0 a $LOAD$ | — |
| `ZERO` | Evento que ocurre cuando `CTR` llega a 0: genera la interrupción y recarga `LOAD` | — | — |
| $f_{out}$ | Frecuencia de la interrupción, $1/T$ | — | 5 Hz / 2 Hz |

**¿Qué es `LOAD` y por qué se resta 1?** `LOAD` no es un tiempo, es un **número de partida**. El contador arranca en `LOAD`, baja un paso cada $t_{tick}$ y, al llegar a 0, interrumpe y vuelve a empezar en `LOAD`:

```
            ┌──── LOAD + 1 cuentas = T ─────┐
CTR:  … 1 → 0 → LOAD → LOAD−1 → … → 2 → 1 → 0 → LOAD → …
            ▲                               ▲
          ZERO                            ZERO
```

Entre dos `ZERO` el contador pasa por `LOAD`, `LOAD − 1`, …, `1`, `0`: son **`LOAD + 1` valores**, y cada uno dura un paso. Por ejemplo, con `LOAD = 3` recorre 3, 2, 1, 0: cuatro pasos. Así que, si quieres que el periodo dure $n$ pasos, tienes que cargar $n - 1$.

**`LOAD` es el equivalente del `ARR` de STM32** (el campo `Counter Period` de STM32CubeMX). Los dos guardan el número de pasos del periodo menos 1:

$$ARR = \frac{f_{timer}}{f_{out}} - 1 \qquad\qquad LOAD = T \times f_{timer} - 1$$

Para 500 ms a 40 kHz, en los dos micros el valor es **19 999**. Cambian tres cosas:

| | STM32 (`ARR`) | MSPM0 (`LOAD`) |
|---|---|---|
| Sentido de la cuenta | Por defecto **hacia arriba**: 0 → `ARR` y vuelve a 0 | Por defecto **hacia abajo**: `LOAD` → 0 y recarga `LOAD` |
| Evento que interrumpe | Desbordamiento al pasar de `ARR` a 0 (`UIF`) | Llegada a 0 (`ZERO`) |
| Qué escribes en la herramienta | El número, en `Counter Period` | El **tiempo**, en `Desired Timer Period`; SysConfig calcula `LOAD` |

El sentido de la cuenta no cambia el periodo: en los dos casos el contador pasa por `valor + 1` estados entre una interrupción y la siguiente, y por eso se resta 1 en ambos.

>[!Note]
>MSPM0 también tiene el modo `Periodic Up Counting`, en el que el contador va de 0 a `LOAD`, como con el `ARR`. En ese modo la interrupción se toma del evento `LOAD` en lugar de `ZERO`.

## b) Las fórmulas
El reloj se divide dos veces antes de llegar al contador:

$$f_{timer} = \frac{f_{BUSCLK}}{DIV \times PRESC} = \frac{f_{BUSCLK}}{N}$$

Los pasos que caben en el periodo, y el valor de carga:

$$n = T \times f_{timer} \qquad\qquad LOAD = n - 1 = T \times f_{timer} - 1$$

Y al revés, el periodo que da una configuración:

$$T = \frac{(LOAD + 1) \times DIV \times PRESC}{f_{BUSCLK}} \qquad\qquad f_{out} = \frac{1}{T} = \frac{f_{BUSCLK}}{DIV \times PRESC \times (LOAD + 1)}$$

Es la misma fórmula que en STM32, $f_{out} = \frac{f_{clk}}{(PSC + 1)(ARR + 1)}$, con dos diferencias: el *prescaler* se reparte entre `DIV` y `PRESC`, y `LOAD` hace el papel del `ARR`.

## c) Límites del timer
- **`LOAD` es de 16 bits** (0 a 65 535), así que un periodo puede durar como mucho **65 536 pasos**.
- **El divisor total es como mucho 2048** ($8 \times 256$), mucho menos que los 65 536 del `PSC` de STM32.
- Para un $N$ dado, el periodo va de **1 paso** ($t_{tick}$) a **65 536 pasos** ($65\,536 \times t_{tick}$). Es lo que SysConfig muestra en `Timer Period Range And Resolution`.
- **Más división = periodos más largos, pero resolución peor.** Con $N = 32$ cada paso dura 1 µs y el periodo máximo es 65,5 ms; con $N = 1600$ cada paso dura 50 µs y se llega a 3,28 s.

>[!Important]
>El periodo más largo posible a 32 MHz con 16 bits es $2048 \times 65\,536 / 32\,MHz \approx 4{,}19\ s$. Para periodos más largos usa `TIMG12` (32 bits), `LFCLK` como fuente o un contador en software dentro de la ISR (ver el [apartado f](#f-cuando-no-cabe-en-16-bits)).

## d) Procedimiento para cualquier periodo

**Paso 1. Elegir la fuente de reloj** y anotar su frecuencia, $f_{BUSCLK}$:

| `Timer Clock Source` | Frecuencia | Cuándo usarla |
|---|---|---|
| `BUSCLK` | 32 MHz (`MCLK` o `ULPCLK`) | Por defecto. La que se usa aquí |
| `MFCLK` | 4 MHz fijos | Si cambias `MCLK` y quieres que el timer no se entere. Hay que habilitarla en `SYSCTL`, el módulo de SysConfig para los relojes |
| `LFCLK` | 32 768 Hz | Periodos largos y bajo consumo (sigue funcionando en `STOP` y `STANDBY`) |

**Paso 2. Calcular el divisor mínimo.** Para que $n$ quepa en 16 bits ($n \le 65\,536$):

$$N_{min} = \left\lceil \frac{f_{BUSCLK} \times T}{65\,536} \right\rceil$$

Los corchetes $\lceil\ \rceil$ significan **redondear hacia arriba**. Si $N_{min} > 2048$, el periodo no cabe: ve al [apartado f](#f-cuando-no-cabe-en-16-bits).

**Paso 3. Elegir $N$ y repartirlo entre $DIV$ y $PRESC$.** $N$ tiene que cumplir tres condiciones:
1. $N \ge N_{min}$.
2. Se puede escribir como $DIV \times PRESC$, con $DIV$ entero de 1 a 8 y $PRESC$ entero de 1 a 256.
3. Para que el periodo sea **exacto**, $f_{BUSCLK} \times T / N$ debe dar un número entero. Dicho de otra forma: $T$ tiene que ser múltiplo de la resolución $t_{tick}$.

Lo más cómodo es elegir un $N$ que dé una $f_{timer}$ redonda, porque entonces las cuentas salen de cabeza. Con $f_{BUSCLK} = 32\,MHz$:

| $f_{timer}$ | $N$ | $DIV \times PRESC$ | Resolución ($t_{tick}$) | Periodo máximo |
|---|---|---|---|---|
| 4 MHz | 8 | 8 × 1 | 0,25 µs | 16,4 ms |
| 1 MHz | 32 | 1 × 32 | 1 µs | 65,5 ms |
| 100 kHz | 320 | 4 × 80 | 10 µs | 655 ms |
| 50 kHz | 640 | 8 × 80 | 20 µs | 1,31 s |
| 40 kHz | 800 | 8 × 100 | 25 µs | 1,64 s |
| 20 kHz | 1600 | 8 × 200 | 50 µs | 3,28 s |
| 16 kHz | 2000 | 8 × 250 | 62,5 µs | 4,10 s |

Elige la primera fila cuyo periodo máximo sea mayor que tu $T$ (la de mejor resolución) y comprueba que $T$ es múltiplo de su resolución.

**Paso 4. Calcular `LOAD`:**

$$LOAD = \frac{f_{BUSCLK} \times T}{N} - 1 = T \times f_{timer} - 1$$

**Paso 5. Comprobar.** `LOAD` debe estar entre 0 y 65 535, y al sustituir en la fórmula del periodo debe salir el $T$ que pediste. En SysConfig, `Actual Timer Period` tiene que coincidir con `Desired Timer Period`.

>[!Note]
>Si $T$ no es múltiplo de la resolución, $n$ no es entero y SysConfig lo ajusta a un entero: `Actual Timer Period` ya no coincide con lo pedido, con un error menor que un paso. Por ejemplo, con 40 kHz (25 µs) y $T = 10{,}01\ ms$ saldría $n = 400{,}4$, que no es posible. Si necesitas el valor exacto, elige otro $N$ que cumpla la condición 3.

>[!Tip]
>Cada timer tiene su propio $DIV$ y $PRESC$. Si usas varios timers no tienen por qué compartir divisor; en este proyecto los dos usan el mismo solo por comodidad.

**Ejemplo de práctica: $T = 3\ s$** con `BUSCLK` a 32 MHz.
1. $f_{BUSCLK} = 32\,000\,000\ Hz$.
2. $N_{min} = \lceil 32\,000\,000 \times 3 / 65\,536 \rceil = \lceil 1464{,}8 \rceil = 1465$.
3. En la tabla, la primera fila con periodo máximo mayor que 3 s es **20 kHz** ($N = 1600 \ge 1465$, $DIV = 8$, $PRESC = 200$). 3 s es múltiplo de 50 µs ✓.
4. $LOAD = 3 \times 20\,000 - 1 = 59\,999$ (cabe en 16 bits ✓).
5. $T = (59\,999 + 1) \times 8 \times 200 / 32\,000\,000 = 3\ s$ ✓.

En SysConfig: `Divided by 8`, `Timer Clock Prescaler` = `200`, `Desired Timer Period` = `3 s`.

## e) Aplicación a este proyecto

| LED | Periodo ($T$) | Frecuencia de la interrupción ($f_{out} = 1/T$) |
|---|---|---|
| Azul | 200 ms | 5 Hz |
| Externo | 500 ms | 2 Hz |

El LED se invierte en cada interrupción, así que un ciclo completo encendido-apagado dura el doble: el LED azul se enciende 200 ms y se apaga 200 ms.

**Paso 1.** `BUSCLK`, $f_{BUSCLK} = 32\ MHz$.

**Paso 2.** Como los dos timers van a compartir divisor, manda el periodo más largo (500 ms):

$$N_{min} = \left\lceil \frac{32\,000\,000 \times 0{,}5}{65\,536} \right\rceil = \lceil 244{,}1 \rceil = 245$$

**Paso 3.** $N$ tiene que dividir exactamente a los dos productos:

$$0{,}2 \times 32\,MHz = 6\,400\,000 \qquad 0{,}5 \times 32\,MHz = 16\,000\,000$$

Algunos valores que cumplen las tres condiciones:

| $N$ | $DIV \times PRESC$ | $f_{timer}$ | Resolución | Periodo máximo |
|---|---|---|---|---|
| 256 | 1 × 256 | 125 kHz | 8 µs | 0,52 s |
| 320 | 4 × 80 | 100 kHz | 10 µs | 0,66 s |
| 400 | 2 × 200 | 80 kHz | 12,5 µs | 0,82 s |
| **800** | **8 × 100** | **40 kHz** | **25 µs** | **1,64 s** |

Se elige **800** ($DIV = 8$, $PRESC = 100$): con 256 los 500 ms quedan casi en el límite (62 500 de 65 536 pasos), mientras que 800 deja margen para alargar los periodos hasta 1,6 s sin tocar el reloj (por ejemplo, para el tercer LED de 750 ms de la versión STM32, ver el [apartado f](#f-cuando-no-cabe-en-16-bits)).

**Paso 4.** Con $f_{timer} = 32\,MHz / 800 = 40\,000\ Hz$:

| LED | $T$ | $n = T \times f_{timer}$ | $LOAD = n - 1$ |
|---|---|---|---|
| Azul | 200 ms | $0{,}2 \times 40\,000 = 8\,000$ | 7 999 |
| Externo | 500 ms | $0{,}5 \times 40\,000 = 20\,000$ | 19 999 |

**Paso 5.** Con el LED externo:

$$f_{out} = \frac{32\,000\,000}{8 \times 100 \times (19\,999 + 1)} = \frac{32\,000\,000}{16\,000\,000} = 2\ Hz \quad\Rightarrow\quad T = 500\ ms \ ✓$$

>[!Note]
>En SysConfig **no escribes `LOAD`**: escribes el periodo en `Desired Timer Period` y SysConfig calcula `LOAD` con la misma fórmula. Hacer la cuenta a mano sirve para elegir `DIV` y `PRESC` y para comprobar que `Actual Timer Period` coincide con lo que pediste.

## f) Cuando no cabe en 16 bits
El ejemplo del SDK (`timx_timer_mode_periodic_sleep`) usa $DIV = 1$ y $PRESC = 256$, es decir, $f_{timer} = 32\,MHz / 256 = 125\ kHz$. Con esa configuración los dos LEDs de este proyecto caben, pero el tercer LED de la versión STM32 (`TIM4`, 750 ms) ya no:

| LED | $n = T \times f_{timer}$ | ¿Cabe en 16 bits? |
|---|---|---|
| Azul (200 ms) | $0{,}2 \times 125\,000 = 25\,000$ | ✅ |
| Externo (500 ms) | $0{,}5 \times 125\,000 = 62\,500$ | ✅ (justo) |
| Tercer LED (750 ms) | $0{,}75 \times 125\,000 = 93\,750$ | ❌ > 65 536 |

`Timer Period Range And Resolution` diría `8.00 us to 524.29 ms`: 750 ms está fuera del rango y SysConfig marca el campo con error. Hay tres soluciones:
1. Subir el divisor, como en el [paso 2](#d-procedimiento-para-cualquier-periodo) ($N_{min} = 367$; con $DIV = 2$, $N = 512$ ya basta: 62,5 kHz → 46 875 pasos).
2. Usar `TIMG12`, que es de 32 bits (hasta 2³² pasos).
3. Dejar el *prescaler* y contar interrupciones en software (por ejemplo, invertir el LED cada 3 interrupciones de 250 ms).

## g) Configuración final

| Parámetro | `TIMER_BLUE` | `TIMER_EXT` |
|---|---|---|
| Timer | `TIMG0` | `TIMG6` |
| `Timer Clock Source` | `BUSCLK` | `BUSCLK` |
| `Timer Clock Divider` | `Divided by 8` | `Divided by 8` |
| `Timer Clock Prescaler` | `100` | `100` |
| `Timer Clock Frequency` | 40 kHz | 40 kHz |
| `Timer Mode` | `Periodic Down Counting` | `Periodic Down Counting` |
| `Desired Timer Period` | `200 ms` | `500 ms` |
| `LOAD` (calculado) | 7 999 | 19 999 |
| `Enable Interrupts` | `Zero event` | `Zero event` |

# Configuración del Proyecto en CCS

## 1. Crear el Proyecto
Sigue los pasos 1 a 4 del [Blink](/PerifericosBasicos/HelloWorld/README.md#configuración-del-proyecto-en-ccs) con estos nombres:

  | Elemento | Nombre original | Nombre nuevo |
  |---|---|---|
  | Proyecto | `empty_mspm0g3507_nortos_ticlang` | `TimerInterrupt` |
  | Código fuente | `empty_mspm0g3507.c` | `main.c` |
  | Configuración | `empty_mspm0g3507.syscfg` | `TimerInterrupt.syscfg` |

  No te olvides de cambiar el encapsulado a **`VQFN-32(RHB)`** y de bajar la optimización a **`0`**.

  >[!Tip]
  >¿Prefieres partir del proyecto ya hecho? Impórtalo como se explica en [Usar un proyecto ya hecho](/PerifericosBasicos/README.md#usar-un-proyecto-ya-hecho). Los pasos siguientes te servirán para entender su configuración.

## 2. Configurar los LEDs
Igual que en el [paso 2 del GPIO_Interrupt](/PerifericosBasicos/GPIO_Interrupt/README.md#2-configurar-los-leds): un módulo `GPIO` llamado **`GPIO_LEDS`** con dos salidas.

  | Campo | Pin 1 | Pin 2 |
  |---|---|---|
  | `Name` | `BLUE` | `EXT` |
  | `Direction` | `Output` | `Output` |
  | `Initial Value` | `Set` | `Cleared` |
  | `Assigned Port` | `PORTA` | `PORTA` |
  | `Assigned Pin` | `0` | `14` |

  >[!Tip]
  >Si prefieres otro pin para el LED externo, cámbialo en SysConfig: el código no cambia porque usa las macros `GPIO_LEDS_EXT_*`. Evita `PA1` (*open-drain*), `PA18` (botón y BSL) y `PA19`/`PA20` (SWD).

  Comprueba en el dibujo del chip que los pines 1 (`PA0`) y 18 (`PA14`) están en verde. Con los del SWD, el contador debe decir `GPIO Used 4/28`.

## 3. Configurar los Timers
En `SysConfig` → `TIMER` pulsa `ADD` dos veces. En cada instancia:

1. Cambia el `Name` (`TIMER_BLUE`, `TIMER_EXT`). SysConfig forma las macros con él: `TIMER_BLUE_INST`, `TIMER_BLUE_INST_IRQHandler`…
2. Deja `Timer Profiles` en `Custom` (cambia solo al tocar cualquier campo).
3. Rellena `Basic Configuration` con los valores de la [configuración final](#g-configuración-final).
4. En `Interrupts Configuration` → `Enable Interrupts`, marca **`Zero event`**.
5. En `PinMux`, elige `TIMG0` para `TIMER_BLUE` y `TIMG6` para `TIMER_EXT`. Si lo dejas en `Any`, SysConfig elige uno y la ISR sigue funcionando gracias a las macros, pero es más fácil depurar sabiendo cuál es.

  | Campo | Valor | Por qué |
  |---|---|---|
  | `Timer Clock Source` | `BUSCLK` | 32 MHz |
  | `Timer Clock Divider` | `Divided by 8` | Primera etapa: 32 MHz → 4 MHz |
  | `Timer Clock Prescaler` | `100` | Segunda etapa: 4 MHz → 40 kHz |
  | `Timer Mode` | `Periodic Down Counting` | Se recarga solo al llegar a 0. El modo por defecto es `One-shot`: cuenta una vez y se para |
  | `Desired Timer Period` | `200 ms` / `500 ms` | SysConfig calcula `LOAD` |
  | `Start Timer` | ❌ | Se arrancan los dos en `main()` |
  | `Enable Interrupts` | `Zero event` | Interrupción cada vez que el contador llega a 0 |

  Debajo del divisor y el *prescaler*, SysConfig muestra los valores calculados. Para `TIMER_EXT` deben ser:

  | Campo calculado | Valor esperado |
  |---|---|
  | `Calculated Timer Clock Source` | `4.00 MHz` (32 MHz ÷ 8) |
  | `Timer Clock Frequency` | `40.00 kHz` |
  | `Timer Period Range And Resolution` | `25.00 us to 1.64 s w/ resolution of 25.00 us` |
  | `Actual Timer Period` | `500.00 ms` |

  >[!Warning]
  >Si `Actual Timer Period` no coincide con `Desired Timer Period`, el periodo no da un número entero de cuentas y SysConfig ha redondeado. Repasa el [paso 3 del procedimiento](#d-procedimiento-para-cualquier-periodo).

  >[!Note]
  >Igual que con el GPIO, `Interrupt Priority` aparece en `Default`. Aquí cada timer tiene su propio vector, así que la prioridad sí es independiente para cada uno.

## 4. Generar el Código
Compila con `Ctrl + B`. En `Debug/syscfg/ti_msp_dl_config.c` aparece una función de inicialización por timer. La de `TIMER_EXT` queda así (comentarios simplificados):

  ```C
  /* 40 000 Hz = 32 000 000 Hz / (8 * (99 + 1)) */
  static const DL_TimerG_ClockConfig gTIMER_EXTClockConfig = {
      .clockSel    = DL_TIMER_CLOCK_BUSCLK,
      .divideRatio = DL_TIMER_CLOCK_DIVIDE_8,   // DIV
      .prescale    = 99U,                       // PRESC − 1
  };

  /* LOAD = (500 ms * 40 000 Hz) - 1 = 19 999 */
  static const DL_TimerG_TimerConfig gTIMER_EXTTimerConfig = {
      .period     = TIMER_EXT_INST_LOAD_VALUE,
      .timerMode  = DL_TIMER_TIMER_MODE_PERIODIC,
      .startTimer = DL_TIMER_STOP,              // Start Timer sin marcar
  };

  SYSCONFIG_WEAK void SYSCFG_DL_TIMER_EXT_init(void) {
      DL_TimerG_setClockConfig(TIMER_EXT_INST,
          (DL_TimerG_ClockConfig *) &gTIMER_EXTClockConfig);
      DL_TimerG_initTimerMode(TIMER_EXT_INST,
          (DL_TimerG_TimerConfig *) &gTIMER_EXTTimerConfig);
      DL_TimerG_enableInterrupt(TIMER_EXT_INST, DL_TIMERG_INTERRUPT_ZERO_EVENT);  // IMASK
      DL_TimerG_enableClock(TIMER_EXT_INST);
  }
  ```

  Y en `ti_msp_dl_config.h`:

  ```C
  #define TIMER_EXT_INST                  (TIMG6)
  #define TIMER_EXT_INST_IRQHandler       TIMG6_IRQHandler     // Nombre real de la ISR
  #define TIMER_EXT_INST_INT_IRQN         (TIMG6_INT_IRQn)     // Número de IRQ en el NVIC (17)
  #define TIMER_EXT_INST_LOAD_VALUE       (19999U)
  ```

  Fíjate en tres cosas:
  - `.prescale` vale `99`, no `100`: guarda el valor del registro (`PRESC − 1`), no el divisor que escribiste en SysConfig.
  - `TIMER_EXT_INST_LOAD_VALUE` vale `19999`: el mismo `LOAD` que calculamos a mano.
  - **No hay `NVIC_EnableIRQ()` ni `DL_TimerG_startCounter()`.** Lo primero nunca lo genera SysConfig; lo segundo, porque `Start Timer` está sin marcar. Las dos cosas se hacen en `main()`.

  >[!Note]
  >El comentario que genera SysConfig sobre `ClockConfig` escribe como frecuencia de la fuente el reloj **ya dividido** entre `DIV` (4 MHz) y luego vuelve a dividir entre `DIV`, así que la cuenta de ese comentario no cuadra (`4 000 000 / (8 × 100)` no da 40 000). Es solo el comentario: los valores de la estructura son correctos. Fíate de los campos calculados de la interfaz.

## 5. Conexiones Físicas
El LED azul (`PA0`) ya está en la placa. El LED externo es el mismo del ButtonToggleLed:

  ```
  PA14 ──[330 Ω]──▶|── GND      LED externo (activo en alto)
                  LED
  ```

  | Elemento | Pin | Conexión |
  |---|---|---|
  | LED azul | `PA0` | En la placa |
  | LED externo | `PA14` | `PA14` → 330 Ω → ánodo; cátodo → `GND` |

  >[!Tip]
  >Resistencias entre 220 Ω y 470 Ω funcionan bien según el brillo que quieras. Si un LED no enciende, revisa su polaridad: la pata larga (ánodo) va hacia la resistencia.

# Implementación de la Interrupción

## Habilitar y arrancar los timers
Igual que con el GPIO, SysConfig configura el periférico pero **no habilita la línea en el NVIC**. Además hay que arrancar los contadores. Los dos pasos juntos equivalen a `HAL_TIM_Base_Start_IT(&htimx)`:

```C
int main(void)
{
    SYSCFG_DL_init();

    NVIC_EnableIRQ(TIMER_BLUE_INST_INT_IRQN);   // 1. Habilitar la línea en el NVIC
    DL_TimerG_startCounter(TIMER_BLUE_INST);    // 2. Arrancar el contador (TIMG0)

    NVIC_EnableIRQ(TIMER_EXT_INST_INT_IRQN);
    DL_TimerG_startCounter(TIMER_EXT_INST);     // TIMG6

    while (1) {
        __WFI();                                // Dormir hasta la siguiente interrupción
    }
}
```

`DL_TimerG_startCounter()` hace la parte de "arrancar" de `HAL_TIM_Base_Start_IT()`, pero no habilita nada: solo pone el contador en marcha. La interrupción ya quedó habilitada en `IMASK` dentro de `SYSCFG_DL_init()`.

>[!Note]
>Se habilita el NVIC **antes** de arrancar cada contador para no perder la primera interrupción. En la práctica daría igual (el primer `ZERO` llega 200 ms después), pero es buena costumbre: primero preparas quién atiende, luego enciendes lo que interrumpe.

>[!Warning]
>Si te olvidas de `NVIC_EnableIRQ()`, el LED de ese timer no parpadea y todo lo demás sigue funcionando. Si te olvidas de `DL_TimerG_startCounter()`, pasa lo mismo, pero `CTR` se queda fijo (lo puedes ver con el depurador). Si marcaste `Start Timer` en SysConfig, no hace falta llamarla.

## Estructura de la ISR de un timer
```C
void TIMER_BLUE_INST_IRQHandler(void)                                   // Se expande a TIMG0_IRQHandler
{
    if (DL_TimerG_getPendingInterrupt(TIMER_BLUE_INST) == DL_TIMER_IIDX_ZERO)  // Lee IIDX (y limpia la bandera)
    {
        Timer_PeriodElapsedCallback(TIMER_BLUE_INST);                   // El contador llegó a 0
    }
}
```

La ISR hace lo mismo que `HAL_TIM_IRQHandler()` en STM32: averigua qué evento ocurrió, limpia su bandera y llama al *callback*. Comparada con `GROUP1_IRQHandler()` del GPIO_Interrupt, es más sencilla:
- **No hay grupo.** Cada timer tiene su propio vector, así que no hace falta `DL_Interrupt_getPendingGroup()`: si se ejecuta `TIMG0_IRQHandler()`, fue `TIMG0`.
- **No hay que limpiar la bandera a mano.** `DL_TimerG_getPendingInterrupt()` lee el registro `IIDX`, y **leer `IIDX` limpia la bandera** del evento que devuelve. En el GPIO_Interrupt se usaba la máscara `MIS`, que no la limpia, y por eso hacía falta `DL_GPIO_clearInterruptStatus()`.

>[!Important]
>Llama a `DL_TimerG_getPendingInterrupt()` **una sola vez** por entrada a la ISR. Cada lectura limpia una bandera: si lo llamas en dos `if` seguidos, el segundo ya no ve el evento. Si habilitas más eventos (`LOAD`, `CC0`…), guarda el resultado en una variable o usa un `switch`.

>[!Warning]
>Define la función con la macro (`TIMER_BLUE_INST_IRQHandler`) o con el nombre exacto (`TIMG0_IRQHandler`). Si lo escribes mal, compila sin errores y el primer `ZERO` cuelga el programa en `Default_Handler()`, igual que con `GROUP1_IRQHandler`. Usar la macro tiene otra ventaja: si cambias el periférico en SysConfig, el código sigue funcionando.

## Callback común
En STM32 todos los timers terminan en el mismo `HAL_TIM_PeriodElapsedCallback(htim)`, y dentro se compara `htim->Instance` para saber cuál fue. DriverLib no tiene esa capa, pero se puede imitar: cada ISR llama a una función común y le dice qué timer fue. Para eso le pasa `TIMER_BLUE_INST`, que es un [puntero](/PerifericosBasicos/README.md#c-que-quizá-no-hayas-visto) a los registros de `TIMG0`.

```C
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
```

Es la misma lógica que `if (htim->Instance == TIM2)` en la versión STM32, así que el código de aplicación se lee igual en los dos micros.

>[!Note]
>En MSPM0 el *callback* es opcional: como cada timer ya tiene su vector, también podrías invertir el LED directamente dentro de cada ISR. Aquí se usa para que la estructura coincida con la del HAL.

## Código completo de `main.c`
Está en [`main.c`](/PerifericosBasicos/TimerInterrupt/TimerInterrupt/main.c):

```C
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
```

>[!Tip]
>Dentro del *callback* puede ir cualquier tarea periódica: leer un sensor, arrancar una conversión del ADC, enviar un dato por UART… Mantenla corta, porque se ejecuta dentro de la ISR, por el mismo motivo que en el GPIO_Interrupt: mientras dura, las interrupciones de igual o menor prioridad esperan. Si la tarea es larga, usa una bandera `volatile` y hazla en el `while (1)` ([procesamiento diferido](/PerifericosBasicos/GPIO_Interrupt/README.md#3-procesamiento-diferido-con-banderas)).

# Cargar el Programa en la Placa
Igual que en el [Blink](/PerifericosBasicos/HelloWorld/README.md#cargar-el-programa-en-la-placa), cambiando el nombre del `.out`:

```bash
openocd -f interface/cmsis-dap.cfg -c "cmsis-dap vid_pid 0x1a86 0x8012" \
        -c "adapter speed 1000" -f target/ti_mspm0.cfg \
        -c "program Debug/TimerInterrupt.out verify reset exit"
```

Si importaste el proyecto del repositorio, también puedes usar su script, desde la raíz:

```bash
./scripts/flash.sh TimerInterrupt
```

Para depurar paso a paso, deja abierto el servidor GDB en otra terminal ([cómo se hace](/PerifericosBasicos/HelloWorld/README.md#depurar-paso-a-paso)) y ejecuta:

```bash
gdb-multiarch Debug/TimerInterrupt.out -ex "target extended-remote :3333" -ex "monitor reset halt" -ex "break Timer_PeriodElapsedCallback" -ex "continue"
```

>[!Tip]
>Con el programa detenido, `print TIMG6->COUNTERREGS.LOAD` debe dar `19999`, y `print TIMG6->COUNTERREGS.CTR` muestra por dónde va la cuenta. Si `CTR` vale siempre lo mismo y la ISR nunca se alcanza, el contador no está arrancado.

>[!Caution]
>**No mantengas pulsado el botón de `PA18` al grabar, al pulsar `NRST` ni al conectar la placa**: arrancaría el *bootloader* en lugar de tu programa (ver el [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md#cargar-el-programa-en-la-placa)).

# ¿Por qué funciona así?

- **El tiempo lo mide el hardware.** El timer cuenta con su propio reloj, sin que la CPU intervenga. La CPU solo despierta al llegar a `ZERO`, invierte el LED y vuelve a dormir. Los dos timers cuentan en paralelo y no se retrasan entre sí, cosa que con `DELAY_MS()` en el `while (1)` sería imposible.
- **Dos etapas de división.** `CLKDIV` (1 a 8) y `CPS` (1 a 256) se multiplican: hasta 2048 en total. Es menos flexible que el `PSC` de 16 bits de STM32, por eso hay que vigilar que `LOAD` quepa en 16 bits.
- **`LOAD + 1` cuentas.** El contador pasa por `LOAD`, `LOAD − 1`, …, `1`, `0`: son `LOAD + 1` valores. Por eso se resta 1, igual que en el `ARR` de STM32.
- **Recarga automática.** En modo periódico, al llegar a `0` el hardware vuelve a cargar `LOAD` en el mismo ciclo. El periodo no depende de cuánto tarde la ISR: aunque la ISR se retrase, el siguiente `ZERO` llega a su hora.
- **Leer `IIDX` limpia la bandera.** `IIDX` devuelve el evento pendiente de mayor prioridad y, al leerlo, limpia su bit en `RIS`. Si hubiera varios eventos (por ejemplo `ZERO` y `LOAD`), cada lectura devuelve el siguiente.
- **Un vector por timer, un *callback* para todos.** A diferencia de los GPIO (que comparten `INT_GROUP1`), cada timer tiene su entrada en la tabla de vectores y puede tener su propia prioridad. Las ISR solo limpian la bandera y pasan su instancia al *callback*, que compara punteros (`timer == TIMER_BLUE_INST`) igual que el HAL compara `htim->Instance`.
- **`__WFI()` y `SLEEP0`.** En `SLEEP0` (el modo por defecto) `BUSCLK` sigue funcionando y los timers cuentan mientras la CPU duerme. En `STOP` o `STANDBY` `BUSCLK` se apaga: habría que usar `LFCLK` como fuente (ver Próximas Implementaciones).

# Equivalencia con STM32 HAL

| STM32 HAL | MSPM0 DriverLib | Nota |
|---|---|---|
| `TIM2`, `TIM3` | `TIMG0`, `TIMG6` | `TIM4` (750 ms) no está en esta versión |
| Reloj de APB1 (×2 si el prescaler del bus ≠ 1) | `BUSCLK` (`MCLK` o `ULPCLK` según el dominio) | |
| `Prescaler` (`PSC`, 16 bits) | `Timer Clock Divider` (1-8) × `Timer Clock Prescaler` (1-256) | Máximo 65 536 vs. 2048 |
| `Counter Period` (`ARR`) | `LOAD` (SysConfig lo calcula desde `Desired Timer Period`) | |
| `Counter Mode: Up` | `Timer Mode: Periodic Down Counting` | También hay `Periodic Up Counting` |
| Evento de actualización (`UIF`) | Evento `ZERO` (`DL_TIMER_IIDX_ZERO`) | |
| `HAL_TIM_Base_Start_IT(&htim2)` | `NVIC_EnableIRQ(...)` + `DL_TimerG_startCounter(...)` | SysConfig ya habilita `IMASK` |
| `TIM2_IRQHandler` → `HAL_TIM_IRQHandler()` → callback | `TIMG0_IRQHandler` → `Timer_PeriodElapsedCallback()` | La ISR hace a mano el trabajo de `HAL_TIM_IRQHandler()` |
| `HAL_TIM_PeriodElapsedCallback()` común + `if (htim->Instance == TIM2)` | `Timer_PeriodElapsedCallback()` común + `if (timer == TIMER_BLUE_INST)` | El *callback* lo escribe el usuario; DriverLib no lo trae |
| `HAL_TIM_IRQHandler()` limpia `UIF` | `DL_TimerG_getPendingInterrupt()` limpia la bandera al leer `IIDX` | |
| `HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_12)` | `DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN)` | |

# Resultado Esperado

- Al grabar, los dos LEDs arrancan **apagados** y empiezan a parpadear a la vez.
- El LED azul (`PA0`) cambia cada **200 ms** (2,5 parpadeos por segundo) y el externo (`PA14`) cada **500 ms** (1 por segundo).
- Cada 1 s (el mínimo común múltiplo de 200 y 500 ms) los dos LEDs cambian **en el mismo instante**, aunque uno se encienda y el otro se apague. El patrón completo se repite cada 2 s.
- Si **un LED no parpadea** y el otro sí: falta su `NVIC_EnableIRQ()` o su `DL_TimerG_startCounter()`, o no marcaste `Zero event` en su timer.
- Si **ninguno parpadea** pero el programa no está colgado: revisa que `Timer Mode` sea `Periodic` y no `One-shot` (el LED cambiaría una sola vez).
- Si **el programa se cuelga en el primer cambio**: el nombre de la ISR está mal escrito. Detén el programa con GDB: si está en `Default_Handler`, revisa los nombres.
- Si **un LED parpadea a otra velocidad**: compara `Actual Timer Period` con `Desired Timer Period` en SysConfig, y que `Calculated Timer Clock Source` diga `4.00 MHz`.
- Si quieres medirlo con precisión, conecta un osciloscopio o analizador lógico a `PA14`: el pulso en alto debe durar 500 ms.

# Estructura del Directorio

```
TimerInterrupt/
├── README.md
└── TimerInterrupt/             # Proyecto de Code Composer Studio
    ├── main.c                  # Arranque de los timers, ISR y callback
    └── TimerInterrupt.syscfg   # Configuración de los pines y de los dos timers
```

# Próximas Implementaciones
- Añadir el tercer LED de la versión STM32 (`TIMG7`, 750 ms en `PA15`): un timer más en SysConfig, su ISR y un `if` más en el *callback*.
- Usar `LFCLK` (32 768 Hz) como fuente y dormir en `STOP` o `STANDBY` con un timer de bajo consumo.
- Sustituir el contador `millis()` del SysTick por un timer, dejando el SysTick libre.
- Generar **PWM** con los canales de captura/comparación (`CC0`, `CC1`) para controlar el brillo de un LED.
- Usar el evento `ZERO` para disparar el **ADC** por el *Event Fabric*, sin pasar por la CPU.
- Medir el ancho de un pulso en modo **captura**.

# Referencias
- [MSPM0 G-Series Technical Reference Manual (SLAU846)](https://www.ti.com/lit/ug/slau846/slau846.pdf), capítulo *TIMx* (reloj, modos de conteo, `IIDX`).
- [MSPM0G3507 Datasheet (SLASEX6)](https://www.ti.com/lit/ds/symlink/mspm0g3507.pdf), tabla de timers, dominios de potencia y tabla de interrupciones.
- Documentación de DriverLib (incluida en el SDK): `~/ti/mspm0_sdk_2_12_00_08/docs/english/driverlib/mspm0g1x0x_g3x0x_api_guide/`, módulos TIMER y TIMERG.
- Ejemplos del SDK (son para la LaunchPad: copia la lógica, no los pines): `examples/nortos/LP_MSPM0G3507/driverlib/timx_timer_mode_periodic_sleep` y `timg_32bit_timer_mode_periodic_sleep`.
- [Repositorio de la WeAct MSPM0G3507 Core Board](https://github.com/WeActStudio/WeActStudio.MSPM0G3507CoreBoard) (esquemático y ejemplos).
- [Versión STM32 de este tutorial (TimerInterrupt)](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/TimerInterrupt).

# Licencia
Este proyecto está bajo la licencia MIT. Consulta el archivo [LICENSE](/LICENSE) para más detalles.
