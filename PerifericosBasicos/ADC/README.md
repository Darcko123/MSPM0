# Convertidor Analógico-Digital (ADC) en MSPM0

[![License](https://img.shields.io/badge/License-MIT-blue.svg)](https://opensource.org/licenses/MIT)
[![MSPM0](https://img.shields.io/badge/Platform-MSPM0G3507-red)](https://www.ti.com/product/MSPM0G3507)
[![SDK](https://img.shields.io/badge/MSPM0_SDK-2.12.00.08-lightgrey)](https://www.ti.com/tool/MSPM0-SDK)

## Índice
- [Convertidor Analógico-Digital (ADC) en MSPM0](#convertidor-analógico-digital-adc-en-mspm0)
  - [Índice](#índice)
  - [Introducción](#introducción)
  - [¿Qué es un ADC y para qué sirve?](#qué-es-un-adc-y-para-qué-sirve)
  - [Características Principales](#características-principales)
  - [Componentes Requeridos](#componentes-requeridos)
- [Conceptos Básicos](#conceptos-básicos)
  - [De tensión a número](#de-tensión-a-número)
  - [Muestreo y conversión](#muestreo-y-conversión)
- [ADC en MSPM0](#adc-en-mspm0)
  - [Elección de los pines](#elección-de-los-pines)
  - [Los registros MEMCTL y MEMRES](#los-registros-memctl-y-memres)
  - [Modos de conversión](#modos-de-conversión)
  - [Habilitar antes de cada conversión](#habilitar-antes-de-cada-conversión)
- [Cálculo de los Parámetros](#cálculo-de-los-parámetros)
  - [a) Reloj de muestreo](#a-reloj-de-muestreo)
  - [b) Tiempo de muestreo](#b-tiempo-de-muestreo)
  - [c) Duración de una lectura](#c-duración-de-una-lectura)
- [Configuración del Proyecto en CCS](#configuración-del-proyecto-en-ccs)
  - [1. Crear el Proyecto](#1-crear-el-proyecto)
  - [2. Configurar el ADC](#2-configurar-el-adc)
  - [3. Configurar el DMA](#3-configurar-el-dma)
  - [4. Configurar el UART](#4-configurar-el-uart)
  - [5. Generar el Código](#5-generar-el-código)
  - [6. Conexiones Físicas](#6-conexiones-físicas)
- [Funciones Comunes](#funciones-comunes)
- [Ejemplo 1: Polling](#ejemplo-1-polling)
  - [Código de `ADC_Polling`](#código-de-adc_polling)
  - [Explicación de `ADC_Polling`](#explicación-de-adc_polling)
  - [La trampa del bit BUSY](#la-trampa-del-bit-busy)
- [Ejemplo 2: Interrupción](#ejemplo-2-interrupción)
  - [Código de `ADC_Interrupt`](#código-de-adc_interrupt)
  - [Explicación de `ADC_Interrupt`](#explicación-de-adc_interrupt)
- [Ejemplo 3: DMA Circular](#ejemplo-3-dma-circular)
  - [Código de `ADC_DMA`](#código-de-adc_dma)
  - [Explicación de `ADC_DMA`](#explicación-de-adc_dma)
  - [El DMA circular no se rearma solo](#el-dma-circular-no-se-rearma-solo)
- [Ejemplo 4: Multicanal con DMA](#ejemplo-4-multicanal-con-dma)
  - [Código de `ADC_DMA_Multichannel`](#código-de-adc_dma_multichannel)
  - [Explicación de `ADC_DMA_Multichannel`](#explicación-de-adc_dma_multichannel)
- [Comparación de los Métodos](#comparación-de-los-métodos)
- [Cargar el Programa en la Placa](#cargar-el-programa-en-la-placa)
- [¿Por qué funciona así?](#por-qué-funciona-así)
- [Equivalencia con STM32 HAL](#equivalencia-con-stm32-hal)
- [Resultado Esperado](#resultado-esperado)
- [Estructura del Directorio](#estructura-del-directorio)
- [Próximas Implementaciones](#próximas-implementaciones)
- [Referencias](#referencias)
- [Licencia](#licencia)

## Introducción
Este tutorial lee tensiones con el **ADC** (*Analog-to-Digital Converter*) de la **WeAct MSPM0G3507 Core Board** y muestra el resultado en una terminal serial. La señal la da un potenciómetro, pero el código sirve para cualquier sensor con salida analógica de 0 a 3,3 V.

Es la versión MSPM0 del [tutorial de ADC en STM32](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/ADC), con los mismos ejemplos:
- ***Polling*** (`ADC_Polling`): inicia una conversión y espera el resultado.
- **Interrupción** (`ADC_Interrupt`): inicia una conversión y sigue trabajando; el ADC avisa al terminar.
- **DMA** (`ADC_DMA`): el ADC convierte sin parar y el DMA llena un buffer circular.
- **Multicanal con DMA** (`ADC_DMA_Multichannel`): lee tres canales con un solo arranque.

Respecto a STM32 cambian tres cosas:
- **Los resultados van a registros `MEMRES`**, uno por cada lectura configurada, y no a un único registro `DR`.
- **El ADC se deshabilita solo** después de cada conversión. Hay que volver a habilitarlo antes de la siguiente.
- **El DMA también necesita rearmarse**: al completar un bloque, el ADC deja de pedir transferencias hasta que el programa lo reactiva, incluso en modo circular.

>[!Tip]
>Este tutorial parte del [UART](/PerifericosBasicos/UART/README.md), que se usa para mostrar los datos. Para los ejemplos con interrupción y DMA conviene haber hecho también el [GPIO_Interrupt](/PerifericosBasicos/GPIO_Interrupt/README.md).

## ¿Qué es un ADC y para qué sirve?
Un pin digital solo distingue entre `0` y `1`. Pero muchas cosas tienen valores intermedios: la temperatura, la luz, la posición de un mando. Los sensores **analógicos** las convierten en una tensión, y el **ADC** (convertidor analógico-digital) mide esa tensión y la convierte en un **número** que tu programa puede usar.

Sirve para leer potenciómetros, joysticks, sensores de luz o de temperatura analógicos y el nivel de una batería.

**Pasos generales para leer una tensión**
1. En SysConfig, añade un módulo `ADC12` y elige el pin de entrada ([paso 2](#2-configurar-el-adc)).
2. Llama a `SYSCFG_DL_init()` al principio de `main()`.
3. Pide una conversión y espera a que termine.
4. Lee el resultado, de 0 a 4095, y conviértelo a milivoltios si lo necesitas.

De pedir la conversión y leerla se encarga la función `ADC_Read()` del [primer ejemplo](#ejemplo-1-polling), y de pasarla a milivoltios, `ADC_ToMillivolts()`. Los otros tres ejemplos hacen lo mismo de forma más eficiente. **Si estás empezando, haz solo el primero** y vuelve a los demás cuando necesites leer muchas muestras o varios canales.

>[!Important]
>Los proyectos de este tutorial **todavía no están en el repositorio**. Aquí tienes el código completo y la configuración para crearlos tú, a partir del [paso 1](#1-crear-el-proyecto). Compila cada proyecto antes de grabarlo.

>[!Tip]
>Si algún término no te suena, búscalo en el [glosario](/PerifericosBasicos/README.md#glosario).

## Características Principales
- ✅ Configuración del módulo `ADC12` de SysConfig a 12 bits.
- ✅ Conversión de la lectura a milivoltios, con la referencia ajustable.
- ✅ Cálculo del tiempo de muestreo según la resistencia de la fuente.
- ✅ Lectura por *polling* sin depender del bit `BUSY`.
- ✅ Lectura no bloqueante con un *callback* al estilo de STM32 HAL.
- ✅ Buffer circular de 64 muestras con DMA y promedio.
- ✅ Secuencia de tres canales con DMA, siempre en el mismo orden.
- ✅ Función `ADC_Start_DMA()`, equivalente a `HAL_ADC_Start_DMA()`.

## Componentes Requeridos
- [Code Composer Studio 12.8.1](https://www.ti.com/tool/CCSTUDIO) con TI Clang 3.2.2.LTS.
- [MSPM0 SDK 2.12.00.08](https://www.ti.com/tool/MSPM0-SDK) y [SysConfig 1.28.0](https://www.ti.com/tool/SYSCONFIG).
- Placa WeAct MSPM0G3507 Core Board V1.0 (MSPM0G3507SRHBR, VQFN-32).
- WCH-LinkE en modo DAP y [TI OpenOCD](https://www.ti.com/tool/download/CCSTUDIO-OPENOCD) 1.5.2 (igual que en el [Blink](/PerifericosBasicos/HelloWorld/README.md#cargar-el-programa-en-la-placa)).
- Una terminal serial en el PC (igual que en el [UART](/PerifericosBasicos/UART/README.md#6-terminal-serial)). Usa el mismo cable USB-C de la placa.
- **Potenciómetro de 10 kΩ**: uno para los tres primeros ejemplos y tres para `ADC_DMA_Multichannel`.
- Protoboard, cables y cable USB-C de datos (alimenta la placa y lleva los mensajes al PC).
- Recomendado: multímetro, para comprobar las lecturas y medir la tensión de referencia.

# Conceptos Básicos

## De tensión a número
El ADC compara la tensión del pin con una **referencia** y devuelve un número proporcional. Con 12 bits hay $2^{12} = 4096$ valores posibles, de 0 a **4095**:

$$ADC = \frac{V_{in}}{V_{REF}} \times 4095 \qquad\Leftrightarrow\qquad V_{in} = \frac{ADC \times V_{REF}}{4095}$$

La referencia de este tutorial es la alimentación del chip (`VDDA`, 3,3 V), la opción por defecto. Cada paso equivale a unos **0,8 mV**:

| Tensión en el pin | Lectura |
|---|---|
| 0 V | 0 |
| 0,825 V | 1024 |
| 1,65 V | 2048 |
| 2,475 V | 3071 |
| 3,3 V | 4095 |

>[!Important]
>La lectura es tan buena como la referencia. Si el pin `3V3` de tu placa da en realidad 3,25 V, todos los milivoltios saldrán un 1,5 % altos. Mídelo con un multímetro y ajusta `ADC_VREF_MV` en el código.

## Muestreo y conversión
Cada lectura tiene dos fases:

```
          ┌──────── muestreo ────────┐┌─ conversión ─┐
Inicio ──►│ un condensador interno   ││ 12 bits, uno │──► MEMRES0 + bandera
          │ copia la tensión del pin ││ por uno      │
          └──────────────────────────┘└──────────────┘
```

- **Muestreo**: un condensador interno (3,3 pF) se carga con la tensión del pin. Su duración la eliges tú.
- **Conversión**: el ADC compara esa tensión con la referencia. Su duración es fija.

Si el muestreo es demasiado corto, el condensador no se carga del todo y la lectura sale desviada hacia el valor anterior.

# ADC en MSPM0

## Elección de los pines
El MSPM0G3507 tiene dos ADC independientes de 12 bits, `ADC0` y `ADC1`. En el VQFN-32 de la WeAct, sus entradas son:

| Pin | Canal | ¿Sirve en esta placa? |
|---|---|---|
| **`PA25`** | `ADC0`, canal 2 | ✅ **El de los cuatro ejemplos** |
| **`PA24`** | `ADC0`, canal 3 | ✅ `ADC_DMA_Multichannel` |
| **`PA22`** | `ADC0`, canal 7 | ✅ `ADC_DMA_Multichannel` |
| `PA26`, `PA27` | `ADC0`, canales 1 y 0 | ⚠️ Los usa el [PWM](/PerifericosBasicos/PWM/README.md) |
| `PA14` | `ADC0`, canal 12 | ⚠️ LED externo de otros tutoriales |
| `PA15`, `PA16` | `ADC1`, canales 0 y 1 | ⚠️ Los usa el [I2C](/PerifericosBasicos/I2C/README.md) |
| `PA17` | `ADC1`, canal 2 | ✅ Libre |
| `PA21` | `ADC1`, canal 7 | ✅ Libre, si no usas una referencia externa (es también `VREF-`) |
| `PA18` | `ADC1`, canal 3 | ❌ Botón y pin de arranque del *bootloader* |

>[!Caution]
>Las entradas del ADC admiten **de 0 V a 3,3 V**. Ninguna de esta tabla es tolerante a 5 V: conecta el potenciómetro a `3V3`, nunca a `5V`.

## Los registros MEMCTL y MEMRES
En STM32 defines una lista de canales (*Rank 1*, *Rank 2*…) y todos los resultados pasan por el mismo registro. En MSPM0 hay 12 parejas de registros:

```
MEMCTL0: "lee el canal 2" ──► ADC ──► MEMRES0: resultado del canal 2
MEMCTL1: "lee el canal 3" ──► ADC ──► MEMRES1: resultado del canal 3
MEMCTL2: "lee el canal 7" ──► ADC ──► MEMRES2: resultado del canal 7
```

- **`MEMCTLx`** dice qué canal leer, con qué referencia y con qué tiempo de muestreo.
- **`MEMRESx`** guarda el resultado y activa su propia bandera.

>[!Note]
>El número de `MEM` y el del canal no tienen relación. `MEM0` es la **primera lectura**, y aquí está asignada al canal 2 (`PA25`).

## Modos de conversión

| Modo | SysConfig | Equivalente en STM32 | Lo usa |
|---|---|---|---|
| Un canal, una vez | `Single` | `Scan` y `Continuous` desactivados | `ADC_Polling`, `ADC_Interrupt` |
| Un canal, sin parar | `Single` + `Enable Repeat Mode` | `Continuous Conversion Mode` | `ADC_DMA` |
| Varios canales, una vez | `Sequence` | `Scan Conversion Mode` | `ADC_DMA_Multichannel` |
| Varios canales, sin parar | `Sequence` + `Enable Repeat Mode` | `Scan` + `Continuous` | — |

El último modo no se usa porque el manual **no lo admite con DMA** salvo que se active la FIFO, que empaqueta las muestras de dos en dos. Para tres canales es más sencillo volver a iniciar la secuencia.

## Habilitar antes de cada conversión
Para que el ADC convierta hacen falta dos bits:

| Bit | Función | Qué hace |
|---|---|---|
| `ENC` | `DL_ADC12_enableConversions()` | Habilita el ADC |
| `SC` | `DL_ADC12_startConversion()` | Inicia el muestreo |

En modo `Single`, **el hardware borra `ENC` al terminar la conversión**. SysConfig lo activa al arrancar, así que la primera lectura funciona siempre.

>[!Warning]
>Si solo llamas a `DL_ADC12_startConversion()`, la primera lectura es correcta y las siguientes nunca llegan: el programa se queda esperando o repite el mismo valor. Por eso todas las funciones de este tutorial llaman antes a `DL_ADC12_enableConversions()`.

# Cálculo de los Parámetros

## a) Reloj de muestreo
El ADC usa `ULPCLK` (32 MHz). Un divisor genera el reloj con el que se mide el tiempo de muestreo:

$$f_{muestreo} = \frac{f_{ULPCLK}}{DIV} = \frac{32\,000\,000}{8} = 4\ MHz \qquad\Rightarrow\qquad 0{,}25\ \mu s\ \text{por ciclo}$$

## b) Tiempo de muestreo
Tiene que cubrir dos cosas:

**1. Despertar el ADC: unos 5 µs.** Con `Power Down Mode` en `Auto` (por defecto), el ADC se apaga entre conversiones. El tiempo que tarda en despertar **cuenta dentro del muestreo**.

**2. Cargar el condensador.** Depende de la resistencia de la señal. Un potenciómetro de 10 kΩ presenta como máximo **2,5 kΩ**, con el cursor en el centro. Con las fórmulas de la hoja de datos y unos 10 pF de cableado:

$$\tau = (R_s + R_{in}) \times C_{S/H} + R_s \times (C_{par} + C_I) = (2500 + 500) \times 3{,}3\ pF + 2500 \times 15\ pF \approx 47\ ns$$

$$t_{min} = \tau \times \left[\ln\left(\frac{4096}{0{,}5}\right) - \ln\left(\frac{15}{3{,}3}\right)\right] \approx 47\ ns \times 7{,}5 \approx 0{,}36\ \mu s$$

En total hacen falta unos 5,4 µs. Se usan **10 µs**, que dejan margen de sobra: 40 ciclos de 0,25 µs.

>[!Tip]
>Con 10 µs puedes medir fuentes de hasta unos 30 kΩ. Si tu sensor tiene más resistencia (un divisor con resistencias de 100 kΩ, por ejemplo), aumenta el tiempo de muestreo o añade un condensador de 100 nF entre el pin y GND.

## c) Duración de una lectura
SysConfig calcula 11,5 µs por lectura: los 10 µs de muestreo y 1,5 µs de conversión.

| Ejemplo | Lecturas por arranque | Duración aproximada |
|---|---|---|
| `ADC_Polling`, `ADC_Interrupt` | 1 | 11,5 µs |
| `ADC_DMA` | 64 por bloque | 0,74 ms |
| `ADC_DMA_Multichannel` | 3 | 35 µs |

# Configuración del Proyecto en CCS

Los cuatro ejemplos comparten la configuración del UART y casi toda la del ADC.

## 1. Crear el Proyecto
Sigue los pasos 1 a 4 del [Blink](/PerifericosBasicos/HelloWorld/README.md#configuración-del-proyecto-en-ccs) con estos nombres:

  | Elemento | Nombre original | Nombre nuevo |
  |---|---|---|
  | Proyecto | `empty_mspm0g3507_nortos_ticlang` | `ADC_Polling` (o `ADC_Interrupt`, `ADC_DMA`, `ADC_DMA_Multichannel`) |
  | Código fuente | `empty_mspm0g3507.c` | `main.c` |
  | Configuración | `empty_mspm0g3507.syscfg` | `ADC_Polling.syscfg` (o el nombre del proyecto) |

  No te olvides de cambiar el encapsulado a **`VQFN-32(RHB)`** y de bajar la optimización a **`0`**.

  >[!Note]
  >CCS guarda el proyecto nuevo en su *workspace*, no en la carpeta del repositorio. Para grabarlo usa el comando `openocd` desde la carpeta del proyecto ([cómo encontrarla](/PerifericosBasicos/HelloWorld/README.md#1-importar-el-proyecto-base)): `flash.sh` solo ve los proyectos que están dentro de `PerifericosBasicos/`.

## 2. Configurar el ADC
En SysConfig, en la columna izquierda, busca `MSPM0 Driver Library` > **`ADC12`** y haz clic en `ADD`. Estos campos son **iguales en los cuatro ejemplos**:

  | Campo | Valor | Por qué |
  |---|---|---|
  | `Name` | `ADC12_0` | SysConfig forma las macros con él: `ADC12_0_INST`… |
  | `ADC Clock Source` | `ULPCLK` | 32 MHz |
  | `Sample Clock Divider` | `Divide by 8` | 32 MHz → 4 MHz |
  | `Trigger Source` | `Software` | Se inicia desde el código |
  | `Conversion Data Format` | `Binary unsigned, right aligned` | Resultado de 0 a 4095 |
  | `Conversion Resolution` | `12-bits` | |
  | `Power Down Mode` | `Auto` | Se apaga entre conversiones |
  | `Desired Sample Time 0` | `10 us` | [Apartado b](#b-tiempo-de-muestreo). Está en `Advanced Configuration`, que viene plegado |

  Y en `ADC Conversion Memory 0 Configuration`:

  | Campo | Valor | Por qué |
  |---|---|---|
  | `Input Channel` | `Channel 2` | `PA25` |
  | `Reference Voltage` | `VDDA` | 3,3 V |
  | `Sample Period Source` | `Sampling Timer 0` | Los 10 µs de `Sample Time 0` |

  En `PinMux`:

  | Campo | Valor |
  |---|---|
  | `ADC12 Peripheral` | `ADC0` |
  | `ADC12 Channel 2 Pin` | `PA25` (pin 29) |

  Estos otros campos **cambian según el ejemplo**:

  | Campo | `ADC_Polling` | `ADC_Interrupt` | `ADC_DMA` | `ADC_DMA_Multichannel` |
  |---|---|---|---|---|
  | `Conversion Mode` | `Single` | `Single` | `Single` | **`Sequence`** |
  | `Enable Repeat Mode` | ❌ | ❌ | ✅ | ❌ |
  | `Enable Interrupts` | Ninguna | `MEM0 result loaded interrupt` | `DMA done` | `DMA done` |

  Comprueba los campos calculados:

  | Campo calculado | Valor esperado |
  |---|---|
  | `Calculated Sample Clock Frequency` | `4.00 MHz` |
  | `Actual Sample Time 0` | `10.00 µs` |
  | `Total Conversion Frequency` | `86.96 kHz` (`28.99 kHz` en `ADC_DMA_Multichannel`) |

  >[!Note]
  >SysConfig avisa de que, con `Power Down Mode` en `Auto`, hay que tener en cuenta el tiempo de despertar del ADC. Es solo informativo: los 10 µs ya lo incluyen.

**Solo en `ADC_DMA_Multichannel`: los otros dos canales**

  | Campo | Valor | Por qué |
  |---|---|---|
  | `Conversion Starting Address` | `0` | La secuencia empieza en `MEM0`… |
  | `Conversion End Address (Sequence)` | `2` | …y termina en `MEM2`: tres lecturas |
  | `Input Channel` de `ADC Conversion Memory 1` | `Channel 3` | `PA24` |
  | `Input Channel` de `ADC Conversion Memory 2` | `Channel 7` | `PA22` |
  | `ADC12 Channel 3 Pin` (`PinMux`) | `PA24` (pin 28) | |
  | `ADC12 Channel 7 Pin` (`PinMux`) | `PA22` (pin 26) | |

## 3. Configurar el DMA
Solo para `ADC_DMA` y `ADC_DMA_Multichannel`. El DMA se configura **dentro del módulo `ADC12`**, en `DMA Configuration`:

  | Campo | `ADC_DMA` | `ADC_DMA_Multichannel` | Por qué |
  |---|---|---|---|
  | `Configure DMA Trigger` | ✅ | ✅ | Muestra los demás campos |
  | `Enable DMA Trigger` | ✅ | ✅ | |
  | `DMA Samples Count` | `1` | `3` | Muestras que se copian en cada aviso del ADC |
  | `Enable DMA Triggers` | `MEM0 result loaded interrupt` | `MEM2 result loaded interrupt` | El ADC avisa al terminar la **última** lectura |

  Y en el bloque `DMA Channel` que aparece debajo:

  | Campo | `ADC_DMA` | `ADC_DMA_Multichannel` | Por qué |
  |---|---|---|---|
  | `Name` | `DMA_CH0` | `DMA_CH0` | Forma la macro `DMA_CH0_CHAN_ID` |
  | `Address Mode` | `Fixed addr. to Block addr.` | `Block addr. to Block addr.` | *Fixed*: lee siempre del mismo sitio (`MEMRES0`). *Block*: avanza a la posición siguiente en cada copia (`MEMRES0` a `MEMRES2`, o el buffer) |
  | `Source Length` | `Half Word (2 Bytes)` | **`Word (4 Bytes)`** | Los `MEMRES` están separados 4 bytes |
  | `Destination Length` | `Half Word (2 Bytes)` | `Half Word (2 Bytes)` | El buffer es `uint16_t` |
  | `Transfer Mode` | **`Repeat Single`** | `Single` | Circular, o un bloque por arranque |
  | `DMA Channel` (`PinMux`) | `DMA_CH0` | `DMA_CH0` | |

  >[!Important]
  >- `Repeat Single` solo existe en los canales **`DMA_CH0`, `DMA_CH1` y `DMA_CH2`** del MSPM0G3507.
  >- `DMA Samples Count` vale `0` por defecto. Con ese valor el DMA no copia nada.
  >- En `ADC_DMA_Multichannel`, si dejas `Source Length` en `Half Word`, el DMA avanza 2 bytes en lugar de 4 y lee posiciones equivocadas.

  Deja `Configure Transfer Size` sin marcar: las direcciones y el tamaño los pone `ADC_Start_DMA()`.

## 4. Configurar el UART
Igual que en el [paso 2 del UART](/PerifericosBasicos/UART/README.md#2-configurar-el-uart): un módulo **`UART_0`** a 115200 baudios, con `Enable FIFOs` marcado, `PA10` como TX y `PA11` como RX.

  Comprueba en el dibujo del chip que los pines 14 (`PA10`), 15 (`PA11`) y 29 (`PA25`) están en verde. En `ADC_DMA_Multichannel`, también el 26 (`PA22`) y el 28 (`PA24`).

## 5. Generar el Código
Compila con `Ctrl + B`. En `Debug/syscfg/ti_msp_dl_config.h` aparecen las macros del ADC:

  ```C
  #define ADC12_0_INST                    ADC0
  #define ADC12_0_INST_IRQHandler         ADC0_IRQHandler
  #define ADC12_0_INST_INT_IRQN           (ADC0_INT_IRQn)
  #define ADC12_0_ADCMEM_0                DL_ADC12_MEM_IDX_0
  #define ADC12_0_ADCMEM_0_REF_VOLTAGE_V  3.3
  #define DMA_CH0_CHAN_ID                 (0)      // Solo en los ejemplos con DMA
  ```

  Y en `ti_msp_dl_config.c`, la inicialización. Esta es la de `ADC_DMA`, resumida y con comentarios añadidos:

  ```C
  static const DL_ADC12_ClockConfig gADC12_0ClockConfig = {
      .clockSel    = DL_ADC12_CLOCK_ULPCLK,
      .divideRatio = DL_ADC12_CLOCK_DIVIDE_8,                  // 32 MHz → 4 MHz
      .freqRange   = DL_ADC12_CLOCK_FREQ_RANGE_24_TO_32,       // Reloj antes de dividir
  };

  SYSCONFIG_WEAK void SYSCFG_DL_ADC12_0_init(void)
  {
      DL_ADC12_setClockConfig(ADC12_0_INST, (DL_ADC12_ClockConfig *) &gADC12_0ClockConfig);
      DL_ADC12_initSingleSample(ADC12_0_INST,
          DL_ADC12_REPEAT_MODE_ENABLED, /* ... */ DL_ADC12_SAMP_CONV_RES_12_BIT, /* ... */);
      DL_ADC12_configConversionMem(ADC12_0_INST, ADC12_0_ADCMEM_0,
          DL_ADC12_INPUT_CHAN_2, DL_ADC12_REFERENCE_VOLTAGE_VDDA, /* ... */);
      DL_ADC12_setSampleTime0(ADC12_0_INST, 40);               // 40 ciclos de 4 MHz = 10 µs

      DL_ADC12_enableDMA(ADC12_0_INST);
      DL_ADC12_setDMASamplesCnt(ADC12_0_INST, 1);
      DL_ADC12_enableDMATrigger(ADC12_0_INST, (DL_ADC12_DMA_MEM0_RESULT_LOADED));
      DL_ADC12_enableInterrupt(ADC12_0_INST, (DL_ADC12_INTERRUPT_DMA_DONE));

      DL_ADC12_enableConversions(ADC12_0_INST);                // ENC = 1
  }
  ```

  Los 40 ciclos son los calculados a mano. El pin `PA25` no aparece en `SYSCFG_DL_GPIO_init()`: un pin sin función digital asignada ya está en modo analógico.

## 6. Conexiones Físicas

  ```
  3V3 ────┐
         ┌┴┐
         │ │◄──── PA25      El cursor (terminal central) va al pin del ADC
         └┬┘ 10 kΩ
  GND ────┘
  ```

  | Potenciómetro | `ADC_Polling`, `ADC_Interrupt`, `ADC_DMA` | `ADC_DMA_Multichannel` |
  |---|---|---|
  | Un extremo | `3V3` | `3V3` (los tres) |
  | Cursor | `PA25` | `PA25`, `PA24` y `PA22` (uno a cada pin) |
  | Otro extremo | `GND` | `GND` (los tres) |

  La terminal usa el propio **cable USB-C** de la placa: no hay que conectar nada más (ver el [UART](/PerifericosBasicos/UART/README.md#5-conexiones-físicas)).

  >[!Note]
  >Un pin del ADC **sin conectar** no lee 0: queda flotando y da valores que cambian solos. Si solo tienes un potenciómetro, une los otros dos canales a `GND` o a `3V3`.

# Funciones Comunes
Este código es **igual en los cuatro ejemplos**. Dentro de `main.c`, el orden es: 1) estas definiciones y prototipos, 2) el código del ejemplo que elijas (con su `main()`) y 3) las funciones comunes. Al principio:

```C
#include "ti_msp_dl_config.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>

#define DELAY_MS(ms)     delay_cycles((CPUCLK_FREQ / 1000) * (ms))
#define ADC_MAX_VALUE    4095U   /* 2^12 - 1 */
#define ADC_VREF_MV      3300U   /* Tensión del pin 3V3. Mídela con un multímetro y ajústala */

static void UART_Printf(const char *fmt, ...);
static uint32_t ADC_ToMillivolts(uint32_t raw);
```

Y estas funciones, al final:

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

/* Igual que printf(), pero por UART_0. No llamar desde una ISR: el buffer es compartido.
 * Los "..." y va_list permiten pasarle cualquier número de datos, como a printf(). */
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

/* Convierte una lectura de 12 bits (0 a 4095) a milivoltios */
static uint32_t ADC_ToMillivolts(uint32_t raw)
{
    return raw * ADC_VREF_MV / ADC_MAX_VALUE;
}
```

- **`UART_Printf()`** es la del [tutorial de I2C](/PerifericosBasicos/I2C/README.md#tiempo-y-mensajes-millis-y-uart_printf), y se apoya en la `UART_Transmit()` del [tutorial de UART](/PerifericosBasicos/UART/README.md#funciones-auxiliares-uart_transmit-y-uart_receive).
- **`ADC_ToMillivolts()`** trabaja con enteros, porque el Cortex-M0+ no tiene unidad de punto flotante. Primero multiplica y después divide: al revés, el resultado sería casi siempre 0.

# Ejemplo 1: Polling
La CPU inicia la conversión y **espera** el resultado. Es la opción más sencilla y suele bastar para leer un potenciómetro o un sensor lento.

## Código de `ADC_Polling`

```C
static uint16_t ADC_Read(ADC12_Regs *adc);

int main(void)
{
    SYSCFG_DL_init();
    UART_Printf("\r\n=== ADC por polling (PA25) ===\r\n");

    while (1)
    {
        uint16_t ADC_VAL = ADC_Read(ADC12_0_INST);

        UART_Printf("ADC: %4u | %4lu mV\r\n", ADC_VAL, (unsigned long)ADC_ToMillivolts(ADC_VAL));
        DELAY_MS(500);
    }
}

/**
  * @brief  Hace una conversión y espera el resultado (unos 10 µs).
  * @param  adc: ADC a usar (ADC12_0_INST).
  * @retval Lectura de 12 bits, de 0 a 4095.
  */
static uint16_t ADC_Read(ADC12_Regs *adc)
{
    /* Borra la bandera de la conversión anterior: si no, el while de abajo no esperaría */
    DL_ADC12_clearInterruptStatus(adc, DL_ADC12_INTERRUPT_MEM0_RESULT_LOADED);

    DL_ADC12_enableConversions(adc);   /* El ADC se deshabilita solo tras cada conversión */
    DL_ADC12_startConversion(adc);

    while (!DL_ADC12_getRawInterruptStatus(adc, DL_ADC12_INTERRUPT_MEM0_RESULT_LOADED));

    return DL_ADC12_getMemResult(adc, DL_ADC12_MEM_IDX_0);
}
```

## Explicación de `ADC_Polling`
`ADC_Read()` reúne los cuatro pasos de la HAL:

| Paso | STM32 HAL | Aquí |
|---|---|---|
| Iniciar | `HAL_ADC_Start()` | `DL_ADC12_enableConversions()` + `DL_ADC12_startConversion()` |
| Esperar | `HAL_ADC_PollForConversion()` | `while` sobre la bandera de `MEM0` |
| Leer | `HAL_ADC_GetValue()` | `DL_ADC12_getMemResult()` |
| Parar | `HAL_ADC_Stop()` | No hace falta: el ADC se deshabilita solo |

No hay que activar la interrupción en SysConfig: `DL_ADC12_getRawInterruptStatus()` lee la bandera aunque la interrupción esté deshabilitada.

## La trampa del bit BUSY
Parece más natural esperar a que el ADC deje de estar ocupado:

```C
DL_ADC12_startConversion(adc);
while (DL_ADC12_getStatus(adc) & DL_ADC12_STATUS_CONVERSION_ACTIVE);   /* ❌ No es fiable */
```

Con `Power Down Mode` en `Auto`, el ADC necesita unos microsegundos para despertar y **durante ese tiempo `BUSY` vale 0**. El `while` termina antes de que empiece la conversión y lees el resultado **anterior**. La bandera de `MEM0` no tiene ese problema: solo se activa cuando hay un resultado nuevo.

# Ejemplo 2: Interrupción
La CPU inicia la conversión y **sigue trabajando**. Cuando el resultado está listo, el ADC genera una interrupción.

## Código de `ADC_Interrupt`

```C
static void ADC_Start_IT(ADC12_Regs *adc);
static void ADC_ConvCpltCallback(ADC12_Regs *adc);

static volatile uint16_t ADC_VAL;             /* La escribe la ISR */
static volatile bool     adc_ready = false;   /* true: hay un resultado nuevo */

int main(void)
{
    SYSCFG_DL_init();
    UART_Printf("\r\n=== ADC por interrupcion (PA25) ===\r\n");

    NVIC_EnableIRQ(ADC12_0_INST_INT_IRQN);
    ADC_Start_IT(ADC12_0_INST);

    while (1)
    {
        if (adc_ready)
        {
            adc_ready = false;
            UART_Printf("ADC: %4u | %4lu mV\r\n", ADC_VAL, (unsigned long)ADC_ToMillivolts(ADC_VAL));
            DELAY_MS(500);
            ADC_Start_IT(ADC12_0_INST);       /* Siguiente conversión */
        }

        /* Mientras el ADC convierte, aquí la CPU puede hacer otras tareas */
    }
}

/* Inicia una conversión y regresa sin esperar. Equivale a HAL_ADC_Start_IT() */
static void ADC_Start_IT(ADC12_Regs *adc)
{
    DL_ADC12_enableConversions(adc);
    DL_ADC12_startConversion(adc);
}

void ADC12_0_INST_IRQHandler(void)
{
    switch (DL_ADC12_getPendingInterrupt(ADC12_0_INST))   /* Leerlo borra la bandera */
    {
        case DL_ADC12_IIDX_MEM0_RESULT_LOADED:
            ADC_ConvCpltCallback(ADC12_0_INST);
            break;
        default:
            break;
    }
}

/* Hace el papel de HAL_ADC_ConvCpltCallback(). Se ejecuta dentro de la ISR */
static void ADC_ConvCpltCallback(ADC12_Regs *adc)
{
    ADC_VAL   = DL_ADC12_getMemResult(adc, DL_ADC12_MEM_IDX_0);
    adc_ready = true;
}
```

## Explicación de `ADC_Interrupt`
- **`NVIC_EnableIRQ()`** es obligatorio. SysConfig habilita la interrupción en el ADC, pero no en el NVIC.
- **`DL_ADC12_getPendingInterrupt()`** devuelve la interrupción pendiente y **borra su bandera**. No hay que limpiarla aparte.
- **`volatile`** en las dos variables: las cambia la ISR y las lee `main()`. Sin él, el compilador podría suponer que no cambian.
- **El *callback* solo guarda el dato.** La versión STM32 transmite por UART dentro del *callback*, lo que mantiene la CPU en la ISR unos 2 ms por mensaje. Aquí lo hace el bucle principal cuando ve `adc_ready`.

>[!Tip]
>`DELAY_MS(500)` bloquea el bucle y solo está para que la terminal se pueda leer. Si tu programa hace otras tareas, sustitúyelo por el `millis()` del [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md#contador-de-milisegundos-con-systick).

# Ejemplo 3: DMA Circular
El ADC convierte **sin parar** y el DMA copia cada resultado en un buffer de 64 muestras. Al llegar al final vuelve al principio, como el modo `Circular` de STM32. La CPU solo interviene una vez por bloque.

```
ADC ──► MEMRES0 ──► DMA ──► ADC_VAL[0], [1], [2] … [63]
                              ▲                      │
                              └──── vuelve solo ─────┘──► interrupción DMA_DONE
```

## Código de `ADC_DMA`

```C
#define ADC_BUF_LEN   64U   /* Muestras por bloque */

static void ADC_Start_DMA(ADC12_Regs *adc, volatile uint16_t *data, uint16_t size);

static volatile uint16_t ADC_VAL[ADC_BUF_LEN];   /* Lo escribe el DMA */
static volatile uint32_t blocks = 0;             /* Bloques completados. Lo incrementa la ISR */

int main(void)
{
    SYSCFG_DL_init();
    UART_Printf("\r\n=== ADC con DMA circular (PA25) ===\r\n");

    NVIC_EnableIRQ(ADC12_0_INST_INT_IRQN);
    ADC_Start_DMA(ADC12_0_INST, ADC_VAL, ADC_BUF_LEN);   /* Una sola vez: después sigue solo */

    while (1)
    {
        DELAY_MS(500);

        uint32_t sum = 0;
        for (uint32_t i = 0; i < ADC_BUF_LEN; i++) sum += ADC_VAL[i];
        uint32_t average = sum / ADC_BUF_LEN;

        UART_Printf("ADC: %4lu | %4lu mV | bloques: %lu\r\n", (unsigned long)average,
                    (unsigned long)ADC_ToMillivolts(average), (unsigned long)blocks);
    }
}

void ADC12_0_INST_IRQHandler(void)
{
    switch (DL_ADC12_getPendingInterrupt(ADC12_0_INST))
    {
        case DL_ADC12_IIDX_DMA_DONE:
            DL_ADC12_enableDMA(ADC12_0_INST);   /* Sin esto, solo se llenaría un bloque */
            blocks++;
            break;
        default:
            break;
    }
}

/**
  * @brief  Prepara el DMA e inicia el ADC. No espera. Equivale a HAL_ADC_Start_DMA().
  * @param  adc:  ADC a usar (ADC12_0_INST).
  * @param  data: destino de las muestras. Debe ser global o static.
  * @param  size: número de muestras.
  */
static void ADC_Start_DMA(ADC12_Regs *adc, volatile uint16_t *data, uint16_t size)
{
    DL_DMA_setSrcAddr(DMA, DMA_CH0_CHAN_ID, DL_ADC12_getMemResultAddress(adc, DL_ADC12_MEM_IDX_0));
    DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)data);
    DL_DMA_setTransferSize(DMA, DMA_CH0_CHAN_ID, size);
    DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);

    DL_ADC12_enableDMA(adc);            /* El ADC lo desactiva al terminar cada bloque */
    DL_ADC12_enableConversions(adc);
    DL_ADC12_startConversion(adc);
}
```

## Explicación de `ADC_DMA`
- **`ADC_Start_DMA()`** hace el papel de `HAL_ADC_Start_DMA()`. Indica al DMA de dónde lee, dónde escribe y cuántas muestras copia; después arranca el ADC.
- **El promedio reduce el ruido.** Al sumar 64 muestras, las pequeñas variaciones se compensan y la lectura baila mucho menos que en los ejemplos anteriores.
- **`main()` lee el buffer mientras el DMA escribe.** Para un promedio no importa: cada posición contiene siempre una muestra completa, sea del bloque actual o del anterior. Si necesitas 64 muestras **seguidas** (para analizar una onda, por ejemplo), usa dos buffers (ver [Próximas Implementaciones](#próximas-implementaciones)).
- **`blocks`** cuenta los bloques completados y demuestra que el DMA sigue funcionando mientras la CPU está en `DELAY_MS()`.

## El DMA circular no se rearma solo
`Repeat Single` hace que **el DMA** recargue las direcciones y el tamaño al terminar cada bloque. Pero en ese momento **el ADC** borra su propio bit `DMAEN` y deja de pedir transferencias. Por eso la ISR llama a `DL_ADC12_enableDMA()`.

| Quién | Bit | Al completar un bloque |
|---|---|---|
| DMA | `DMAEN` de `DMACTL` | Sigue activo con `Repeat Single` |
| ADC | `DMAEN` de `CTL2` | **Se borra siempre** |

>[!Warning]
>Los dos bits se llaman igual, y es fácil revisar solo el del DMA. Si falta la llamada en la ISR, se llena un único bloque: el contador `blocks` (`bloques` en la terminal) se queda en `1` y la lectura no cambia al girar el potenciómetro.

# Ejemplo 4: Multicanal con DMA
El ADC lee tres canales seguidos y el DMA copia los tres resultados al terminar la secuencia. La CPU recibe **una sola interrupción** con todos los datos listos.

```
PA25 ─► MEMRES0 ─┐
PA24 ─► MEMRES1 ─┼─► (MEM2 lista) ─► DMA ─► ADC_VAL[0], [1], [2] ─► DMA_DONE
PA22 ─► MEMRES2 ─┘
```

## Código de `ADC_DMA_Multichannel`

```C
#define ADC_CHANNELS   3U

static void ADC_Start_DMA(ADC12_Regs *adc, volatile uint16_t *data, uint16_t size);

static volatile uint16_t ADC_VAL[ADC_CHANNELS];   /* [0] = PA25, [1] = PA24, [2] = PA22 */
static volatile bool     adc_ready = false;       /* true: los tres canales están listos */

int main(void)
{
    SYSCFG_DL_init();
    UART_Printf("\r\n=== ADC multicanal con DMA (PA25, PA24, PA22) ===\r\n");

    NVIC_EnableIRQ(ADC12_0_INST_INT_IRQN);
    ADC_Start_DMA(ADC12_0_INST, ADC_VAL, ADC_CHANNELS);

    while (1)
    {
        if (adc_ready)
        {
            adc_ready = false;
            UART_Printf("PA25: %4lu mV | PA24: %4lu mV | PA22: %4lu mV\r\n",
                        (unsigned long)ADC_ToMillivolts(ADC_VAL[0]),
                        (unsigned long)ADC_ToMillivolts(ADC_VAL[1]),
                        (unsigned long)ADC_ToMillivolts(ADC_VAL[2]));
            DELAY_MS(500);
            ADC_Start_DMA(ADC12_0_INST, ADC_VAL, ADC_CHANNELS);   /* Siguiente secuencia */
        }

        /* Mientras tanto, aquí la CPU puede hacer otras tareas */
    }
}

void ADC12_0_INST_IRQHandler(void)
{
    switch (DL_ADC12_getPendingInterrupt(ADC12_0_INST))
    {
        case DL_ADC12_IIDX_DMA_DONE:
            adc_ready = true;
            break;
        default:
            break;
    }
}

/* ADC_Start_DMA(): igual que en ADC_DMA */
```

## Explicación de `ADC_DMA_Multichannel`
- **El orden lo fijan los `MEMCTL`**, no el número de canal: `ADC_VAL[0]` es siempre `MEM0` (`PA25`).
- **La secuencia se inicia en cada vuelta.** `ADC_Start_DMA()` recarga también el DMA, así que cada lectura empieza en `ADC_VAL[0]` y los canales no se pueden desordenar.
- **Los tres valores son de la misma secuencia.** El buffer no cambia hasta la siguiente llamada a `ADC_Start_DMA()`, y `main()` puede leerlo sin prisa.
- **Las lecturas son seguidas, no simultáneas**: entre un canal y el siguiente pasan unos 11,5 µs. Para medir dos señales en el mismo instante hay que usar `ADC0` y `ADC1` a la vez.

>[!Tip]
>Para añadir un canal, cambia cinco cosas: `Conversion End Address`, el `Input Channel` de la nueva memoria, `DMA Samples Count`, la memoria de `Enable DMA Triggers` (siempre la última) y `ADC_CHANNELS` en el código.

# Comparación de los Métodos

| Característica | Polling | Interrupción | DMA |
|---|---|---|---|
| Durante la conversión, la CPU… | Espera | Sigue trabajando | Sigue trabajando |
| Interrupciones | Ninguna | Una por lectura | Una por bloque o secuencia |
| Dificultad | Baja | Media | Alta |
| Úsalo para | Lecturas esporádicas de un canal | Lecturas periódicas con otras tareas en marcha | Muestreo continuo o varios canales |

A 87 000 muestras por segundo, una interrupción por lectura dejaría a la CPU unos 370 ciclos entre una y otra. Con bloques de 64 muestras son unos 23 500.

# Cargar el Programa en la Placa
Compila el proyecto en CCS (`Ctrl + B`) y grábalo con OpenOCD desde la carpeta del proyecto ([cómo encontrarla](/PerifericosBasicos/HelloWorld/README.md#1-importar-el-proyecto-base)):

```bash
openocd -f interface/cmsis-dap.cfg -c "cmsis-dap vid_pid 0x1a86 0x8012" \
        -c "adapter speed 1000" -f target/ti_mspm0.cfg \
        -c "program Debug/ADC_Polling.out verify reset exit"
```

Para los otros ejemplos, cambia el nombre por `ADC_Interrupt`, `ADC_DMA` o `ADC_DMA_Multichannel`. Abre la terminal **antes** de grabar para no perderte el mensaje de inicio:

```bash
picocom -b 115200 /dev/ttyUSB0
```

>[!Tip]
>Con el programa detenido en GDB, `print ADC_VAL` muestra la última lectura en `ADC_Interrupt` y el buffer completo en los ejemplos con DMA.

>[!Caution]
>**No mantengas pulsado el botón de `PA18` al grabar, al pulsar `NRST` ni al conectar la placa**: arrancaría el *bootloader* en lugar de tu programa (ver el [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md#cargar-el-programa-en-la-placa)).

# ¿Por qué funciona así?

- **El potenciómetro no depende de la referencia, los milivoltios sí.** El potenciómetro y el ADC usan los mismos 3,3 V: si la tensión baja, bajan los dos y la lectura de 0 a 4095 no cambia. Para saber su posición, usa la lectura directa y no los milivoltios.
- **Las lecturas bailan unas pocas unidades.** Es normal: cada unidad son solo 0,8 mV, menos que el ruido de una protoboard. Se reduce con un promedio o con un condensador de 100 nF entre el pin y GND.
- **El ADC puede promediar por su cuenta.** Con `Configure Hardware Average` en SysConfig y `Averaging Mode` en la memoria, hace hasta 128 conversiones y entrega el promedio como una sola lectura. El código no cambia, solo tarda más.
- **El DMA usa la bandera del ADC, no la CPU.** `DMA_CH0` está conectado al evento de `ADC0` por hardware. El programa solo lo configura.
- **Una lectura aislada puede fallar.** La errata `ADC_ERR_06` describe saltos de 64 unidades en aproximadamente 1 de cada 24 millones de conversiones a 0 °C. En un promedio de 64 muestras se quedan en 1 unidad. No tomes una decisión crítica con una sola lectura.
- **Los 32 MHz evitan un problema.** Si subes la CPU por encima de la velocidad de `ULPCLK`, consulta la errata `DMA_ERR_01`: la CPU y el DMA pueden interferir al acceder a la vez a ciertos periféricos.

# Equivalencia con STM32 HAL

| STM32 HAL | MSPM0 DriverLib | Nota |
|---|---|---|
| `ADC1`, `IN0` (`PA0`) | `ADC0`, canal 2 (`PA25`) | |
| `hadc1` | `ADC12_0_INST` | Puntero a los registros (`ADC12_Regs *`) |
| `Rank 1`, `Rank 2`… | `ADC Conversion Memory 0`, `1`… | Cada una con su propio resultado |
| `Scan Conversion Mode` | `Conversion Mode` = `Sequence` | |
| `Continuous Conversion Mode` | `Enable Repeat Mode` | |
| `Sampling Time` en ciclos | `Desired Sample Time 0` en segundos | |
| `HAL_ADC_Start(&hadc1)` | `DL_ADC12_enableConversions()` + `DL_ADC12_startConversion()` | Las dos en cada conversión |
| `HAL_ADC_PollForConversion(&hadc1, 1000)` | `while (!DL_ADC12_getRawInterruptStatus(...))` | Sin tiempo máximo |
| `HAL_ADC_GetValue(&hadc1)` | `DL_ADC12_getMemResult(ADC12_0_INST, DL_ADC12_MEM_IDX_0)` | Se indica la memoria |
| `HAL_ADC_Stop(&hadc1)` | `DL_ADC12_disableConversions()` | Solo hace falta en modo repetido |
| `HAL_ADC_Start_IT(&hadc1)` | `ADC_Start_IT(ADC12_0_INST)` (propia) | |
| `HAL_ADC_ConvCpltCallback()` | `ADC_ConvCpltCallback()` (propia) | La llama nuestra ISR |
| `HAL_ADC_Start_DMA(&hadc1, buf, n)` | `ADC_Start_DMA(ADC12_0_INST, buf, n)` (propia) | |
| DMA en modo `Circular` | `Transfer Mode` = `Repeat Single` | Solo en los canales 0 a 2 |
| `DMA Continuous Requests` | `DL_ADC12_enableDMA()` en cada `DMA_DONE` | En MSPM0 lo hace el programa |

# Resultado Esperado

Los valores numéricos son de ejemplo, con el potenciómetro cerca del centro.

**`ADC_Polling`** y **`ADC_Interrupt`** muestran una línea cada medio segundo:

```
=== ADC por polling (PA25) ===
ADC: 2048 | 1650 mV
ADC: 2051 | 1652 mV
ADC: 2047 | 1649 mV
```

**`ADC_DMA`** muestra el promedio y el número de bloques, que aumenta en unos 700 por línea:

```
=== ADC con DMA circular (PA25) ===
ADC: 2049 | 1651 mV | bloques: 680
ADC: 2049 | 1651 mV | bloques: 1365
ADC: 2048 | 1650 mV | bloques: 2050
```

**`ADC_DMA_Multichannel`**, con un potenciómetro en el centro, otro al mínimo y otro al máximo:

```
=== ADC multicanal con DMA (PA25, PA24, PA22) ===
PA25: 1651 mV | PA24:    2 mV | PA22: 3298 mV
```

Al girar un potenciómetro de un extremo a otro, la lectura recorre de forma continua de 0 a 4095. Es normal que no llegue exactamente a los extremos.

**Si algo falla**

| Síntoma | Causa probable | Qué revisar |
|---|---|---|
| La lectura cambia sola y no responde al potenciómetro | El pin está flotando | Que el cursor vaya a `PA25` |
| Siempre 0 o siempre 4095 | Un extremo del potenciómetro sin conectar, o el cursor en un extremo | `3V3`, `GND` y el terminal central |
| La lectura va al revés | Extremos intercambiados | Intercambia `3V3` y `GND` en el potenciómetro |
| Los milivoltios no coinciden con el multímetro | La referencia no es exactamente 3,3 V | Mide `3V3` y ajusta `ADC_VREF_MV` |
| Solo funciona la primera lectura | Falta habilitar el ADC antes de cada conversión | [Habilitar antes de cada conversión](#habilitar-antes-de-cada-conversión) |
| Cada lectura muestra el valor anterior | Se espera al bit `BUSY` | [La trampa del bit BUSY](#la-trampa-del-bit-busy) |
| Solo aparece el mensaje de inicio en `ADC_Interrupt` o `ADC_DMA_Multichannel` | La ISR no se ejecuta | `NVIC_EnableIRQ()` y `Enable Interrupts` |
| En `ADC_DMA`, `bloques` se queda en 1 | El ADC no se rearma | `DL_ADC12_enableDMA()` en la ISR |
| En `ADC_DMA`, `bloques` se queda en 0 | El DMA no recibe avisos | `DMA Samples Count` y `Enable DMA Triggers` |
| Un canal cambia al mover el potenciómetro de otro | Muestreo corto para la resistencia de la señal | [Tiempo de muestreo](#b-tiempo-de-muestreo) |
| `PA24` y `PA22` dan valores sin sentido, y `PA25` es correcto | El DMA avanza 2 bytes en lugar de 4 | `Source Length` = `Word (4 Bytes)` |
| `use of undeclared identifier 'ADC12_0_INST'` | El `Name` del módulo no es `ADC12_0` | [Paso 2](#2-configurar-el-adc) |
| La terminal no muestra nada o muestra caracteres extraños | Configuración del puerto serie | [Guía de UART](/PerifericosBasicos/UART/README.md#resultado-esperado) |

# Estructura del Directorio

```
ADC/
├── README.md
├── ADC_Polling/             # Un canal, esperando el resultado (próximamente)
├── ADC_Interrupt/           # Un canal, con interrupción y callback (próximamente)
├── ADC_DMA/                 # Un canal, buffer circular de 64 muestras (próximamente)
└── ADC_DMA_Multichannel/    # Tres canales con un solo arranque (próximamente)
```

# Próximas Implementaciones
- **Servo con potenciómetro**: usar la lectura para mover el servo del [tutorial de PWM](/PerifericosBasicos/PWM/README.md), como en la [versión STM32](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/ServomotorPotentiometer).
- **Muestreo a frecuencia exacta**: iniciar cada conversión con el evento de un timer, sin que intervenga la CPU.
- **Doble buffer** (*ping-pong*): procesar un bloque mientras el DMA llena el otro.
- **Sensor de temperatura interno** del chip.
- **Referencia interna de 2,5 V** (`VREF`), para que los milivoltios no dependan de la alimentación.

# Referencias
- [MSPM0 G-Series Technical Reference Manual (SLAU846)](https://www.ti.com/lit/ug/slau846/slau846.pdf), capítulo *ADC* (secciones *Conversion Modes*, *DMA and FIFO Operation* y *Status Register*) y capítulo *DMA* (*Repeated Single Transfer*).
- [MSPM0G3507 Datasheet (SLASEX6)](https://www.ti.com/lit/ds/symlink/mspm0g3507.pdf), tabla de pines del VQFN-32, sección *ADC* y *Typical Connection Diagram* (fórmulas del tiempo de muestreo).
- [Erratas del MSPM0G3x0x (SLAZ742)](https://www.ti.com/lit/pdf/SLAZ742), entradas `ADC_ERR_06` y `DMA_ERR_01`.
- Documentación de DriverLib (incluida en el SDK): `~/ti/mspm0_sdk_2_12_00_08/docs/english/driverlib/mspm0g1x0x_g3x0x_api_guide/`, módulos ADC12 y DMA.
- Ejemplos del SDK (son para la LaunchPad: copia la lógica, no los pines): `examples/nortos/LP_MSPM0G3507/driverlib/adc12_single_conversion`, `adc12_sequence_conversion` y `adc12_max_freq_dma`.
- [Versión STM32 de este tutorial (ADC)](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/ADC).

# Licencia
Este proyecto está bajo la licencia MIT. Consulta el archivo [LICENSE](/LICENSE) para más detalles.
