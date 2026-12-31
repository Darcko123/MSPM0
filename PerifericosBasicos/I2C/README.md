# Comunicación I2C en MSPM0

[![License](https://img.shields.io/badge/License-MIT-blue.svg)](https://opensource.org/licenses/MIT)
[![MSPM0](https://img.shields.io/badge/Platform-MSPM0G3507-red)](https://www.ti.com/product/MSPM0G3507)
[![SDK](https://img.shields.io/badge/MSPM0_SDK-2.12.00.08-lightgrey)](https://www.ti.com/tool/MSPM0-SDK)
[![I2C](https://img.shields.io/badge/Protocol-I2C-yellow)](https://es.wikipedia.org/wiki/I%C2%B2C)

## Índice
- [Comunicación I2C en MSPM0](#comunicación-i2c-en-mspm0)
  - [Índice](#índice)
  - [Introducción](#introducción)
  - [¿Qué es el I2C y para qué sirve?](#qué-es-el-i2c-y-para-qué-sirve)
  - [Características Principales](#características-principales)
  - [Componentes Requeridos](#componentes-requeridos)
- [Conceptos Básicos](#conceptos-básicos)
  - [Dirección de 7 bits](#dirección-de-7-bits)
  - [ACK y NACK](#ack-y-nack)
  - [Resistencias Pull-Up](#resistencias-pull-up)
  - [Lectura y Escritura de un Registro en el Bus](#lectura-y-escritura-de-un-registro-en-el-bus)
- [I2C en MSPM0](#i2c-en-mspm0)
  - [Elección de los pines](#elección-de-los-pines)
  - [Velocidad del bus](#velocidad-del-bus)
  - [Las FIFO](#las-fifo)
  - [Escribir y leer en una sola transferencia](#escribir-y-leer-en-una-sola-transferencia)
- [Configuración del Proyecto en CCS](#configuración-del-proyecto-en-ccs)
  - [1. Crear el Proyecto](#1-crear-el-proyecto)
  - [2. Configurar el I2C](#2-configurar-el-i2c)
  - [3. Configurar el UART](#3-configurar-el-uart)
  - [4. Configurar el SysTick](#4-configurar-el-systick)
  - [5. Configurar el LED](#5-configurar-el-led)
  - [6. Generar el Código](#6-generar-el-código)
  - [7. Conexiones Físicas](#7-conexiones-físicas)
- [Funciones Auxiliares](#funciones-auxiliares)
  - [Includes, definiciones y prototipos](#includes-definiciones-y-prototipos)
  - [Tiempo y mensajes: `millis()` y `UART_Printf()`](#tiempo-y-mensajes-millis-y-uart_printf)
  - [Preparar e iniciar una transferencia](#preparar-e-iniciar-una-transferencia)
  - [`I2C_Transfer()`: la función que lo hace todo](#i2c_transfer-la-función-que-lo-hace-todo)
  - [Reiniciar el periférico](#reiniciar-el-periférico)
- [Escáner del Bus I2C](#escáner-del-bus-i2c)
  - [Código del Escáner](#código-del-escáner)
  - [Explicación del Funcionamiento](#explicación-del-funcionamiento)
  - [Direcciones de Dispositivos Comunes](#direcciones-de-dispositivos-comunes)
- [Acceso a Registros por Polling](#acceso-a-registros-por-polling)
  - [Funciones de acceso a registros](#funciones-de-acceso-a-registros)
  - [`Mem_Read`/`Mem_Write` frente a `Transmit`/`Receive`](#mem_readmem_write-frente-a-transmitreceive)
  - [Registros del MPU6050 utilizados](#registros-del-mpu6050-utilizados)
  - [Código del Ejemplo](#código-del-ejemplo)
  - [Interpretación de los Errores](#interpretación-de-los-errores)
- [Acceso a Registros por Interrupción](#acceso-a-registros-por-interrupción)
  - [Interrupciones utilizadas](#interrupciones-utilizadas)
  - [Código con Interrupciones](#código-con-interrupciones)
  - [Reglas para la Lectura No Bloqueante](#reglas-para-la-lectura-no-bloqueante)
  - [Polling frente a Interrupciones](#polling-frente-a-interrupciones)
- [Cargar el Programa en la Placa](#cargar-el-programa-en-la-placa)
- [¿Por qué funciona así?](#por-qué-funciona-así)
- [Equivalencia con STM32 HAL](#equivalencia-con-stm32-hal)
- [Resultado Esperado](#resultado-esperado)
- [Consideraciones Importantes](#consideraciones-importantes)
- [Estructura del Directorio](#estructura-del-directorio)
- [Próximas Implementaciones](#próximas-implementaciones)
- [Referencias](#referencias)
- [Licencia](#licencia)

## Introducción
Este tutorial usa el bus **I2C (Inter-Integrated Circuit)** en la **WeAct MSPM0G3507 Core Board** para detectar dispositivos y leer los registros de un sensor, sin librerías específicas de cada dispositivo.

I2C es un bus síncrono de dos líneas, **SCL** (reloj) y **SDA** (datos), que permite conectar varios dispositivos a los mismos dos pines. El maestro (*controller* en la documentación de TI), en este caso el MSPM0, inicia todas las transferencias y elige con quién habla mediante una **dirección**.

Es la versión MSPM0 del [tutorial de I2C en STM32](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/I2C), con los mismos ejemplos:
- **Escáner del bus** (`I2C_Scanner`): detecta qué dispositivos están conectados y muestra sus direcciones por el puerto serie. Es el primer paso recomendado con cualquier módulo I2C nuevo.
- **Acceso a registros por *polling*** (`I2C_Mem_Polling`): lee `WHO_AM_I` de un MPU6050, escribe sus registros de configuración y lee todas las mediciones en una sola ráfaga.
- **Acceso a registros por interrupción** (`I2C_Mem_IT`): lee la misma ráfaga en segundo plano, sin detener el bucle principal.

La diferencia principal es que DriverLib **no tiene** equivalentes a `HAL_I2C_IsDeviceReady()`, `HAL_I2C_Mem_Read()` ni `HAL_I2C_Mem_Write()`: ofrece el acceso a los registros y a las FIFO, y la transferencia la construyes tú. Aquí se escribe **una sola función**, `I2C_Transfer()`, y las demás funciones bloqueantes se apoyan en ella.

>[!Tip]
>Este tutorial parte del [UART](/PerifericosBasicos/UART/README.md) y del `millis()` del [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md#contador-de-milisegundos-con-systick). Para el ejemplo por interrupción conviene haber hecho también el [GPIO_Interrupt](/PerifericosBasicos/GPIO_Interrupt/README.md).

## ¿Qué es el I2C y para qué sirve?
El **I2C** es una forma de conectar la placa con sensores, pantallas y memorias usando solo **dos cables**, por muchos dispositivos que haya. Se parece a una clase: todos escuchan, pero solo responde aquel a quien el profesor llama por su nombre. El profesor es el microcontrolador (el **maestro**) y el nombre es la **dirección**, un número propio de cada dispositivo.

La mayoría de los módulos para aficionados (acelerómetros, sensores de temperatura, relojes, pantallas OLED) usan I2C.

**Pasos generales para hablar con un dispositivo I2C**
1. En SysConfig, añade un módulo `I2C` como maestro y elige los pines SCL y SDA ([paso 2](#2-configurar-el-i2c)).
2. Conecta SCL, SDA, alimentación y GND, con resistencias *pull-up* si el módulo no las trae ([paso 7](#7-conexiones-físicas)). La mayoría de los módulos las traen. Para comprobarlo, mide con un multímetro la resistencia entre `VCC` y `SDA` con el módulo desconectado: entre 1 y 10 kΩ, las lleva.
3. Averigua la dirección del dispositivo con el [escáner](#escáner-del-bus-i2c).
4. Busca en su hoja de datos qué **registro** contiene lo que quieres y léelo con [`I2C_Mem_Read()`](#funciones-de-acceso-a-registros).

>[!Note]
>La función que mueve los datos, `I2C_Transfer()`, es larga porque DriverLib no trae una equivalente. **No hace falta entenderla para usarla**: cópiala tal cual, haz funcionar el escáner y vuelve a ella más adelante.

>[!Important]
>Los proyectos de este tutorial **todavía no están en el repositorio**. Aquí tienes el código completo y la configuración para crearlos tú, a partir del [paso 1](#1-crear-el-proyecto). Compila cada proyecto antes de grabarlo.

>[!Tip]
>Si algún término no te suena, búscalo en el [glosario](/PerifericosBasicos/README.md#glosario).

## Características Principales
- ✅ Configuración del módulo `I2C` de SysConfig como maestro a 100 kHz.
- ✅ Escáner de direcciones con el *quick command* del periférico: solo dirección y ACK, sin leer ni escribir datos.
- ✅ Lectura de registros con **START repetido** generado por hardware (`RD_ON_TXEMPTY`).
- ✅ Lectura de ráfagas más largas que la FIFO de 8 bytes.
- ✅ Lectura no bloqueante con interrupciones y *callbacks* al estilo de STM32 HAL.
- ✅ Tiempo máximo de espera en todas las transferencias y reinicio del periférico si el bus falla.
- ✅ Soluciones a las erratas `I2C_ERR_07`, `I2C_ERR_08` e `I2C_ERR_13` del MSPM0G3507.

## Componentes Requeridos
- [Code Composer Studio 12.8.1](https://www.ti.com/tool/CCSTUDIO) con TI Clang 3.2.2.LTS.
- [MSPM0 SDK 2.12.00.08](https://www.ti.com/tool/MSPM0-SDK) y [SysConfig 1.28.0](https://www.ti.com/tool/SYSCONFIG).
- Placa WeAct MSPM0G3507 Core Board V1.0 (MSPM0G3507SRHBR, VQFN-32).
- WCH-LinkE en modo DAP y [TI OpenOCD](https://www.ti.com/tool/download/CCSTUDIO-OPENOCD) 1.5.2 (igual que en el [Blink](/PerifericosBasicos/HelloWorld/README.md#cargar-el-programa-en-la-placa)).
- Una terminal serial en el PC (igual que en el [UART](/PerifericosBasicos/UART/README.md#6-terminal-serial)). Usa el mismo cable USB-C de la placa.
- **Al menos un dispositivo I2C de 3,3 V** (sensor, pantalla OLED, RTC…). `I2C_Mem_Polling` e `I2C_Mem_IT` necesitan un **MPU6050**.
- 2 resistencias de 4,7 kΩ, si el módulo no incluye *pull-ups*.
- Protoboard, cables y cable USB-C de datos (alimenta la placa y lleva los mensajes al PC).

# Conceptos Básicos

## Dirección de 7 bits
Las hojas de datos suelen dar la dirección en **7 bits** (por ejemplo, `0x68`). En el bus se envía un byte completo: los 7 bits de dirección seguidos del bit de lectura/escritura (R/W).

```
 bit:    7   6   5   4   3   2   1    0
       [      dirección (7 bits)    ][R/W]
```

>[!Warning]
>**Aquí la dirección va sin desplazar**, al revés que en la HAL de STM32. En STM32 escribes `0x68 << 1`; en MSPM0 escribes `0x68`, y el desplazamiento se hace al cargar el registro `MSA`. Si copias código de STM32 y dejas el `<< 1`, llamarás a otra dirección y solo recibirás NACK.

## ACK y NACK
Después de cada byte, el receptor confirma poniendo SDA en bajo durante un pulso de reloj (**ACK**). Si nadie responde, la línea se queda en alto (**NACK**). El escáner se basa en esto: envía cada dirección y observa si alguien contesta.

## Resistencias Pull-Up
Las salidas I2C son de drenador abierto: los dispositivos solo pueden llevar la línea a nivel bajo. El nivel alto lo ponen las **resistencias pull-up**, sin las cuales el bus no funciona.

- Un valor típico es **4,7 kΩ a 3,3 V**, una en SCL y otra en SDA.
- Muchos módulos comerciales ya las incluyen.
- SysConfig configura los pines **sin** resistencia interna (`DL_GPIO_RESISTOR_NONE`), así que tienen que ser externas.

>[!Caution]
>Las *pull-ups* van a **3,3 V, nunca a 5 V**. En el MSPM0G3507 solo `PA0` y `PA1` son tolerantes a 5 V, y este tutorial usa `PA15` y `PA16`. Si tu módulo se alimenta a 5 V, comprueba a qué tensión están conectadas sus *pull-ups* antes de conectarlo.

## Lectura y Escritura de un Registro en el Bus
Un sensor como el MPU6050 organiza sus datos en **registros** numerados. Para acceder a uno hay que indicar primero su número:

```
S = START (empieza)   Sr = START repetido   P = STOP (termina)   W/R = escritura/lectura

Escribir:       S [dirección+W] [registro] [dato] P
Leer:           S [dirección+W] [registro] Sr [dirección+R] [dato] P
Leer ráfaga:    S [dirección+W] [registro] Sr [dirección+R] [dato 0] [dato 1] ... [dato N] P
Escáner:        S [dirección+W] P
```

- **Leer requiere dos pasos**: escribir el número de registro y después leer su contenido.
- El **START repetido** cambia de escritura a lectura sin liberar el bus, es decir, sin terminar la conversación con un STOP.
- En una ráfaga, el MPU6050 **avanza solo al registro siguiente** después de cada byte.

>[!Note]
>No todos los dispositivos avanzan de registro automáticamente. En el LIS3DH, por ejemplo, hay que activar el bit 7 del número de registro (`reg | 0x80`). Consulta la hoja de datos.

# I2C en MSPM0

## Elección de los pines
El MSPM0G3507 tiene dos I2C, `I2C0` e `I2C1`. En el VQFN-32 de la WeAct, estos son los pines disponibles:

| Pines (SCL / SDA) | Periférico | ¿Sirve en esta placa? |
|---|---|---|
| **`PA15` / `PA16`** | `I2C1` | ✅ **Los de este tutorial**: no los usa ningún otro ejemplo |
| `PA1` / `PA0` | `I2C0` | ❌ `PA0` es el LED azul |
| `PA11` / `PA10` | `I2C0` o `I2C1` | ❌ Son los pines del UART que usamos para la terminal |
| `PA17` / `PA18` | `I2C1` | ❌ `PA18` es el botón y el pin de arranque del *bootloader* |
| `PA4` / `PA3` | `I2C1` | ⚠️ Son también los pines del cristal de 32 kHz (`LFXT`) |

## Velocidad del bus
La frecuencia de SCL sale del reloj del periférico y del campo `TPR` del registro `MTPR`. Un periodo de SCL dura siempre 10 pasos: 6 en bajo y 4 en alto.

$$f_{SCL} = \frac{f_{I2C}}{(1 + TPR) \times 10} \qquad\Rightarrow\qquad TPR = \frac{32\,000\,000}{100\,000 \times 10} - 1 = 31$$

SysConfig hace la cuenta y la muestra en `Selected TPR`. Para 400 kHz saldría `TPR = 7`.

## Las FIFO
El I2C tiene una FIFO de transmisión y otra de recepción, de **8 bytes** cada una. Esto tiene dos consecuencias:
- **Al escribir**, `I2C_Transfer()` carga todos los datos antes de empezar, así que admite como máximo 8 bytes: el número de registro y **7 de datos**. Es suficiente para configurar casi cualquier sensor.
- **Al leer** no hay ese límite: la FIFO se va vaciando mientras llegan los datos. La ráfaga de 14 bytes del MPU6050 no cabe entera, pero nunca se llena.

## Escribir y leer en una sola transferencia
El periférico tiene un modo pensado para leer registros, **`RD_ON_TXEMPTY`** (*Read On TX Empty*). Con ese bit activado, un solo arranque hace la secuencia completa: envía la dirección en escritura y lo que haya en la FIFO de TX (el número de registro), genera el START repetido, lee los bytes pedidos y termina con STOP.

Sin él habría que hacer dos transferencias y esperar entre ambas. Es la pieza que permite que `I2C_Mem_Read()` sea una sola operación, igual que `HAL_I2C_Mem_Read()`.

# Configuración del Proyecto en CCS

Los tres ejemplos usan **la misma configuración**. Tampoco cambia para el de interrupciones: se habilitan desde el código.

## 1. Crear el Proyecto
Sigue los pasos 1 a 4 del [Blink](/PerifericosBasicos/HelloWorld/README.md#configuración-del-proyecto-en-ccs) con estos nombres:

  | Elemento | Nombre original | Nombre nuevo |
  |---|---|---|
  | Proyecto | `empty_mspm0g3507_nortos_ticlang` | `I2C_Scanner` (o `I2C_Mem_Polling`, `I2C_Mem_IT`) |
  | Código fuente | `empty_mspm0g3507.c` | `main.c` |
  | Configuración | `empty_mspm0g3507.syscfg` | `I2C_Scanner.syscfg` (o el nombre del proyecto) |

  No te olvides de cambiar el encapsulado a **`VQFN-32(RHB)`** y de bajar la optimización a **`0`**.

  Copia también [`ANSII_Codes.h`](/PerifericosBasicos/UART/UART_SendData_Polling/ANSII_Codes.h) (los códigos de color para la terminal) en la carpeta del proyecto, junto a `main.c`.

  >[!Note]
  >CCS guarda el proyecto nuevo en su *workspace*, no en la carpeta del repositorio. Para grabarlo usa el comando `openocd` desde la carpeta del proyecto ([cómo encontrarla](/PerifericosBasicos/HelloWorld/README.md#1-importar-el-proyecto-base)): `flash.sh` solo ve los proyectos que están dentro de `PerifericosBasicos/`.

## 2. Configurar el I2C
  - En SysConfig, en la columna izquierda, busca `MSPM0 Driver Library` > `I2C` y haz clic en `ADD`.
  - En `Name` escribe **`I2C_0`**. SysConfig forma las macros con este nombre: `I2C_0_INST`, `I2C_0_INST_IRQHandler`…
  - Rellena los campos:

  | Campo | Valor | Por qué |
  |---|---|---|
  | `Enable Controller Mode` | ✅ | El MSPM0 es el maestro. Viene desmarcado |
  | `Enable Target Mode` | ⬜ | No actúa como esclavo |
  | `Clock Source` | `BUSCLK` | 32 MHz |
  | `Clock Source Divider` | `Divide By 1` | Sin dividir el reloj |
  | `Standard Bus Speed` | `Standard (100kHz)` | Lo admiten todos los dispositivos |
  | `Enable Controller Clock Stretching` | ✅ | Permite que el sensor frene el reloj si no está listo |
  | `Controller Interrupts` | Ninguna | `I2C_Mem_IT` las habilita desde el código |

  - Comprueba que `Actual Bus Speed (Hz)` dice `100000`.
  - En `PinMux`, elige los pines:

  | Campo | Valor |
  |---|---|
  | `I2C Peripheral` | `I2C1` |
  | `I2C Serial Data line (SDA)` | `PA16` (pin 20) |
  | `I2C Serial Clock line (SCL)` | `PA15` (pin 19) |

  >[!Note]
  >El nombre `I2C_0` es solo una etiqueta: el periférico es el `I2C1`. Por eso `I2C_0_INST` vale `I2C1`. Usa siempre la macro, y podrás cambiar de I2C o de pines sin tocar el código.

## 3. Configurar el UART
Igual que en el [paso 2 del UART](/PerifericosBasicos/UART/README.md#2-configurar-el-uart): un módulo **`UART_0`** a 115200 baudios, con `Enable FIFOs` marcado, `PA10` como TX y `PA11` como RX.

## 4. Configurar el SysTick
Igual que en el [paso 4 del ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md#4-configurar-el-systick): módulo `SYSTICK` con `Period (In MCLK Cycles)` = `32000` (1 ms), la interrupción habilitada y `Enable SysTick And Start Counting` marcado. Hace falta para `millis()`, con el que se mide el tiempo máximo de cada transferencia.

## 5. Configurar el LED
Un módulo `GPIO` llamado **`GPIO_LEDS`** con un pin llamado **`BLUE`**:

  | Campo | Valor | Por qué |
  |---|---|---|
  | `Direction` | `Output` | Es un LED |
  | `Initial Value` | `Set` | Es activo en bajo: arranca **apagado** |
  | `Assigned Port` | `PORTA` | |
  | `Assigned Pin` | `0` | `PA0` |

  Comprueba en el dibujo del chip que los pines 1 (`PA0`), 14 (`PA10`), 15 (`PA11`), 19 (`PA15`) y 20 (`PA16`) están en verde.

## 6. Generar el Código
Compila con `Ctrl + B`. En `Debug/syscfg/ti_msp_dl_config.h` aparecen las macros del I2C:

  ```C
  #define I2C_0_INST                  I2C1
  #define I2C_0_INST_IRQHandler       I2C1_IRQHandler
  #define I2C_0_INST_INT_IRQN         I2C1_INT_IRQn
  #define I2C_0_BUS_SPEED_HZ          100000
  #define GPIO_I2C_0_SDA_PIN          DL_GPIO_PIN_16
  #define GPIO_I2C_0_SCL_PIN          DL_GPIO_PIN_15
  ```

  Y en `ti_msp_dl_config.c`, la inicialización (comentarios añadidos):

  ```C
  SYSCONFIG_WEAK void SYSCFG_DL_I2C_0_init(void) {

      DL_I2C_setClockConfig(I2C_0_INST, (DL_I2C_ClockConfig *) &gI2C_0ClockConfig);   // BUSCLK / 1
      DL_I2C_setAnalogGlitchFilterPulseWidth(I2C_0_INST, DL_I2C_ANALOG_GLITCH_FILTER_WIDTH_50NS);
      DL_I2C_enableAnalogGlitchFilter(I2C_0_INST);            // Ignora picos de menos de 50 ns

      DL_I2C_resetControllerTransfer(I2C_0_INST);
      DL_I2C_setTimerPeriod(I2C_0_INST, 31);                  // TPR = 31 → 100 kHz
      DL_I2C_setControllerTXFIFOThreshold(I2C_0_INST, DL_I2C_TX_FIFO_LEVEL_EMPTY);
      DL_I2C_setControllerRXFIFOThreshold(I2C_0_INST, DL_I2C_RX_FIFO_LEVEL_BYTES_1);
      DL_I2C_enableControllerClockStretching(I2C_0_INST);

      DL_I2C_enableController(I2C_0_INST);
  }
  ```

  `TPR = 31` es el valor calculado a mano. En `SYSCFG_DL_GPIO_init()` verás además `DL_GPIO_enableHiZ()` para los dos pines: es lo que los convierte en drenador abierto.

## 7. Conexiones Físicas

  | WeAct MSPM0G3507 | Dispositivo I2C |
  |---|---|
  | `PA15` | `SCL` |
  | `PA16` | `SDA` |
  | `3V3` | `VCC` |
  | `GND` | `GND` |

  La terminal usa el propio **cable USB-C** de la placa: no hay que conectar nada más (ver el [UART](/PerifericosBasicos/UART/README.md#5-conexiones-físicas)).

  Si tu módulo no lleva resistencias *pull-up*, añade dos de 4,7 kΩ: una entre `SCL` y `3V3` y otra entre `SDA` y `3V3` (ver [Resistencias Pull-Up](#resistencias-pull-up)).

  En el MPU6050, conecta además `AD0` a `GND` para usar la dirección `0x68`, o a 3,3 V para usar `0x69`.

  >[!Note]
  >Para conectar varios dispositivos, únelos todos a las mismas líneas SCL, SDA y GND. Cada uno debe tener una dirección distinta.

# Funciones Auxiliares

Todo el código de esta sección se usa **sin cambios** en los tres ejemplos. Dentro de `main.c`, el orden es:

1. *Includes*, definiciones y tipos.
2. Definiciones propias del ejemplo.
3. Prototipos (los comunes y los del ejemplo).
4. `main()`.
5. Funciones auxiliares y, después, las funciones del ejemplo, en el orden en que aparecen aquí.

## Includes, definiciones y prototipos

```C
#include "ti_msp_dl_config.h"
#include "ANSII_Codes.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
```

```C
#define I2C_FIFO_SIZE      8U      /* Bytes que caben en cada FIFO del I2C */
#define I2C_MAX_LEN        4095U   /* MBLEN tiene 12 bits */
#define I2C_TIMEOUT_MS     100U    /* Espera máxima por transferencia */
#define I2C_SYNC_CYCLES    16U     /* Más de 3 ciclos del reloj del I2C (erratas I2C_ERR_08 y I2C_ERR_13) */

typedef enum
{
    I2C_OK,         /* Transferencia correcta */
    I2C_NACK,       /* Nadie respondió en esa dirección, o el dispositivo rechazó un byte */
    I2C_BUS_BUSY,   /* El bus no quedó libre: SDA o SCL retenida en bajo */
    I2C_TIMEOUT,    /* La transferencia empezó, pero no terminó a tiempo */
    I2C_BUS_ERROR,  /* Arbitraje perdido o datos incompletos */
    I2C_BAD_PARAM   /* Longitud no admitida */
} I2C_Status_t;
```

```C
uint32_t millis(void);
static void UART_Printf(const char *fmt, ...);
static I2C_Status_t I2C_Transfer(I2C_Regs *i2c, uint8_t addr, const uint8_t *tx, uint16_t txLen,
                                 uint8_t *rx, uint16_t rxLen);
static void I2C_Restart(void);
```

`I2C_Status_t` hace el papel de `HAL_StatusTypeDef`, pero separa el NACK de los fallos del bus. En STM32 había que consultar `HAL_I2C_GetError()` para distinguirlos.

## Tiempo y mensajes: `millis()` y `UART_Printf()`
`millis()` es el del [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md#implementación-de-millis):

```C
static volatile uint32_t g_msTicks = 0;   /* Milisegundos desde el arranque */

void SysTick_Handler(void)
{
    g_msTicks++;
}

uint32_t millis(void)
{
    return g_msTicks;
}
```

`UART_Transmit()` es la del [tutorial de UART](/PerifericosBasicos/UART/README.md#funciones-auxiliares-uart_transmit-y-uart_receive). `UART_Printf()` le añade el formato de `printf()`:

```C
static void UART_Transmit(UART_Regs *uart, const uint8_t *data, uint16_t size)
{
    if (size == 0) return;

    DL_UART_Main_clearInterruptStatus(uart, DL_UART_MAIN_INTERRUPT_EOT_DONE);
    for (uint16_t i = 0; i < size; i++)
    {
        while (DL_UART_Main_isTXFIFOFull(uart));
        DL_UART_Main_transmitData(uart, data[i]);
    }
    while (!DL_UART_Main_getRawInterruptStatus(uart, DL_UART_MAIN_INTERRUPT_EOT_DONE));
}

/* Igual que printf(), pero por UART_0. No llamar desde una ISR: el buffer es compartido. */
static void UART_Printf(const char *fmt, ...)
{
    static char buffer[160];
    va_list args;

    va_start(args, fmt);
    int len = vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);

    if (len < 0) return;
    if (len >= (int)sizeof(buffer)) len = sizeof(buffer) - 1;   /* El texto se recortó */
    UART_Transmit(UART_0_INST, (const uint8_t *)buffer, (uint16_t)len);
}
```

## Preparar e iniciar una transferencia
Antes de empezar hay que comprobar que nadie está usando el bus. `MSR.BUSBSY` indica si hay una transferencia en curso, y el registro `MBMON` da el nivel real de los dos pines:

```C
/* Espera a que el bus quede libre: sin transferencias y con las dos líneas en alto */
static bool I2C_WaitBusFree(I2C_Regs *i2c)
{
    uint32_t start = millis();

    while ((DL_I2C_getControllerStatus(i2c) & DL_I2C_CONTROLLER_STATUS_BUSY_BUS) ||
           (DL_I2C_getSCLStatus(i2c) == DL_I2C_CONTROLLER_SCL_LOW) ||
           (DL_I2C_getSDAStatus(i2c) == DL_I2C_CONTROLLER_SDA_LOW))
    {
        if ((millis() - start) > I2C_TIMEOUT_MS) return false;
    }
    return true;
}
```

`I2C_Start()` prepara las FIFO y escribe los dos registros que lanzan la transferencia:

```C
/* Prepara las FIFO e inicia la transferencia. No espera a que termine. */
static void I2C_Start(I2C_Regs *i2c, uint8_t addr, const uint8_t *tx, uint16_t txLen, uint16_t rxLen)
{
    /* Una transferencia fallida puede dejar bytes en las FIFO */
    DL_I2C_flushControllerTXFIFO(i2c);
    DL_I2C_flushControllerRXFIFO(i2c);
    DL_I2C_fillControllerTXFIFO(i2c, tx, txLen);

    bool     read = (rxLen > 0);
    uint32_t mctr = I2C_MCTR_BURSTRUN_ENABLE | I2C_MCTR_START_ENABLE | I2C_MCTR_STOP_ENABLE;

    /* Escribir y después leer: el hardware envía la FIFO de TX, genera el START
     * repetido y lee rxLen bytes, todo en una sola transferencia */
    if (read && (txLen > 0)) mctr |= I2C_MCTR_RD_ON_TXEMPTY_ENABLE;

    /* Dirección de 7 bits + bit R/W. El desplazamiento se hace aquí, no al llamar */
    i2c->MASTER.MSA = ((uint32_t)addr << I2C_MSA_SADDR_OFS) |
                      (read ? DL_I2C_CONTROLLER_DIRECTION_RX : DL_I2C_CONTROLLER_DIRECTION_TX);

    /* Todo MCTR en una sola escritura (errata I2C_ERR_07). La transferencia empieza aquí */
    i2c->MASTER.MCTR = mctr | ((uint32_t)(read ? rxLen : txLen) << I2C_MCTR_MBLEN_OFS);
}
```

| Registro | Campo | Qué indica |
|---|---|---|
| `MSA` | `SADDR`, `DIR` | Dirección de 7 bits y sentido (escribir o leer) |
| `MCTR` | `MBLEN` | Cuántos bytes de datos |
| `MCTR` | `START`, `STOP` | Generar el START al principio y el STOP al final |
| `MCTR` | `RD_ON_TXEMPTY` | Enviar antes la FIFO de TX y seguir con un START repetido |
| `MCTR` | `BURSTRUN` | Empezar |

>[!Note]
>DriverLib tiene `DL_I2C_startControllerTransfer()`, que hace casi lo mismo, y `DL_I2C_enableControllerReadOnTXEmpty()` para el bit `RD_ON_TXEMPTY`. Aquí se escribe `MCTR` directamente porque la errata `I2C_ERR_07` pide que todos sus bits se escriban **de una sola vez**: dos escrituras seguidas pueden hacer que el START no se genere.

## `I2C_Transfer()`: la función que lo hace todo

```C
/**
 * @brief Escribe txLen bytes y después lee rxLen bytes. Cualquiera de los dos puede ser 0.
 *        Regresa cuando la transferencia termina, falla o se agota I2C_TIMEOUT_MS.
 */
static I2C_Status_t I2C_Transfer(I2C_Regs *i2c, uint8_t addr, const uint8_t *tx, uint16_t txLen,
                                 uint8_t *rx, uint16_t rxLen)
{
    uint16_t n = 0;

    if ((txLen > I2C_FIFO_SIZE) || (rxLen > I2C_MAX_LEN)) return I2C_BAD_PARAM;
    if (!I2C_WaitBusFree(i2c)) return I2C_BUS_BUSY;

    uint32_t start = millis();
    I2C_Start(i2c, addr, tx, txLen, rxLen);
    delay_cycles(I2C_SYNC_CYCLES);   /* I2C_ERR_13: BUSY tarda 3 ciclos en activarse */

    while (DL_I2C_getControllerStatus(i2c) & DL_I2C_CONTROLLER_STATUS_BUSY)
    {
        /* Se vacía la FIFO sobre la marcha: solo caben 8 bytes */
        if ((n < rxLen) && !DL_I2C_isControllerRXFIFOEmpty(i2c))
        {
            rx[n++] = DL_I2C_receiveControllerData(i2c);
        }
        if ((millis() - start) > I2C_TIMEOUT_MS) return I2C_TIMEOUT;
    }

    uint32_t status = DL_I2C_getControllerStatus(i2c);
    if (status & DL_I2C_CONTROLLER_STATUS_ARBITRATION_LOST) return I2C_BUS_ERROR;
    if (status & DL_I2C_CONTROLLER_STATUS_ERROR)            return I2C_NACK;

    delay_cycles(I2C_SYNC_CYCLES);   /* I2C_ERR_08: el último byte tarda en llegar a la FIFO */
    while ((n < rxLen) && !DL_I2C_isControllerRXFIFOEmpty(i2c))
    {
        rx[n++] = DL_I2C_receiveControllerData(i2c);
    }
    return (n == rxLen) ? I2C_OK : I2C_BUS_ERROR;
}
```

Qué hace depende de las dos longitudes:

| `txLen` | `rxLen` | Resultado en el bus | La usa |
|---|---|---|---|
| 0 | 0 | Solo la dirección (*quick command*) | `I2C_IsDeviceReady()` |
| n | 0 | Escribe n bytes | `I2C_Transmit()`, `I2C_Mem_Write()` |
| 0 | n | Lee n bytes | `I2C_Receive()` |
| n | m | Escribe n, START repetido y lee m | `I2C_Mem_Read()` |

>[!Important]
>Los dos `delay_cycles()` **no son opcionales**, son la solución a dos erratas del chip:
>- **`I2C_ERR_13`**: `BUSY` tarda unos 3 ciclos del reloj del I2C en activarse. Si lo lees antes, parece que la transferencia ya terminó. Suele aparecer al subir la optimización del compilador.
>- **`I2C_ERR_08`**: al terminar la recepción, el último byte puede no estar todavía en la FIFO. Hay que esperar 2 ciclos.
>
>Con `BUSCLK` sin dividir, un ciclo del I2C es un ciclo de CPU y los 16 de `I2C_SYNC_CYCLES` sobran. Si divides el reloj del I2C, multiplica por el divisor: con `Divide by 8` harían falta al menos 24.

## Reiniciar el periférico
Si el bus falla, `BUSBSY` puede quedarse activo aunque el cableado ya esté bien. `I2C_Restart()` reinicia el I2C y repite su inicialización:

```C
/* Reinicia el I2C y lo deja como al arrancar. Sirve para limpiar un BUSBSY que no se apaga */
static void I2C_Restart(void)
{
    DL_I2C_reset(I2C_0_INST);
    DL_I2C_enablePower(I2C_0_INST);
    delay_cycles(POWER_STARTUP_DELAY);
    SYSCFG_DL_I2C_0_init();
}
```

No hace falta configurar los pines de nuevo: el IOMUX no se reinicia con el I2C.

# Escáner del Bus I2C

El proyecto `I2C_Scanner` prueba cada 5 segundos las direcciones `0x08` a `0x77` y muestra cuáles responden. Los rangos `0x00`-`0x07` y `0x78`-`0x7F` están reservados por el estándar y no se prueban.

## Código del Escáner

**Definiciones y prototipos**

```C
#define I2C_ADDR_MIN       0x08U   /* 0x00-0x07 y 0x78-0x7F están reservadas por el estándar */
#define I2C_ADDR_MAX       0x77U
#define SCAN_PERIOD_MS     5000U   /* Pausa entre escaneos */
#define DELAY_MS(ms)       delay_cycles((CPUCLK_FREQ / 1000) * (ms))
```

```C
static I2C_Status_t I2C_IsDeviceReady(I2C_Regs *i2c, uint8_t addr);
static int I2C_Scan(I2C_Regs *i2c);
static void I2C_BusFault(I2C_Regs *i2c, I2C_Status_t status);
```

**Bucle principal**

```C
int main(void)
{
    SYSCFG_DL_init();   /* Reloj, GPIO, UART, I2C y SysTick */

    while (1)
    {
        UART_Printf(CLEAR_SCREEN CURSOR_HOME COLOR_BOLD COLOR_CYAN
            "=== Escaner I2C1 (PA15 SCL, PA16 SDA) ===" COLOR_RESET "\r\n\r\n");

        int found = I2C_Scan(I2C_0_INST);

        /* LED encendido (nivel bajo) si respondió al menos un dispositivo */
        if (found > 0) DL_GPIO_clearPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
        else           DL_GPIO_setPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);

        DELAY_MS(SCAN_PERIOD_MS);
    }
}
```

**Probar una dirección**

Es el equivalente a `HAL_I2C_IsDeviceReady()`. Una transferencia de longitud 0 envía la dirección, recoge el ACK y termina con STOP:

```C
/* Solo envía la dirección y comprueba el ACK (quick command) */
static I2C_Status_t I2C_IsDeviceReady(I2C_Regs *i2c, uint8_t addr)
{
    return I2C_Transfer(i2c, addr, NULL, 0, NULL, 0);
}
```

**Escaneo del bus**

```C
/* Devuelve cuántos dispositivos respondieron, o -1 si el bus falló */
static int I2C_Scan(I2C_Regs *i2c)
{
    uint8_t found[I2C_ADDR_MAX - I2C_ADDR_MIN + 1U];
    int count = 0;

    UART_Printf("     0  1  2  3  4  5  6  7  8  9  A  B  C  D  E  F");

    for (uint8_t addr = 0x00; addr <= 0x7F; addr++)
    {
        if ((addr % 16U) == 0U) UART_Printf("\r\n%02X: ", addr);

        if ((addr < I2C_ADDR_MIN) || (addr > I2C_ADDR_MAX))
        {
            UART_Printf("   ");   /* Dirección reservada: no se prueba */
            continue;
        }

        I2C_Status_t status = I2C_IsDeviceReady(i2c, addr);

        if (status == I2C_OK)
        {
            UART_Printf(COLOR_GREEN "%02X " COLOR_RESET, addr);
            found[count++] = addr;
        }
        else if (status == I2C_NACK)
        {
            UART_Printf("-- ");   /* Sin ACK: no hay nadie en esta dirección */
        }
        else
        {
            I2C_BusFault(i2c, status);   /* El problema es del bus, no de la dirección */
            return -1;
        }
    }

    UART_Printf("\r\n\r\n");

    if (count == 0)
    {
        UART_Printf(COLOR_YELLOW "No se encontraron dispositivos. Revisa alimentacion, GND y SCL/SDA."
            COLOR_RESET "\r\n");
        return 0;
    }

    UART_Printf("Dispositivos encontrados: %d\r\n", count);
    for (int i = 0; i < count; i++)
    {
        UART_Printf("  " COLOR_GREEN "0x%02X" COLOR_RESET "\r\n", found[i]);
    }
    return count;
}
```

**Tratamiento de fallos del bus**

```C
static void I2C_BusFault(I2C_Regs *i2c, I2C_Status_t status)
{
    UART_Printf("\r\n\r\n" COLOR_RED "ERROR: bus I2C no disponible (estado %d)." COLOR_RESET "\r\n", status);

    /* MBMON da el nivel real de los pines, sea cual sea el I2C */
    UART_Printf("SCL=%d, SDA=%d (en reposo ambas deben valer 1)\r\n",
        DL_I2C_getSCLStatus(i2c) == DL_I2C_CONTROLLER_SCL_HIGH,
        DL_I2C_getSDAStatus(i2c) == DL_I2C_CONTROLLER_SDA_HIGH);
    UART_Printf("Revisa pull-ups, cableado y cortocircuitos.\r\n");

    I2C_Restart();   /* Para que el siguiente escaneo empiece limpio */
}
```

## Explicación del Funcionamiento
1. `I2C_Scan()` recorre las 128 direcciones posibles y omite las reservadas.
2. Por cada dirección llama a `I2C_IsDeviceReady()`. Si hay ACK, la muestra en verde y la guarda en `found`; si no, imprime `--`.
3. Al terminar, muestra la lista de direcciones encontradas. Son las que se usan tal cual en el código.
4. El LED azul se enciende si respondió al menos un dispositivo.
5. Cualquier otro resultado es un problema del bus: el escaneo se detiene e `I2C_BusFault()` muestra el nivel de las dos líneas y reinicia el periférico. Una vez corregido el cableado, el siguiente escaneo puede funcionar sin resetear la placa.

Con una pantalla SSD1306 (`0x3C`) y un MPU6050 (`0x68`) conectados, la terminal mostraría:

```
=== Escaner I2C1 (PA15 SCL, PA16 SDA) ===

     0  1  2  3  4  5  6  7  8  9  A  B  C  D  E  F
00:                         -- -- -- -- -- -- -- --
10: -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- --
20: -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- --
30: -- -- -- -- -- -- -- -- -- -- -- -- 3C -- -- --
40: -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- --
50: -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- --
60: -- -- -- -- -- -- -- -- 68 -- -- -- -- -- -- --
70: -- -- -- -- -- -- -- --

Dispositivos encontrados: 2
  0x3C
  0x68
```

## Direcciones de Dispositivos Comunes

| Dispositivo | Dirección (7 bits) |
|---|---|
| LIS3DH | `0x18` / `0x19` |
| PN7160 | `0x28` a `0x2B` |
| AHT10 | `0x38` |
| SSD1306 | `0x3C` / `0x3D` |
| Si7021 | `0x40` |
| PCA9685 | `0x40` a `0x7F`, según `A0`-`A5`. Por defecto responde además en `0x70` (All Call) |
| DS3231 | `0x68` (muchos módulos añaden una EEPROM, normalmente en `0x57`) |
| MPU6050 | `0x68` / `0x69` |
| BMP280, BME688 | `0x76` / `0x77` |

>[!Warning]
>Dos dispositivos con la misma dirección no pueden compartir el bus. Por ejemplo, para usar un MPU6050 junto a un DS3231, conecta `AD0` del MPU6050 a 3,3 V para que pase a `0x69`.

# Acceso a Registros por Polling

El proyecto `I2C_Mem_Polling` realiza tres operaciones que son la base de casi cualquier *driver* I2C:
1. **Leer un registro**: `WHO_AM_I`, para comprobar que el dispositivo es el esperado.
2. **Escribir un registro**: `PWR_MGMT_1`, para sacar al sensor del modo *sleep*.
3. **Leer una ráfaga**: 14 bytes seguidos con aceleración, temperatura y velocidad angular.

## Funciones de acceso a registros
Las cuatro son llamadas a `I2C_Transfer()`:

```C
static I2C_Status_t I2C_Transmit(I2C_Regs *i2c, uint8_t addr, const uint8_t *data, uint16_t size)
{
    return I2C_Transfer(i2c, addr, data, size, NULL, 0);
}

static I2C_Status_t I2C_Receive(I2C_Regs *i2c, uint8_t addr, uint8_t *data, uint16_t size)
{
    return I2C_Transfer(i2c, addr, NULL, 0, data, size);
}

static I2C_Status_t I2C_Mem_Read(I2C_Regs *i2c, uint8_t addr, uint8_t reg, uint8_t *data, uint16_t size)
{
    return I2C_Transfer(i2c, addr, &reg, 1, data, size);
}

/* Máximo 7 bytes de datos: el número de registro ocupa el octavo hueco de la FIFO */
static I2C_Status_t I2C_Mem_Write(I2C_Regs *i2c, uint8_t addr, uint8_t reg, const uint8_t *data, uint16_t size)
{
    uint8_t buf[I2C_FIFO_SIZE];

    if (size >= I2C_FIFO_SIZE) return I2C_BAD_PARAM;

    buf[0] = reg;
    for (uint16_t i = 0; i < size; i++) buf[i + 1] = data[i];
    return I2C_Transfer(i2c, addr, buf, size + 1, NULL, 0);
}
```

| Parámetro | Descripción |
|---|---|
| `i2c` | I2C a usar (`I2C_0_INST`), equivalente al `&hi2c1` de la HAL |
| `addr` | Dirección de 7 bits, **sin desplazar** |
| `reg` | Número del registro (8 bits) |
| `data` | Buffer donde se guardan los datos leídos, o con los datos a escribir |
| `size` | Cantidad de bytes de datos, sin contar el número de registro |

>[!Note]
>`I2C_Mem_Read()` e `I2C_Mem_Write()` equivalen a las de la HAL con `I2C_MEMADD_SIZE_8BIT`. Algunas memorias EEPROM, como la AT24C32, usan números de registro de 16 bits: para ellas, envía los dos bytes (primero el alto) con `I2C_Transfer(i2c, addr, reg16, 2, data, size)`.

## `Mem_Read`/`Mem_Write` frente a `Transmit`/`Receive`

| Característica | `Mem_Read` / `Mem_Write` | `Transmit` / `Receive` |
|---|---|---|
| Número de registro | Es un parámetro | Primer byte del buffer |
| Llamadas para leer | Una | Dos |
| Entre escribir el registro y leerlo | START repetido: el bus no se libera | STOP y un nuevo START: el bus queda libre un instante |
| Recomendado para | Dispositivos con registros o memoria | Dispositivos con comandos o tramas propias (AHT10, Si7021) |

El MPU6050 conserva el registro seleccionado después de un STOP y funciona con las dos formas, pero algunos dispositivos exigen el START repetido.

>[!Warning]
>Nunca escribas un registro con dos llamadas a `I2C_Transmit()`, una para el número y otra para el valor. Cada llamada es una transferencia nueva, así que el sensor interpretaría el valor como otro número de registro.

## Registros del MPU6050 utilizados

| Registro | Dirección | Uso en el ejemplo |
|---|---|---|
| `GYRO_CONFIG` | `0x1B` | `0x00`: rango de ±250 dps (131 LSB/dps: una lectura de 131 es 1 grado por segundo) |
| `ACCEL_CONFIG` | `0x1C` | `0x00`: rango de ±2 g (16384 LSB/g: una lectura de 16384 es 1 g, la gravedad terrestre) |
| `ACCEL_XOUT_H` | `0x3B` | Primer registro de la ráfaga |
| `PWR_MGMT_1` | `0x6B` | Bit 6 (`SLEEP`): vale 1 al alimentar el sensor |
| `WHO_AM_I` | `0x75` | Identificación: `0x68` |

Las mediciones ocupan 14 registros consecutivos, de `0x3B` a `0x48`. Cada valor usa 2 bytes con signo, primero el alto:

| Bytes de la ráfaga | Contenido | Conversión |
|---|---|---|
| 0-5 | Aceleración X, Y, Z | `RAW / 16384` → g |
| 6-7 | Temperatura | `RAW / 340 + 36.53` → °C |
| 8-13 | Velocidad angular X, Y, Z | `RAW / 131` → dps |

## Código del Ejemplo

**Definiciones y prototipos**

```C
#define MPU6050_ADDRESS     0x68U       /* AD0 a GND. Con AD0 a 3,3 V: 0x69 */
#define MPU6050_ID          0x68U       /* Valor esperado en WHO_AM_I */

#define GYRO_CONFIG_REG     0x1BU
#define ACCEL_XOUT_H_REG    0x3BU       /* Primer registro de la ráfaga */
#define PWR_MGMT_1_REG      0x6BU
#define PWR_MGMT_1_SLEEP    (1U << 6)   /* Bit SLEEP de PWR_MGMT_1 */
#define WHO_AM_I_REG        0x75U

#define BURST_LEN           14U         /* Acelerómetro (6) + temperatura (2) + giroscopio (6) */
#define SAMPLE_PERIOD_MS    500U        /* Pausa entre lecturas */
#define DELAY_MS(ms)        delay_cycles((CPUCLK_FREQ / 1000) * (ms))
```

```C
static I2C_Status_t I2C_Transmit(I2C_Regs *i2c, uint8_t addr, const uint8_t *data, uint16_t size);
static I2C_Status_t I2C_Receive(I2C_Regs *i2c, uint8_t addr, uint8_t *data, uint16_t size);
static I2C_Status_t I2C_Mem_Read(I2C_Regs *i2c, uint8_t addr, uint8_t reg, uint8_t *data, uint16_t size);
static I2C_Status_t I2C_Mem_Write(I2C_Regs *i2c, uint8_t addr, uint8_t reg, const uint8_t *data, uint16_t size);

static bool MPU_ReadID(I2C_Status_t *status);
static bool MPU_Configure(I2C_Status_t *status);
static void MPU_PrintBurst(const uint8_t *d);
static void I2C_ReportError(I2C_Status_t status);
```

**Bucle principal**

```C
int main(void)
{
    uint8_t burst[BURST_LEN];
    bool    ready = false;   /* true cuando el sensor está identificado y configurado */

    SYSCFG_DL_init();

    UART_Printf(CLEAR_SCREEN CURSOR_HOME COLOR_BOLD COLOR_CYAN
        "=== MPU6050 por registros (I2C1, polling) ===" COLOR_RESET "\r\n\r\n");

    while (1)
    {
        I2C_Status_t status = I2C_OK;

        if (!ready) ready = MPU_ReadID(&status) && MPU_Configure(&status);

        if (ready)
        {
            status = I2C_Mem_Read(I2C_0_INST, MPU6050_ADDRESS, ACCEL_XOUT_H_REG, burst, BURST_LEN);
            if (status == I2C_OK) MPU_PrintBurst(burst);
            else                  ready = false;   /* El sensor pudo perder la alimentación */
        }

        if (!ready) I2C_ReportError(status);

        /* LED encendido (nivel bajo) mientras las lecturas sean correctas */
        if (ready) DL_GPIO_clearPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
        else       DL_GPIO_setPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);

        DELAY_MS(SAMPLE_PERIOD_MS);
    }
}
```

Después de cualquier fallo se vuelve a identificar y configurar el sensor: si perdió la alimentación, habrá regresado al modo *sleep*.

**1. Leer `WHO_AM_I`**

Se lee dos veces, una con cada forma, para comprobar que el resultado es el mismo:

```C
/* Devuelve true si el dispositivo es un MPU6050. En *status queda el resultado del bus */
static bool MPU_ReadID(I2C_Status_t *status)
{
    uint8_t reg = WHO_AM_I_REG;
    uint8_t id  = 0;

    /* Forma 1: una sola transferencia, con START repetido */
    *status = I2C_Mem_Read(I2C_0_INST, MPU6050_ADDRESS, WHO_AM_I_REG, &id, 1);
    if (*status != I2C_OK) return false;
    UART_Printf("WHO_AM_I (Mem_Read):         0x%02X\r\n", id);

    /* Forma 2: los mismos dos pasos, en dos transferencias con su propio STOP */
    id = 0;
    *status = I2C_Transmit(I2C_0_INST, MPU6050_ADDRESS, &reg, 1);
    if (*status != I2C_OK) return false;
    *status = I2C_Receive(I2C_0_INST, MPU6050_ADDRESS, &id, 1);
    if (*status != I2C_OK) return false;
    UART_Printf("WHO_AM_I (Transmit/Receive): 0x%02X\r\n", id);

    if (id != MPU6050_ID)
    {
        UART_Printf(COLOR_RED "ERROR: el dispositivo no se identifica como MPU6050." COLOR_RESET "\r\n");
        return false;
    }
    return true;
}
```

**2. Escribir registros**

```C
static bool MPU_Configure(I2C_Status_t *status)
{
    uint8_t before, value;

    /* Leer, modificar y escribir: solo cambia el bit SLEEP */
    *status = I2C_Mem_Read(I2C_0_INST, MPU6050_ADDRESS, PWR_MGMT_1_REG, &before, 1);
    if (*status != I2C_OK) return false;

    value = (uint8_t)(before & ~PWR_MGMT_1_SLEEP);
    *status = I2C_Mem_Write(I2C_0_INST, MPU6050_ADDRESS, PWR_MGMT_1_REG, &value, 1);
    if (*status != I2C_OK) return false;

    /* Releer para comprobar que el sensor aceptó el cambio */
    *status = I2C_Mem_Read(I2C_0_INST, MPU6050_ADDRESS, PWR_MGMT_1_REG, &value, 1);
    if (*status != I2C_OK) return false;
    UART_Printf("PWR_MGMT_1: 0x%02X -> 0x%02X\r\n", before, value);

    if (value & PWR_MGMT_1_SLEEP)
    {
        UART_Printf(COLOR_RED "ERROR: el sensor sigue en modo sleep." COLOR_RESET "\r\n");
        return false;
    }

    /* GYRO_CONFIG (0x1B) y ACCEL_CONFIG (0x1C) son consecutivos: ±250 dps y ±2 g */
    uint8_t ranges[] = { 0x00, 0x00 };
    *status = I2C_Mem_Write(I2C_0_INST, MPU6050_ADDRESS, GYRO_CONFIG_REG, ranges, sizeof(ranges));
    if (*status != I2C_OK) return false;

    DELAY_MS(50);   /* Arranque del giroscopio al salir de sleep (30 ms típico) */
    return true;
}
```

`PWR_MGMT_1` se lee antes de escribirlo para **no alterar los demás bits**.

**3. Mostrar la ráfaga**

```C
/* El MPU6050 envía primero el byte alto de cada valor */
static int16_t ToInt16(const uint8_t *p)
{
    return (int16_t)((p[0] << 8) | p[1]);
}

static void MPU_PrintBurst(const uint8_t *d)
{
    /* ±2 g: 16384 LSB/g. Se multiplica por 1000 para mostrar mg sin usar float */
    UART_Printf("Accel [mg] X=%5d Y=%5d Z=%5d | ",
        ToInt16(&d[0]) * 1000 / 16384,
        ToInt16(&d[2]) * 1000 / 16384,
        ToInt16(&d[4]) * 1000 / 16384);

    /* ±250 dps: 131 LSB/dps */
    UART_Printf("Gyro [mdps] X=%7d Y=%7d Z=%7d | ",
        ToInt16(&d[8])  * 1000 / 131,
        ToInt16(&d[10]) * 1000 / 131,
        ToInt16(&d[12]) * 1000 / 131);

    /* Temp = RAW / 340 + 36.53, en centésimas de grado */
    int temp = ToInt16(&d[6]) * 100 / 340 + 3653;
    UART_Printf("Temp %s%d.%02d C\r\n", (temp < 0) ? "-" : "", abs(temp) / 100, abs(temp) % 100);
}
```

Las mediciones se leen juntas, y no con tres lecturas separadas, por dos motivos:
- **Coherencia**: todos los valores pertenecen al mismo instante de muestreo.
- **Velocidad**: 17 bytes en el bus (unos 1,6 ms a 100 kHz) frente a los 23 de tres lecturas separadas.

**Tratamiento de errores**

```C
static void I2C_ReportError(I2C_Status_t status)
{
    if (status == I2C_OK) return;   /* El bus funcionó: el motivo ya se mostró (ID o modo sleep) */

    if (status == I2C_NACK)
    {
        UART_Printf(COLOR_RED "ERROR: el MPU6050 no responde (NACK)." COLOR_RESET "\r\n");
        return;
    }

    UART_Printf(COLOR_RED "ERROR: fallo del bus I2C (estado %d)." COLOR_RESET "\r\n", status);
    I2C_Restart();   /* Para que el siguiente intento empiece limpio */
}
```

## Interpretación de los Errores

| Valor | `I2C_Status_t` | Significado | Qué hace el ejemplo |
|---|---|---|---|
| 0 | `I2C_OK` | Transferencia correcta | — |
| 1 | `I2C_NACK` | Nadie respondió, o el dispositivo rechazó un byte | Reintenta |
| 2 | `I2C_BUS_BUSY` | SDA o SCL llevan más de 100 ms en bajo | Reinicia el I2C |
| 3 | `I2C_TIMEOUT` | La transferencia empezó pero no terminó en 100 ms | Reinicia el I2C |
| 4 | `I2C_BUS_ERROR` | Arbitraje perdido (otro nivel en SDA del esperado) o faltan bytes | Reinicia el I2C |
| 5 | `I2C_BAD_PARAM` | Longitud mayor de la admitida: es un error del código | Corrige la llamada |

# Acceso a Registros por Interrupción

El proyecto `I2C_Mem_IT` lee la misma ráfaga de 14 bytes, pero sin esperar a que termine. `I2C_Mem_Read_IT()` **inicia** la lectura y regresa; la ISR recoge los bytes y avisa con un *callback* al terminar.

La identificación y la configuración del sensor siguen siendo bloqueantes: se ejecutan una vez al arrancar, o tras un fallo, y no afectan al funcionamiento normal.

## Interrupciones utilizadas

| Interrupción | Cuándo ocurre | Qué hace la ISR |
|---|---|---|
| `RXFIFO_TRIGGER` | Hay al menos 1 byte en la FIFO de RX | Lo pasa al buffer |
| `RX_DONE` | Se recibió el último byte | Vacía la FIFO y llama a `I2C_MemRxCpltCallback()` |
| `NACK` | Nadie respondió | Llama a `I2C_ErrorCallback()` |
| `ARBITRATION_LOST` | Otro nivel en SDA del esperado | Llama a `I2C_ErrorCallback()` |

>[!Important]
>Estas interrupciones **no se marcan en SysConfig**: `I2C_Mem_Read_IT()` las habilita al empezar y la ISR las deshabilita al terminar. Si estuvieran siempre activas, la ISR se llevaría los bytes de la FIFO durante las lecturas bloqueantes de `MPU_ReadID()`, e `I2C_Transfer()` devolvería `I2C_BUS_ERROR`.

## Código con Interrupciones

Se reutilizan **sin cambios** las [funciones auxiliares](#funciones-auxiliares), las [funciones de acceso a registros](#funciones-de-acceso-a-registros) y, del [ejemplo por *polling*](#código-del-ejemplo), las definiciones, los prototipos y todas las funciones `MPU_*`, `ToInt16()` e `I2C_ReportError()`. Cambian `main()` y lo siguiente.

**Estado de la transferencia** (después de las definiciones)

```C
typedef enum
{
    XFER_IDLE,    /* Sin transferencia en curso */
    XFER_BUSY,    /* La ISR está recibiendo en segundo plano */
    XFER_DONE,    /* Ráfaga completa: hay datos nuevos */
    XFER_ERROR    /* La transferencia falló */
} XferState_t;
```

```C
static volatile XferState_t xfer = XFER_IDLE;   /* La modifican los callbacks */
static uint8_t burst[BURST_LEN];                /* La ISR escribe aquí */

/* Recepción en curso: la prepara I2C_Mem_Read_IT() y la completa la ISR */
static uint8_t          *g_rxData;
static uint16_t          g_rxLen;
static volatile uint16_t g_rxCount;
```

**Prototipos** (se añaden a los del ejemplo por *polling*)

```C
static I2C_Status_t I2C_Mem_Read_IT(I2C_Regs *i2c, uint8_t addr, uint8_t reg, uint8_t *data, uint16_t size);
void I2C_MemRxCpltCallback(I2C_Regs *i2c);
void I2C_ErrorCallback(I2C_Regs *i2c);
```

**Bucle principal**

```C
int main(void)
{
    bool     ready  = false;   /* true cuando el sensor está identificado y configurado */
    uint32_t tStart = 0;       /* Instante en que se inició la última lectura */
    uint32_t loops  = 0;       /* Vueltas del bucle durante la transferencia */

    SYSCFG_DL_init();
    NVIC_EnableIRQ(I2C_0_INST_INT_IRQN);

    UART_Printf(CLEAR_SCREEN CURSOR_HOME COLOR_BOLD COLOR_CYAN
        "=== MPU6050 por registros (I2C1, interrupciones) ===" COLOR_RESET "\r\n\r\n");

    while (1)
    {
        I2C_Status_t status = I2C_OK;
        bool         failed = false;

        if (!ready)
        {
            /* Se ejecuta una vez al arrancar y después de cada fallo: puede ser bloqueante */
            ready  = MPU_ReadID(&status) && MPU_Configure(&status);
            failed = !ready;
            xfer   = XFER_IDLE;
            tStart = millis();
        }
        else
        {
            switch (xfer)
            {
                case XFER_IDLE:
                    if ((millis() - tStart) >= SAMPLE_PERIOD_MS)
                    {
                        tStart = millis();
                        loops  = 0;
                        xfer   = XFER_BUSY;   /* Antes de iniciar: la ISR puede llegar enseguida */
                        status = I2C_Mem_Read_IT(I2C_0_INST, MPU6050_ADDRESS, ACCEL_XOUT_H_REG,
                                                 burst, BURST_LEN);
                        failed = (status != I2C_OK);
                    }
                    break;

                case XFER_BUSY:
                    loops++;
                    if ((millis() - tStart) > I2C_TIMEOUT_MS)
                    {
                        status = I2C_TIMEOUT;
                        failed = true;
                    }
                    break;

                case XFER_DONE:
                    xfer = XFER_IDLE;
                    DL_GPIO_clearPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);   /* LED encendido */
                    UART_Printf("Vueltas: %5u | ", (unsigned)loops);
                    MPU_PrintBurst(burst);
                    break;

                case XFER_ERROR:
                    /* MSR conserva el resultado hasta la siguiente transferencia */
                    status = (DL_I2C_getControllerStatus(I2C_0_INST) & DL_I2C_CONTROLLER_STATUS_ERROR)
                                 ? I2C_NACK : I2C_BUS_ERROR;
                    failed = true;
                    break;
            }
        }

        if (failed)
        {
            I2C_ReportError(status);
            DL_GPIO_setPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);             /* LED apagado */
            ready = false;
            DELAY_MS(SAMPLE_PERIOD_MS);
        }

        /* Aquí puede ejecutarse cualquier otra tarea que no bloquee */
    }
}
```

**Inicio de la lectura**

```C
#define I2C_RX_INTERRUPTS  (DL_I2C_INTERRUPT_CONTROLLER_RXFIFO_TRIGGER | \
                            DL_I2C_INTERRUPT_CONTROLLER_RX_DONE |        \
                            DL_I2C_INTERRUPT_CONTROLLER_NACK |           \
                            DL_I2C_INTERRUPT_CONTROLLER_ARBITRATION_LOST)

/* Inicia la lectura y regresa sin esperar los datos */
static I2C_Status_t I2C_Mem_Read_IT(I2C_Regs *i2c, uint8_t addr, uint8_t reg, uint8_t *data, uint16_t size)
{
    if ((size == 0) || (size > I2C_MAX_LEN)) return I2C_BAD_PARAM;
    if (!I2C_WaitBusFree(i2c)) return I2C_BUS_BUSY;

    g_rxData  = data;
    g_rxLen   = size;
    g_rxCount = 0;

    /* Las transferencias bloqueantes también activan las banderas: se limpian antes de habilitar */
    DL_I2C_clearInterruptStatus(i2c, I2C_RX_INTERRUPTS);
    I2C_Start(i2c, addr, &reg, 1, size);
    DL_I2C_enableInterrupt(i2c, I2C_RX_INTERRUPTS);
    return I2C_OK;
}
```

**Rutina de interrupción**

```C
/* Pasa al buffer todo lo que haya en la FIFO de RX */
static void I2C_DrainRXFIFO(I2C_Regs *i2c)
{
    while (!DL_I2C_isControllerRXFIFOEmpty(i2c))
    {
        uint8_t byte = DL_I2C_receiveControllerData(i2c);
        if (g_rxCount < g_rxLen) g_rxData[g_rxCount++] = byte;
    }
}

void I2C_0_INST_IRQHandler(void)
{
    switch (DL_I2C_getPendingInterrupt(I2C_0_INST))   /* Leer IIDX limpia la bandera */
    {
        case DL_I2C_IIDX_CONTROLLER_RXFIFO_TRIGGER:
            I2C_DrainRXFIFO(I2C_0_INST);
            break;

        case DL_I2C_IIDX_CONTROLLER_RX_DONE:
            delay_cycles(I2C_SYNC_CYCLES);            /* I2C_ERR_08 */
            I2C_DrainRXFIFO(I2C_0_INST);
            DL_I2C_disableInterrupt(I2C_0_INST, I2C_RX_INTERRUPTS);
            if (g_rxCount == g_rxLen) I2C_MemRxCpltCallback(I2C_0_INST);
            else                      I2C_ErrorCallback(I2C_0_INST);
            break;

        case DL_I2C_IIDX_CONTROLLER_NACK:
        case DL_I2C_IIDX_CONTROLLER_ARBITRATION_LOST:
            DL_I2C_disableInterrupt(I2C_0_INST, I2C_RX_INTERRUPTS);
            I2C_ErrorCallback(I2C_0_INST);
            break;

        default:
            break;
    }
}
```

>[!Warning]
>Usa la macro `I2C_0_INST_IRQHandler` como nombre de la función: SysConfig la convierte en `I2C1_IRQHandler`. Si escribes mal el nombre, compila sin errores y la primera interrupción cuelga el programa en `Default_Handler()`.

**Callbacks**

Solo anotan el resultado; el procesamiento se hace en el bucle principal:

```C
void I2C_MemRxCpltCallback(I2C_Regs *i2c)
{
    if (i2c == I2C_0_INST) xfer = XFER_DONE;
}

void I2C_ErrorCallback(I2C_Regs *i2c)
{
    if (i2c == I2C_0_INST) xfer = XFER_ERROR;
}
```

En funcionamiento normal el estado sigue este ciclo:

```
XFER_IDLE --(cada 500 ms)--> XFER_BUSY --(I2C_MemRxCpltCallback)--> XFER_DONE --> XFER_IDLE
                                 |
                                 +--(I2C_ErrorCallback o tiempo agotado)--> reportar y reconfigurar
```

## Reglas para la Lectura No Bloqueante
1. **El buffer debe ser global o `static`.** La ISR escribe en él después de que `I2C_Mem_Read_IT()` regresa; una variable local de una función que ya terminó no existiría.
2. **No leas `burst` hasta `XFER_DONE`.** Durante la transferencia contiene una mezcla de datos nuevos y anteriores.
3. **La variable compartida debe ser `volatile`.** Sin ello, el compilador puede suponer que `xfer` no cambia fuera del bucle.
4. **Controla el tiempo de espera.** Si el bus se bloquea puede no llegar ninguna interrupción. El ejemplo trata más de 100 ms en `XFER_BUSY` como un fallo y reinicia el periférico, lo que también deshabilita sus interrupciones.
5. **Una sola transferencia a la vez.** No llames a `I2C_Transfer()` ni a otra `I2C_Mem_Read_IT()` mientras `xfer` valga `XFER_BUSY`, aunque sea para otro dispositivo del mismo bus.
6. **No llames a `UART_Printf()` ni a funciones bloqueantes desde un *callback*.** Se ejecuta dentro de la ISR, y ahí `millis()` no avanza porque el SysTick tiene menos prioridad: un tiempo máximo de espera nunca se cumpliría.

>[!Note]
>`I2C_Mem_Read_IT()` espera a que el bus quede libre antes de empezar. Con el bus sano regresa casi de inmediato, pero si SDA o SCL están retenidas en bajo bloquea hasta 100 ms antes de devolver `I2C_BUS_BUSY`.

## Polling frente a Interrupciones

| Característica | Polling (`I2C_Mem_Read`) | Interrupción (`I2C_Mem_Read_IT`) |
|---|---|---|
| Tipo de ejecución | Bloqueante (~1,6 ms por ráfaga a 100 kHz) | No bloqueante |
| Interrupciones | Ninguna | Aproximadamente una por byte |
| Buffer de datos | Puede ser local | Debe seguir existiendo hasta el *callback* |
| Tiempo de espera | Dentro de `I2C_Transfer()` | Lo controla la aplicación |
| Aviso de NACK | Valor devuelto | `I2C_ErrorCallback()` |
| Recomendado para | Configuración inicial, lecturas esporádicas | Lecturas periódicas mientras se atienden otras tareas |

>[!Tip]
>Para reducir las interrupciones, sube `RX FIFO Trigger Level` en SysConfig. Con `RX FIFO contains >= 4 bytes`, la ráfaga de 14 bytes necesita unas 4 en lugar de 14: los 2 últimos bytes los recoge `RX_DONE`. El código no cambia.

# Cargar el Programa en la Placa
Compila el proyecto en CCS (`Ctrl + B`) y grábalo con OpenOCD desde la carpeta del proyecto ([cómo encontrarla](/PerifericosBasicos/HelloWorld/README.md#1-importar-el-proyecto-base)):

```bash
openocd -f interface/cmsis-dap.cfg -c "cmsis-dap vid_pid 0x1a86 0x8012" \
        -c "adapter speed 1000" -f target/ti_mspm0.cfg \
        -c "program Debug/I2C_Scanner.out verify reset exit"
```

Para los otros ejemplos, cambia el nombre por `I2C_Mem_Polling` o `I2C_Mem_IT`. Abre la terminal **antes** de grabar para no perderte los primeros mensajes:

```bash
picocom -b 115200 /dev/ttyUSB0
```

>[!Caution]
>**No mantengas pulsado el botón de `PA18` al grabar, al pulsar `NRST` ni al conectar la placa**: arrancaría el *bootloader* en lugar de tu programa (ver el [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md#cargar-el-programa-en-la-placa)).

# ¿Por qué funciona así?

- **El hardware hace la transferencia, la CPU mueve los datos.** Una escritura en `MCTR` genera el START, la dirección, los datos, los ACK y el STOP. La CPU solo llena o vacía las FIFO.
- **Dos banderas distintas: `BUSY` y `BUSBSY`.** `BUSY` dice si *nuestro* maestro está trabajando; `BUSBSY`, si hay una transferencia en el bus, sea de quien sea. `I2C_WaitBusFree()` mira la segunda antes de empezar e `I2C_Transfer()` la primera para saber cuándo terminó.
- **El último byte leído lleva NACK, y no es un error.** Así indica el maestro al sensor que no quiere más datos. El periférico lo genera solo (bit `ACK` de `MCTR` a 0) y no activa `ERR`, que solo indica un NACK recibido **del** dispositivo.
- **Las FIFO se vacían antes de cada transferencia.** Si nadie responde a la dirección, el número de registro se queda en la FIFO de TX sin enviar. Sin el *flush*, saldría en la transferencia siguiente.
- **Tiempo máximo en todas partes.** Los ejemplos del SDK esperan con `while (BUSY);`. Si un cable se suelta a mitad de una transferencia, ese bucle puede no terminar nunca.

# Equivalencia con STM32 HAL

| STM32 HAL | MSPM0 | Nota |
|---|---|---|
| `I2C1` (`PB6` SCL, `PB7` SDA) | `I2C1` (`PA15` SCL, `PA16` SDA) | |
| `hi2c1` | `I2C_0_INST` | Puntero a los registros (`I2C_Regs *`) |
| `I2C Clock Speed: 100000` | `Standard Bus Speed: Standard (100kHz)` | |
| Dirección `0x68 << 1` | Dirección `0x68` | ⚠️ **Sin desplazar** |
| `HAL_I2C_IsDeviceReady()` | `I2C_IsDeviceReady()` (propia) | Un solo intento |
| `HAL_I2C_Mem_Read()` | `I2C_Mem_Read()` (propia) | Con `RD_ON_TXEMPTY` |
| `HAL_I2C_Mem_Write()` | `I2C_Mem_Write()` (propia) | Hasta 7 bytes de datos |
| `HAL_I2C_Master_Transmit()` / `Receive()` | `I2C_Transmit()` / `I2C_Receive()` (propias) | `Transmit`: hasta 8 bytes |
| `HAL_I2C_Mem_Read_IT()` | `I2C_Mem_Read_IT()` (propia) | |
| `HAL_I2C_MemRxCpltCallback()` | `I2C_MemRxCpltCallback()` (propia) | La llama nuestra ISR |
| `HAL_I2C_ErrorCallback()` | `I2C_ErrorCallback()` (propia) | La llama nuestra ISR |
| Parámetro `Timeout` | `I2C_TIMEOUT_MS` | Igual para todas las transferencias |
| `HAL_I2C_GetError()` | `I2C_Status_t` | El valor devuelto ya indica la causa |
| `HAL_I2C_DeInit()` + `HAL_I2C_Init()` | `I2C_Restart()` (propia) | |
| `I2C1 event` / `error interrupt` | `I2C1_IRQHandler` | En MSPM0 hay un solo vector |
| `HAL_GetTick()` | `millis()` | Ver [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md#contador-de-milisegundos-con-systick) |

# Resultado Esperado

Los valores numéricos son de ejemplo.

**`I2C_Scanner`**
- Cada 5 s se dibuja la tabla con las direcciones encontradas (ver el [ejemplo de salida](#explicación-del-funcionamiento)) y el LED azul queda encendido si hay al menos una.

**`I2C_Mem_Polling`**, con el sensor en reposo y horizontal:

```
=== MPU6050 por registros (I2C1, polling) ===

WHO_AM_I (Mem_Read):         0x68
WHO_AM_I (Transmit/Receive): 0x68
PWR_MGMT_1: 0x40 -> 0x00
Accel [mg] X=   12 Y=  -35 Z= 1004 | Gyro [mdps] X=  -1648 Y=    824 Z=   -251 | Temp 26.42 C
```

- El eje vertical debe marcar cerca de **1000 mg** (1 g) y los otros dos, cerca de 0.
- El giroscopio no marca exactamente 0 en reposo: cada sensor tiene un desplazamiento (*offset*) propio que se corrige con una calibración.
- Si solo se resetea el MSPM0, aparecerá `PWR_MGMT_1: 0x00 -> 0x00`: el sensor siguió alimentado y ya estaba despierto.

**`I2C_Mem_IT`**: lo mismo, con el número de vueltas delante de cada medición:

```
Vueltas:   600 | Accel [mg] X=   12 Y=  -35 Z= 1004 | Gyro [mdps] X=  -1648 Y=    824 Z=   -251 | Temp 26.42 C
```

`Vueltas` indica cuántas veces se repitió el bucle principal **mientras se leía el sensor**. Con *polling* sería 0: es el tiempo de CPU que queda libre para otras tareas. El número depende de la optimización del compilador y de lo que haga el bucle.

>[!Note]
>`UART_Printf()` sigue siendo bloqueante: cada línea tarda unos 10 ms a 115200 baudios, más que la propia lectura I2C (unos 1,6 ms).

**Si algo falla**

| Síntoma | Causa probable | Qué revisar |
|---|---|---|
| No aparece ningún dispositivo | Módulo sin alimentación, o SCL y SDA intercambiados | VCC, GND y el orden de los cables |
| `ERROR` con `SDA=0` o `SCL=0` | Falta de *pull-ups*, cortocircuito o un dispositivo que retiene la línea | Resistencias *pull-up*; desconecta los módulos uno a uno |
| `SDA=0` después de resetear solo el MSPM0 | El sensor se quedó a mitad de un byte | Quita y vuelve a poner la alimentación del sensor |
| `ERROR` con `SCL=1, SDA=1` | Fallo momentáneo, por ejemplo al conectar un módulo con la placa encendida | Espera al siguiente escaneo |
| Aparecen menos dispositivos de los conectados | Direcciones repetidas | Pines de selección de dirección (`AD0`, `SDO`, `A0`…) |
| `el MPU6050 no responde (NACK)` | Dirección incorrecta o desplazada, o módulo sin alimentación | Ejecuta `I2C_Scanner`; si aparece `0x69`, `AD0` está en alto y hay que cambiar `MPU6050_ADDRESS` |
| `WHO_AM_I` devuelve otro valor | El módulo lleva otro chip (por ejemplo, `0x70` corresponde al MPU6500) | Hoja de datos de ese chip: la conversión de temperatura puede ser distinta |
| Todas las mediciones valen 0 y la temperatura, 36.53 | El sensor sigue en modo *sleep* | Escritura de `PWR_MGMT_1` |
| En `I2C_Mem_IT`, `fallo del bus I2C (estado 3)` tras una configuración correcta | La lectura empezó pero la ISR no se ejecuta | `NVIC_EnableIRQ(I2C_0_INST_INT_IRQN)` en `main()` |
| El programa se queda parado al arrancar, o en cuanto falla el bus | Falta `SysTick_Handler()`, o `millis()` no avanza y ninguna espera caduca | El nombre exacto `SysTick_Handler` y el [paso 4](#4-configurar-el-systick) |
| `use of undeclared identifier 'I2C_0_INST'` | El `Name` del módulo en SysConfig no es `I2C_0` | [Paso 2](#2-configurar-el-i2c) |
| La terminal no muestra nada o muestra caracteres extraños | Configuración del puerto serie | [Guía de UART](/PerifericosBasicos/UART/README.md#resultado-esperado) |

# Consideraciones Importantes
- **Un ACK solo confirma que hay alguien en esa dirección**, no qué dispositivo es. Para identificarlo, lee su registro de identificación, si lo tiene.
- **`WHO_AM_I` no indica la dirección I2C**: el MPU6050 devuelve `0x68` aunque `AD0` esté en alto y su dirección sea `0x69`.
- **Una GND común** entre todos los dispositivos es imprescindible.
- **Empieza a 100 kHz.** Sube a 400 kHz solo si todos los dispositivos del bus lo admiten y el cableado es corto.
- **Comprueba siempre el valor devuelto.** Si una lectura falla, el buffer no contiene datos válidos.
- **El escaneo es una herramienta de diagnóstico**, no algo que deba ejecutarse continuamente en una aplicación final.

# Estructura del Directorio

```
I2C/
├── README.md
├── I2C_Scanner/        # Escáner de direcciones del bus, con salida por UART (próximamente)
├── I2C_Mem_Polling/    # Lectura y escritura de registros de un MPU6050 en modo bloqueante (próximamente)
└── I2C_Mem_IT/         # Lectura de un MPU6050 en segundo plano, por interrupciones (próximamente)
```

# Próximas Implementaciones
- **Escrituras de más de 8 bytes**, rellenando la FIFO de TX durante la transferencia (necesario para una pantalla SSD1306).
- **Recuperación del bus**: generar 9 pulsos en SCL para liberar un sensor que retiene SDA en bajo, sin quitarle la alimentación.
- **Modo DMA**: lectura de ráfagas sin una interrupción por byte.
- Leer el MPU6050 cuando avise por su pin `INT`, en lugar de cada 500 ms.

# Referencias
- [MSPM0 G-Series Technical Reference Manual (SLAU846)](https://www.ti.com/lit/ug/slau846/slau846.pdf), capítulo *I2C* (secciones *Controller Configuration* y *Read On TX Empty*).
- [MSPM0G3507 Datasheet (SLASEX6)](https://www.ti.com/lit/ds/symlink/mspm0g3507.pdf), tabla de pines del VQFN-32.
- [Erratas del MSPM0G3x0x (SLAZ742)](https://www.ti.com/lit/pdf/SLAZ742), entradas `I2C_ERR_07`, `I2C_ERR_08` e `I2C_ERR_13`.
- Documentación de DriverLib (incluida en el SDK): `~/ti/mspm0_sdk_2_12_00_08/docs/english/driverlib/mspm0g1x0x_g3x0x_api_guide/`, módulo I2C.
- Ejemplos del SDK (son para la LaunchPad: copia la lógica, no los pines): `examples/nortos/LP_MSPM0G3507/driverlib/i2c_controller_rw_multibyte_fifo_poll` e `i2c_controller_rw_repeated_start_fifo_interrupts`.
- [Versión STM32 de este tutorial (I2C)](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/I2C).

# Licencia
Este proyecto está bajo la licencia MIT. Consulta el archivo [LICENSE](/LICENSE) para más detalles.
