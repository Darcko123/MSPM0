# Comunicación UART en MSPM0

[![License](https://img.shields.io/badge/License-MIT-blue.svg)](https://opensource.org/licenses/MIT)
[![MSPM0](https://img.shields.io/badge/Platform-MSPM0G3507-red)](https://www.ti.com/product/MSPM0G3507)
[![SDK](https://img.shields.io/badge/MSPM0_SDK-2.12.00.08-lightgrey)](https://www.ti.com/tool/MSPM0-SDK)
[![UART](https://img.shields.io/badge/Protocol-UART-yellow)](https://es.wikipedia.org/wiki/Universal_Asynchronous_Receiver-Transmitter)

## Índice
- [Comunicación UART en MSPM0](#comunicación-uart-en-mspm0)
  - [Índice](#índice)
  - [Introducción](#introducción)
  - [¿Qué es el UART y para qué sirve?](#qué-es-el-uart-y-para-qué-sirve)
  - [Características Principales](#características-principales)
  - [Componentes Requeridos](#componentes-requeridos)
- [UART en MSPM0](#uart-en-mspm0)
  - [La trama UART](#la-trama-uart)
  - [Cálculo del baud rate](#cálculo-del-baud-rate)
- [Configuración del Proyecto en CCS](#configuración-del-proyecto-en-ccs)
  - [1. Crear el Proyecto](#1-crear-el-proyecto)
  - [2. Configurar el UART](#2-configurar-el-uart)
  - [3. Configurar el LED](#3-configurar-el-led)
  - [4. Generar el Código](#4-generar-el-código)
  - [5. Conexiones Físicas](#5-conexiones-físicas)
  - [6. Terminal Serial](#6-terminal-serial)
- [Modo Bloqueante (Polling)](#modo-bloqueante-polling)
  - [Funciones de DriverLib](#funciones-de-driverlib)
  - [La trampa de `transmitDataBlocking()` y el bit BUSY](#la-trampa-de-transmitdatablocking-y-el-bit-busy)
  - [Funciones auxiliares `UART_Transmit()` y `UART_Receive()`](#funciones-auxiliares-uart_transmit-y-uart_receive)
  - [Estructura del Ejemplo de Transmisión](#estructura-del-ejemplo-de-transmisión)
  - [Transmisión Básica](#transmisión-básica)
  - [Transmisión de Números](#transmisión-de-números)
  - [Transmisión de Datos con Casteo](#transmisión-de-datos-con-casteo)
  - [Transmisión con Colores en Terminal](#transmisión-con-colores-en-terminal)
  - [Recepción Bloqueante](#recepción-bloqueante)
- [Cargar el Programa en la Placa](#cargar-el-programa-en-la-placa)
- [¿Por qué funciona así?](#por-qué-funciona-así)
- [Equivalencia con STM32 HAL](#equivalencia-con-stm32-hal)
- [Resultado Esperado](#resultado-esperado)
- [Estructura del Directorio](#estructura-del-directorio)
- [Próximas Implementaciones](#próximas-implementaciones)
- [Referencias](#referencias)
- [Licencia](#licencia)

## Introducción
Este tutorial implementa la comunicación **UART (Universal Asynchronous Receiver/Transmitter)** en la **WeAct MSPM0G3507 Core Board** en **modo bloqueante** (*polling*): la CPU espera dentro de cada función hasta que el byte se envía o se recibe.

Es la versión MSPM0 de la sección de modo bloqueante del [tutorial de UART en STM32](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/UART), con los mismos ejemplos:
- **Transmisión** (`UART_SendData_Polling`): texto fijo, números, casteo y colores ANSI.
- **Recepción** (`UART_Receive`): eco de bloques de 5 bytes, invirtiendo el LED azul en cada bloque.

>[!Note]
>El proyecto `UART_SendData_Polling` está en el repositorio. `UART_Receive` todavía no: su código completo está en este tutorial, y puedes crearlo siguiendo los mismos pasos.

La diferencia principal es que DriverLib trabaja **byte a byte**: no existe un `HAL_UART_Transmit(&huart, buffer, tamaño, timeout)`. Para que el código de aplicación se lea igual que en STM32, se escriben dos funciones auxiliares, `UART_Transmit()` y `UART_Receive()`, que recorren el buffer.

>[!Tip]
>Este tutorial parte del [Blink](/PerifericosBasicos/HelloWorld/README.md). Si no lo has hecho, empieza por ahí: aquí no se repiten la creación del proyecto, el IOMUX ni `delay_cycles()`.

## ¿Qué es el UART y para qué sirve?
El **UART** es el periférico que envía y recibe datos **bit a bit** por dos cables: uno para hablar (**TX**, *transmit*) y otro para escuchar (**RX**, *receive*). Es la forma más sencilla de que la placa "hable" con otro aparato.

Sirve sobre todo para mostrar mensajes en el PC y así saber qué está haciendo tu programa. También lo usan los módulos GPS y Bluetooth, y es una forma de conectar dos placas entre sí.

Como los PC actuales no tienen un puerto de este tipo, entre los dos se pone un **convertidor USB-serie**. La WeAct V1.0 **ya lleva uno** (el chip `CH340X`), así que basta con su cable USB-C. En el PC se abre un programa de **terminal serial**, una ventana que muestra lo que llega y envía lo que escribes.

**Pasos generales para usar el UART**
1. En SysConfig, añade un módulo `UART` y elige la velocidad (**baud rate**, en bits por segundo) y los pines ([paso 2](#2-configurar-el-uart)).
2. Conecta la placa al PC con el cable USB-C ([paso 5](#5-conexiones-físicas)).
3. Abre la terminal en el PC a **la misma velocidad** ([paso 6](#6-terminal-serial)).
4. En el código, llama a `SYSCFG_DL_init()` y envía los bytes con las funciones de este tutorial.

>[!Tip]
>Si algún término no te suena, búscalo en el [glosario](/PerifericosBasicos/README.md#glosario).

## Características Principales
- ✅ Configuración del módulo `UART` de SysConfig a 115200 baudios, 8N1.
- ✅ Cálculo de los divisores del baud rate (`IBRD` y `FBRD`) y del error.
- ✅ Transmisión bloqueante que aprovecha la FIFO de TX y espera la bandera **EOT** (*End of Transmission*), sin depender del bit `BUSY`.
- ✅ Recepción bloqueante con `DL_UART_Main_receiveDataBlocking()`.
- ✅ Funciones auxiliares `UART_Transmit()` y `UART_Receive()`, equivalentes a `HAL_UART_Transmit()` y `HAL_UART_Receive()`.
- ✅ Conversión de números a texto con `snprintf()` y colores en terminal con secuencias ANSI.
- ✅ Uso de la FIFO de recepción para no perder bytes mientras la CPU transmite.
- ✅ LED azul como indicador de cada transmisión.

## Componentes Requeridos
- [Code Composer Studio 12.8.1](https://www.ti.com/tool/CCSTUDIO) con TI Clang 3.2.2.LTS.
- [MSPM0 SDK 2.12.00.08](https://www.ti.com/tool/MSPM0-SDK) y [SysConfig 1.28.0](https://www.ti.com/tool/SYSCONFIG).
- Placa WeAct MSPM0G3507 Core Board V1.0 (MSPM0G3507SRHBR, VQFN-32).
- WCH-LinkE en modo DAP y [TI OpenOCD](https://www.ti.com/tool/download/CCSTUDIO-OPENOCD) 1.5.2 (igual que en el [Blink](/PerifericosBasicos/HelloWorld/README.md#cargar-el-programa-en-la-placa)).
- Un programa de terminal serial: `picocom` en Linux (`sudo apt install picocom`) o PuTTY en Windows.
- Cable USB-C **de datos**: alimenta la placa y lleva los mensajes al PC.

# UART en MSPM0

El MSPM0G3507 tiene cuatro UART: `UART0`, `UART1`, `UART2` y `UART3`. En este tutorial se usa **`UART0`** en los pines **`PA10` (TX)** y **`PA11` (RX)**, que en el VQFN-32 de la WeAct son los pines 14 y 15.

>[!Note]
>A diferencia del STM32F411, que solo tiene USART (UART con modo síncrono opcional), los UART del MSPM0 son solo asíncronos. Algunos son del tipo **UART Extend**, con funciones extra (LIN, IrDA, Manchester, *smart card*), y otros del tipo **UART Main**. Para una comunicación serie normal los dos se manejan con las mismas funciones `DL_UART_Main_*`.

## La trama UART
UART no tiene línea de reloj: emisor y receptor acuerdan de antemano la velocidad (**baud rate**) y el formato. En reposo la línea está en alto (`1`). Cada byte se envía así:

```
reposo  start  D0  D1  D2  D3  D4  D5  D6  D7  stop  reposo
 ‾‾‾‾‾‾\_____/‾‾‾\___/‾‾‾‾‾‾‾\___/‾‾‾\_______/‾‾‾‾‾‾‾‾‾‾‾‾
         0     ← 8 bits de datos, LSB primero →    1
```

Con el formato **8N1** (8 bits de datos, sin paridad, 1 bit de *stop*) cada byte ocupa **10 bits**. A 115200 baudios eso da:

$$t_{byte} = \frac{10}{115\,200} \approx 86{,}8\ \mu s \qquad\qquad 115\,200 / 10 = 11\,520\ \text{bytes/s}$$

Ese tiempo es el que la CPU pasa esperando por cada byte en modo bloqueante.

## Cálculo del baud rate
El UART divide su reloj (`BUSCLK`, 32 MHz) para generar el baud rate. Con **sobremuestreo** de 16× (cada bit se muestrea 16 veces para encontrar su centro), el divisor es:

$$BRD = \frac{f_{UARTCLK}}{OVS \times baud} = \frac{32\,000\,000}{16 \times 115\,200} = 17{,}3611$$

El divisor se guarda en dos registros:

| Registro | Qué guarda | Cálculo | Valor |
|---|---|---|---|
| `IBRD` | Parte entera | $\lfloor 17{,}3611 \rfloor$ | 17 |
| `FBRD` | Parte fraccionaria en 64avos (6 bits) | $\text{round}(0{,}3611 \times 64) = \text{round}(23{,}11)$ | 23 |

El baud rate real y el error quedan:

$$baud_{real} = \frac{32\,000\,000}{16 \times \left(17 + \frac{23}{64}\right)} = 115\,211{,}52 \qquad\qquad error = \frac{115\,211{,}52 - 115\,200}{115\,200} \approx 0{,}01\ \%$$

>[!Note]
>No hace falta hacer la cuenta: SysConfig la hace y muestra el resultado en `Calculated Baud Rate` y `Calculated Error (%)`. Es el equivalente al registro `BRR` de STM32 (mantisa + fracción de 4 bits), con la diferencia de que aquí la fracción tiene 6 bits. Como regla general, un error por debajo del 2 % es seguro.

# Configuración del Proyecto en CCS

Los dos ejemplos (`UART_SendData_Polling` y `UART_Receive`) usan la misma configuración, incluido el LED azul.

## 1. Crear el Proyecto
Sigue los pasos 1 a 4 del [Blink](/PerifericosBasicos/HelloWorld/README.md#configuración-del-proyecto-en-ccs) con estos nombres:

  | Elemento | Nombre original | Nombre nuevo |
  |---|---|---|
  | Proyecto | `empty_mspm0g3507_nortos_ticlang` | `UART_SendData_Polling` (o `UART_Receive`) |
  | Código fuente | `empty_mspm0g3507.c` | `main.c` |
  | Configuración | `empty_mspm0g3507.syscfg` | `UART_SendData_Polling.syscfg` (o `UART_Receive.syscfg`) |

  No te olvides de cambiar el encapsulado a **`VQFN-32(RHB)`** y de bajar la optimización a **`0`**.

  En `UART_SendData_Polling`, copia también [`ANSII_Codes.h`](/PerifericosBasicos/UART/UART_SendData_Polling/ANSII_Codes.h) a la carpeta del proyecto, junto a `main.c`: contiene los códigos de color para la terminal.

  >[!Tip]
  >¿Prefieres partir del proyecto ya hecho (`UART_SendData_Polling`)? Impórtalo como se explica en [Usar un proyecto ya hecho](/PerifericosBasicos/README.md#usar-un-proyecto-ya-hecho). Los pasos siguientes te servirán para entender su configuración.

## 2. Configurar el UART
  - En SysConfig, en la columna izquierda, busca `MSPM0 Driver Library` > `UART` y haz clic en `ADD`.
  - En `Name` escribe **`UART_0`**. Igual que con el GPIO, SysConfig forma las macros con este nombre: `UART_0_INST`, `GPIO_UART_0_TX_PIN`…
  - Deja `UART Profiles` en `Custom` y rellena `Basic Configuration` y `Advanced Configuration`:

  | Campo | Valor | Por qué |
  |---|---|---|
  | `Clock Source` | `BUSCLK` | 32 MHz |
  | `Clock Divider` | `Divide by 1` | Sin dividir el reloj |
  | `Target Baud Rate` | `115200` | El valor por defecto es `9600` |
  | `Word Length` | `8 bits` | Formato 8N1 |
  | `Parity` | `None` | |
  | `Stop Bits` | `One` | |
  | `HW Flow Control` | `Disable HW flow control` | Solo se usan TX y RX (sin `CTS`/`RTS`) |
  | `Communication Direction` | `TX and RX` | |
  | `Oversampling` | `16x` | El más tolerante al ruido y a la diferencia de reloj |
  | `Enable FIFOs` | ✅ | Guarda hasta 4 bytes recibidos mientras la CPU está ocupada. Por defecto viene desmarcado |
  | `Enable Interrupts` | Ninguna | El modo bloqueante no usa interrupciones |

  Comprueba los campos calculados:

  | Campo calculado | Valor esperado |
  |---|---|
  | `Calculated Clock Source` | `32.00 MHz` |
  | `Calculated Baud Rate` | `115211.52` |
  | `Calculated Error (%)` | `0.01` |

  - En `PinMux`, elige los pines:

  | Campo | Valor |
  |---|---|
  | `UART Peripheral` | `UART0` |
  | `TX Pin` | `PA10` (pin 14) |
  | `RX Pin` | `PA11` (pin 15) |

  >[!Note]
  >`PA10`/`PA11` son también los pines del *bootloader* (BSL) por UART, y los que la WeAct lleva a su convertidor USB-serie. No los cambies, o la terminal no recibirá nada.

  >[!Tip]
  >Igual que con el GPIO, usa siempre las macros (`UART_0_INST`) y no `UART0` directamente. Si mañana cambias de UART o de pines en SysConfig, el código sigue igual.

## 3. Configurar el LED
Añade el LED azul igual que en el [paso 5 del Blink](/PerifericosBasicos/HelloWorld/README.md#5-configurar-el-pin-del-led): un módulo `GPIO` llamado **`GPIO_LEDS`** con un pin llamado **`BLUE`** en `PA0`, como salida. SysConfig genera las macros `GPIO_LEDS_PORT` y `GPIO_LEDS_BLUE_PIN`. En el ejemplo de transmisión el LED se enciende con cada mensaje y en el de recepción cambia de estado con cada bloque recibido.

  | Campo | Valor | Por qué |
  |---|---|---|
  | `Direction` | `Output` | Es un LED |
  | `Initial Value` | `Set` | El LED es activo en bajo: arranca **apagado** |
  | `Assigned Port` | `PORTA` | |
  | `Assigned Pin` | `0` | `PA0` |

  Comprueba en el dibujo del chip que los pines 14 (`PA10`), 15 (`PA11`) y 1 (`PA0`) están en verde.

## 4. Generar el Código
Compila con `Ctrl + B`. En `Debug/syscfg/ti_msp_dl_config.h` aparecen las macros del UART:

  ```C
  #define UART_0_INST                         UART0
  #define UART_0_INST_FREQUENCY               32000000
  #define GPIO_UART_0_TX_PIN                  DL_GPIO_PIN_10
  #define GPIO_UART_0_RX_PIN                  DL_GPIO_PIN_11
  #define UART_0_BAUD_RATE                    (115200)
  #define UART_0_IBRD_32_MHZ_115200_BAUD      (17)
  #define UART_0_FBRD_32_MHZ_115200_BAUD      (23)
  ```

  Y en `ti_msp_dl_config.c`, la inicialización (comentarios simplificados):

  ```C
  SYSCONFIG_WEAK void SYSCFG_DL_GPIO_init(void)
  {
      DL_GPIO_initPeripheralOutputFunction(              // IOMUX: PA10 funciona como UART0_TX
          GPIO_UART_0_IOMUX_TX, GPIO_UART_0_IOMUX_TX_FUNC);
      DL_GPIO_initPeripheralInputFunction(               // IOMUX: PA11 funciona como UART0_RX
          GPIO_UART_0_IOMUX_RX, GPIO_UART_0_IOMUX_RX_FUNC);
      /* ... LED ... */
  }

  SYSCONFIG_WEAK void SYSCFG_DL_UART_0_init(void)
  {
      DL_UART_Main_setClockConfig(UART_0_INST, (DL_UART_Main_ClockConfig *) &gUART_0ClockConfig);
      DL_UART_Main_init(UART_0_INST, (DL_UART_Main_Config *) &gUART_0Config);   // 8N1, TX y RX

      DL_UART_Main_setOversampling(UART_0_INST, DL_UART_OVERSAMPLING_RATE_16X);
      DL_UART_Main_setBaudRateDivisor(UART_0_INST,
          UART_0_IBRD_32_MHZ_115200_BAUD, UART_0_FBRD_32_MHZ_115200_BAUD);      // 17 y 23

      DL_UART_Main_enableFIFOs(UART_0_INST);
      /* ... umbrales de las FIFO ... */

      DL_UART_Main_enable(UART_0_INST);
  }
  ```

  Fíjate en dos cosas:
  - `IBRD = 17` y `FBRD = 23`: los mismos valores que calculamos a mano.
  - Los pines no se configuran como GPIO (`initDigitalOutput`) sino como **función de periférico**: el IOMUX conecta `PA10` y `PA11` directamente al UART0. Es el equivalente a la *Alternate Function* de STM32.

## 5. Conexiones Físicas
Conecta el **cable USB-C** de la placa al PC. No hace falta nada más: dentro de la WeAct V1.0, `PA10` y `PA11` ya están unidos a un convertidor USB-serie `CH340X`.

  ```
  MSPM0G3507                     CH340X
  PA10 (TX) ────[470 Ω]────────► RX  ─┐
                                      ├── USB-C ──► PC (/dev/ttyUSB0 o COMx)
  PA11 (RX) ◄───[470 Ω]───────── TX  ─┘
  ```

  TX de un lado va a RX del otro: lo que uno transmite, el otro lo recibe.

**¿Y con un convertidor externo?** Solo hace falta si tu placa no lleva uno. En ese caso:

  | WeAct MSPM0G3507 | Convertidor USB-TTL |
  |---|---|
  | `PA10` (TX) | `RX` |
  | `PA11` (RX) | `TX` |
  | `GND` | `GND` |
  | — | `VCC` / `5V` ❌ **No conectar** |

  >[!Warning]
  >No lo conectes a la WeAct V1.0 mientras uses su USB-C: habría dos salidas (la del `CH340X` y la del convertidor) peleando por `PA11`.

  >[!Caution]
  >Usa un convertidor de **3,3 V**. Muchos (CH340, FT232) traen un *jumper* (un puente de plástico que se cambia de posición) para elegir entre 5 V y 3,3 V: ponlo en 3,3 V antes de conectar. `PA10` y `PA11` **no son tolerantes a 5 V** (en el MSPM0G3507 solo lo son `PA0` y `PA1`), así que un convertidor de 5 V puede dañar el pin RX.

  >[!Warning]
  >No conectes el `VCC` del convertidor si la placa ya tiene alimentación. El `GND` sí es obligatorio: sin tierra común, los niveles de la señal no tienen referencia y llegan caracteres basura.

## 6. Terminal Serial
Configura la terminal con los mismos parámetros que SysConfig: **115200 baudios, 8 bits, sin paridad, 1 bit de *stop*, sin control de flujo**.

**Linux (`picocom`)**
  - Conecta la placa y busca su puerto con `ls /dev/ttyUSB* /dev/ttyACM*` (o mira las últimas líneas de `sudo dmesg`). Suele ser `/dev/ttyUSB0`.
  - Abre la terminal:
    ```bash
    picocom -b 115200 /dev/ttyUSB0
    ```
  - Para salir: `Ctrl + A` y después `Ctrl + X`.

  >[!Note]
  >Si sale `Permission denied`, tu usuario no está en el grupo `dialout`. Añádelo con `sudo usermod -aG dialout $USER` y vuelve a iniciar sesión.

**Windows (PuTTY)**
  - Busca el puerto en `Administrador de dispositivos` > `Puertos (COM y LPT)` (por ejemplo, `COM5`).
  - En PuTTY elige `Connection type: Serial`, escribe el puerto en `Serial line` y `115200` en `Speed`.

# Modo Bloqueante (Polling)

En el modo bloqueante, las funciones de transmisión y recepción **no regresan** hasta terminar de enviar o recibir el dato. Durante esa espera la CPU no puede hacer otra cosa.

## Funciones de DriverLib
DriverLib ofrece cuatro formas de enviar y recibir un byte:

| Función | Qué hace | ¿Bloquea? |
|---|---|---|
| `DL_UART_Main_transmitDataBlocking(uart, dato)` | Espera hueco en la FIFO de TX, escribe el byte y espera a que el bit `BUSY` se limpie (⚠️ [ver la trampa](#la-trampa-de-transmitdatablocking-y-el-bit-busy)) | Sí |
| `DL_UART_Main_receiveDataBlocking(uart)` | Espera a que haya un byte en la FIFO de RX y lo devuelve | Sí, indefinidamente |
| `DL_UART_Main_transmitDataCheck(uart, dato)` | Escribe el byte si hay hueco en la FIFO; si no, devuelve `false` | No |
| `DL_UART_Main_receiveDataCheck(uart, &dato)` | Lee un byte si hay; si no, devuelve `false` | No |

Así están implementadas las dos bloqueantes en el SDK (`dl_uart.c`):

```C
uint8_t DL_UART_receiveDataBlocking(const UART_Regs *uart)
{
    while (DL_UART_isRXFIFOEmpty(uart)) {   // Espera a que llegue un byte
    };
    return DL_UART_receiveData(uart);       // Lo lee del registro RXDATA
}

void DL_UART_transmitDataBlocking(UART_Regs *uart, uint8_t data)
{
    while (DL_UART_isTXFIFOFull(uart)) {    // Espera hueco en la FIFO de TX
    };
    DL_UART_transmitData(uart, data);       // Escribe en el registro TXDATA
    while (DL_UART_isBusy(uart)) {          // Espera a que el bit BUSY se limpie
    };
}
```

>[!Note]
>`DL_UART_Main_transmitDataBlocking` es una macro que apunta a `DL_UART_transmitDataBlocking`. Las versiones `_Main_` existen para que el código se lea igual con cualquier tipo de UART.

En este tutorial se usa `receiveDataBlocking()` para recibir, pero **no** `transmitDataBlocking()` para transmitir, por lo que se explica a continuación.

## La trampa de `transmitDataBlocking()` y el bit BUSY
`transmitDataBlocking()` espera, después de cada byte, a que se limpie el bit `BUSY` del registro `STAT`. El problema es que `BUSY` no solo indica que se está transmitiendo. Según la documentación de DriverLib (`dl_uart.h`), se activa:

> *as soon as the transmit FIFO or TXDATA register becomes non-empty [...] **or if a receive data is currently ongoing***

Es decir, `BUSY` también se activa mientras el receptor está recibiendo un byte. Si el pin RX no tiene nada conectado (una placa sin convertidor, o RX asignado a un pin libre), la línea queda flotando o en bajo en lugar de en reposo (en alto). El receptor ve bits de *start* y *breaks* que no terminan, `BUSY` no se limpia nunca y el programa se queda atorado **después del primer byte**: en la terminal no aparece nada (o solo un carácter) y el LED nunca enciende.

Así se ve el problema al leer los registros con OpenOCD con el programa atorado:

| Registro | Valor | Significado |
|---|---|---|
| `STAT` | `0x41` | `BUSY = 1` con la FIFO de TX vacía (`TXFE = 1`): ya no hay nada que transmitir y aun así sigue ocupado |
| `RIS` | `0x582A` | Errores de *framing* y de *break* en RX: el receptor está viendo basura |
| `PC` | `DL_UART_transmitDataBlocking` | Atorado en el `while (DL_UART_isBusy(uart))` |

La solución es no depender de `BUSY` para transmitir, sino de la bandera **EOT** (*End of Transmission*) del registro de interrupciones crudas (`RIS`). EOT solo se activa cuando el último bit transmitido ha salido del registro de desplazamiento y la FIFO de TX está vacía; lo que pase en RX no la afecta. No hace falta habilitar la interrupción: `RIS` refleja la bandera aunque la interrupción esté deshabilitada.

>[!Caution]
>Lo mismo aplica a `DL_UART_Main_isBusy()`: no la uses para saber si terminó la transmisión mientras el receptor esté habilitado.

## Funciones auxiliares `UART_Transmit()` y `UART_Receive()`
Las funciones de DriverLib trabajan con **un byte**. Estas dos funciones recorren un buffer completo y hacen el papel de `HAL_UART_Transmit()` y `HAL_UART_Receive()` con `HAL_MAX_DELAY`. Van en `main.c` y se usan en los dos ejemplos:

```C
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
 * @brief Recibe exactamente 'size' bytes por UART. Espera indefinidamente.
 */
static void UART_Receive(UART_Regs *uart, uint8_t *data, uint16_t size)
{
    for (uint16_t i = 0; i < size; i++)
    {
        data[i] = DL_UART_Main_receiveDataBlocking(uart);
    }
}
```

`UART_Transmit()` funciona en tres pasos:
1. **Limpia la bandera EOT**, que pudo quedar activa de la transmisión anterior.
2. **Llena la FIFO de TX**: solo espera cuando las 4 posiciones están ocupadas. Mientras el UART saca un byte por la línea, la CPU ya está escribiendo los siguientes.
3. **Espera a EOT**: regresa cuando el último bit ha salido por `PA10`, igual que `HAL_UART_Transmit()`.

La comprobación `size == 0` evita que la función se quede esperando para siempre: sin bytes que enviar, EOT nunca se activaría.

Parámetros de `UART_Transmit()` (y de `UART_Receive()`):

```C
UART_Transmit(
    uart,   // UART a usar (UART_0_INST), equivalente al &huart1 de la HAL
    data,   // Puntero a los datos a enviar
    size    // Cantidad de bytes a enviar
);
```

## Estructura del Ejemplo de Transmisión
El proyecto `UART_SendData_Polling` reúne los cuatro ejemplos de transmisión en funciones independientes (`Example_*`) que se llaman en secuencia desde el `while (1)`. Todas comparten un único buffer de texto, `buffer[40]`, y encienden el LED azul mientras transmiten.

```C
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
static void UART_Transmit(UART_Regs *uart, const uint8_t *data, uint16_t size);
void Example_BasicText(void);
void Example_SendNumber_U8(uint8_t number);
void Example_SendNumber_Int(int number);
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
    UART_Transmit(UART_0_INST, start_msg, strlen((char *)start_msg));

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
```

Las funciones de cada ejemplo, junto con `UART_Transmit()`, se implementan después de `main()` y se describen a continuación. El archivo completo es [`main.c`](/PerifericosBasicos/UART/UART_SendData_Polling/main.c).

>[!Note]
>Si el primer carácter llega mal y los demás bien, añade un `DELAY_MS(5);` justo después de `SYSCFG_DL_init()`, como hacen los ejemplos del SDK: al arrancar, `PA10` pasa de entrada a salida del UART y la línea puede dar un pequeño salto que el receptor interpreta como un bit de *start*. Esperando unos milisegundos con la línea en reposo (en alto), el primer carácter llega limpio.

## Transmisión Básica

Envío de una cadena fija:

```C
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
```

`strlen()` espera un `char *`, por eso `msg_basic` (`uint8_t[]`) se castea a `(char *)`. Se envía `strlen()` bytes y no `sizeof()`: `sizeof(msg_basic)` incluye el `'\0'` final, que no se debe mandar a la terminal.

El LED es activo en bajo: `DL_GPIO_clearPins()` lo enciende y `DL_GPIO_setPins()` lo apaga. El `DELAY_MS(500)` lo mantiene encendido medio segundo para que se vea. Sin él, el LED solo estaría encendido lo que tarda la transmisión: 13 bytes × 86,8 µs ≈ 1,1 ms, imposible de ver a simple vista.

## Transmisión de Números

Para enviar números se usa `snprintf()` para convertirlos a cadena en `buffer`. A diferencia de `sprintf()`, recibe el tamaño del buffer y nunca escribe fuera de él:

```C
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
```

Se usa `%u` porque `uint8_t` no tiene signo. `%d` también funcionaría (al pasar por `snprintf()`, el `uint8_t` se convierte a `int`), pero `%u` deja claro que el valor nunca es negativo.

>[!Warning]
>El buffer debe tener espacio para **todos** los caracteres más el terminador `'\0'`. Por ejemplo, `"Numero uint8_t: 123\r\n"` ocupa 22 bytes: con `sprintf()` y un buffer más pequeño se escribiría fuera del arreglo, corrompiendo otras variables sin ningún aviso.

Abre la terminal (ver [paso 6](#6-terminal-serial)) y graba el programa. Deberías ver:

```
=== Ejemplo Integral UART MSPM0 ===
Hello World
Numero uint8_t: 123
...
```

Recuerda además que, como en C, se pueden agregar tabulaciones, saltos de línea y regreso al inicio de la línea con las secuencias `\t`, `\n` y `\r`. Modificando un poco el código, el mensaje básico podría quedar:

```C
uint8_t msg_basic[] = "Hello\tWorld\r\n";
```

Y en la terminal se vería `Hello   World`, con la palabra `World` alineada a la siguiente columna de tabulación.

>[!Note]
>Las líneas terminan en `\r\n` porque la terminal necesita las dos cosas: `\r` (*carriage return*) devuelve el cursor al inicio de la línea y `\n` (*line feed*) lo baja a la siguiente. Con solo `\n`, `picocom` y PuTTY dibujan el texto en escalera.

## Transmisión de Datos con Casteo

`UART_Transmit()` espera un puntero a `uint8_t`. Como `buffer` es un arreglo `char`, se realiza un casteo `(uint8_t *)` para evitar advertencias. Este ejemplo envía un `int` cuyo valor no cabe en un `uint8_t`:

```C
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
```

## Transmisión con Colores en Terminal

Se pueden agregar colores utilizando las secuencias ANSI definidas en `ANSII_Codes.h`, que está en la carpeta del proyecto y se incluye al inicio de `main.c`. Además de los colores de texto (`COLOR_RED`, `COLOR_GREEN`…), el archivo define colores de fondo (`BG_*`), estilos (`COLOR_BOLD`, `COLOR_UNDERLINE`) y control del cursor y la pantalla (`CLEAR_SCREEN`, `CURSOR_HOME`, `CURSOR_POS(row,col)`…).

Cada línea termina con `COLOR_RESET` para que la terminal regrese a su color normal:

```C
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
```

>[!Note]
>Cada secuencia ANSI ocupa varios bytes: `"\033[33mAmarillo: 65535\r\n\033[0m"` son 26 caracteres más el `'\0'`. Ten en cuenta las secuencias de color al dimensionar el buffer. `buffer[40]` cubre también el peor caso de un `int`: con `-2147483648` la línea amarilla ocupa 32 caracteres más el `'\0'`. Con un buffer más pequeño, `snprintf()` cortaría el texto sin salirse del arreglo, pero se perdería el `COLOR_RESET` y la terminal se quedaría en amarillo.

`picocom` y PuTTY interpretan las secuencias ANSI sin configurar nada. Si en lugar de colores ves caracteres como `←[31m`, tu terminal no las soporta.

## Recepción Bloqueante

La recepción UART permite al microcontrolador recibir información enviada por otro dispositivo (por ejemplo, una PC, otro microcontrolador o un módulo Bluetooth). En el modo bloqueante, el microcontrolador **espera activamente** hasta que todos los datos han sido recibidos.

El proyecto `UART_Receive` recibe bloques de 5 bytes, invierte el LED azul y devuelve el bloque (eco):

```C
/* Includes ------------------------------------------------------------------*/
#include "ti_msp_dl_config.h"

/* Private variables ---------------------------------------------------------*/
uint8_t RxData[5];

/* Private function prototypes -----------------------------------------------*/
static void UART_Transmit(UART_Regs *uart, const uint8_t *data, uint16_t size);
static void UART_Receive(UART_Regs *uart, uint8_t *data, uint16_t size);

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
    SYSCFG_DL_init();

    /* Infinite loop */
    while (1) {
        UART_Receive(UART_0_INST, RxData, sizeof(RxData));       // Espera exactamente 5 bytes
        DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);            // Indica que llegó un bloque
        UART_Transmit(UART_0_INST, RxData, sizeof(RxData));      // Echo
    }
}

/* UART_Transmit() y UART_Receive(): ver "Funciones auxiliares" */
```

Abre la terminal con:

```bash
picocom -b 115200 --imap crcrlf /dev/ttyUSB0
```

`--imap crcrlf` hace que `picocom` convierta cada `\r` recibido en `\r\n`, para que el eco de cada bloque aparezca en una línea nueva. Escribe `Hola` y pulsa `Enter`: son 5 bytes (`H`, `o`, `l`, `a`, `\r`), el LED cambia de estado y aparece `Hola` en la terminal.

En PuTTY, la opción equivalente es `Terminal` > `Implicit LF in every CR`. Sin ella, cada eco se escribe encima del anterior.

>[!Warning]
>Este método es bloqueante: el programa se detiene en `UART_Receive()` hasta que llega la cantidad de datos indicada. No es recomendable para aplicaciones en tiempo real o con varias tareas.
>
>Además, los bytes que llegan mientras la CPU **no** está dentro de `UART_Receive()` (por ejemplo, durante el eco) se quedan en la FIFO de recepción, que solo tiene **4 posiciones**: a partir del quinto se pierden por *overrun*. Sin `Enable FIFOs` solo cabría uno. Por eso el ejemplo no usa retardos y transmite exactamente los 5 bytes recibidos en lugar de usar `strlen()`, ya que el buffer no termina en `'\0'`.
>
>Ojo: la tecla `Enter` envía `\r` en `picocom` y PuTTY (otras terminales envían `\r\n`), y esos bytes cuentan dentro de los 5.

>[!Note]
>`DL_UART_Main_receiveDataBlocking()` espera **para siempre**: no tiene el parámetro `Timeout` de `HAL_UART_Receive()`. Si necesitas un tiempo máximo de espera, usa `DL_UART_Main_receiveDataCheck()` dentro de un bucle que compruebe el tiempo transcurrido (por ejemplo, con el `millis()` del [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md)).

# Cargar el Programa en la Placa
Igual que en el [Blink](/PerifericosBasicos/HelloWorld/README.md#cargar-el-programa-en-la-placa), desde la carpeta del proyecto y cambiando el nombre del `.out`:

```bash
openocd -f interface/cmsis-dap.cfg -c "cmsis-dap vid_pid 0x1a86 0x8012" \
        -c "adapter speed 1000" -f target/ti_mspm0.cfg \
        -c "program Debug/UART_SendData_Polling.out verify reset exit"
```

Para el ejemplo de recepción, usa `Debug/UART_Receive.out`.

Si importaste el proyecto del repositorio, también puedes usar su script, desde la raíz, que busca el `.out` del proyecto y avisa si `main.c` o el `.syscfg` son más recientes que el binario (es decir, si falta recompilar):

```bash
./scripts/flash.sh UART_SendData_Polling
```

>[!Note]
>En esta placa, el algoritmo de CRC que OpenOCD usa para verificar la flash a veces se cuelga (`error executing cortex_m crc algorithm`). OpenOCD pasa entonces a comparar byte a byte; si aun así la verificación falla, vuelve a grabar antes de buscar otra causa.

>[!Tip]
>Abre la terminal **antes** de grabar. Así ves el mensaje de inicio, que solo se envía una vez al arrancar. Si te lo pierdes, pulsa `NRST`.

>[!Caution]
>**No mantengas pulsado el botón de `PA18` al grabar, al pulsar `NRST` ni al conectar la placa**: arrancaría el *bootloader* en lugar de tu programa (ver el [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md#cargar-el-programa-en-la-placa)).

# ¿Por qué funciona así?

- **El hardware serializa, la CPU espera.** Escribir en `TXDATA` tarda un ciclo; el UART se encarga de sacar los 10 bits por `PA10` al ritmo del baud rate. `UART_Transmit()` solo espera cuando la FIFO de TX está llena y, al final, a que se active EOT. El tiempo total lo marca la línea: ~87 µs por byte.
- **La FIFO de TX sí se aprovecha.** Mientras el UART saca un byte, la CPU ya ha escrito hasta 4 más. `transmitDataBlocking()`, en cambio, espera después de **cada** byte, así que la FIFO nunca tiene más de uno.
- **EOT, no BUSY.** `BUSY` mezcla lo que pasa en TX y en RX; EOT solo depende de la transmisión. Por eso `UART_Transmit()` sigue funcionando aunque RX esté desconectado o reciba basura (ver [la trampa del bit BUSY](#la-trampa-de-transmitdatablocking-y-el-bit-busy)).
- **La FIFO de RX sí ayuda.** El receptor sigue funcionando aunque la CPU no esté leyendo: cada byte que llega se guarda en la FIFO (4 posiciones) hasta que `receiveDataBlocking` lo lea. Si la FIFO está llena, el siguiente byte se pierde y se marca el error de *overrun*, pero la recepción **no se detiene**: los bytes siguientes se reciben con normalidad.
- **`RXDATA` lleva los errores.** Al leer `RXDATA` se obtienen 8 bits de datos y 4 bits de error (*overrun*, *break*, paridad, *framing*). `DL_UART_receiveData()` se queda solo con los 8 bits de datos: en modo bloqueante los errores se ignoran.
- **IOMUX en modo periférico.** `PA10` y `PA11` no los controla el módulo GPIO sino el UART0. Por eso no aparecen en el módulo `GPIO` del LED ni se pueden manejar con `DL_GPIO_setPins()`.
- **Sin reloj compartido.** Emisor y receptor generan el baud rate cada uno con su propio reloj. El sobremuestreo de 16× permite tolerar pequeñas diferencias (el 0,01 % del divisor más la tolerancia del SYSOSC), porque cada bit se lee en su centro.

# Equivalencia con STM32 HAL

| STM32 HAL | MSPM0 DriverLib | Nota |
|---|---|---|
| `USART1` (`PA9` TX, `PA10` RX) | `UART0` (`PA10` TX, `PA11` RX) | Ojo: `PA10` es RX en STM32 y TX aquí |
| `Mode: Asynchronous` | Módulo `UART` (siempre asíncrono) | |
| `Baud Rate: 115200` | `Target Baud Rate: 115200` | |
| `Over Sampling: 16 Samples` | `Oversampling: 16x` | |
| Registro `BRR` | `IBRD` + `FBRD` | SysConfig los calcula |
| `huart1` | `UART_0_INST` | Puntero a los registros (`UART_Regs *`) |
| `MX_USART1_UART_Init()` | `SYSCFG_DL_UART_0_init()` (dentro de `SYSCFG_DL_init()`) | |
| `HAL_UART_Transmit(&huart1, data, size, HAL_MAX_DELAY)` | `UART_Transmit(UART_0_INST, data, size)` → `DL_UART_Main_transmitData()` por byte + espera de EOT | La función auxiliar la escribe el usuario |
| `HAL_UART_Receive(&huart1, data, size, HAL_MAX_DELAY)` | `UART_Receive(UART_0_INST, data, size)` → `DL_UART_Main_receiveDataBlocking()` por byte | Sin `Timeout` |
| `HAL_UART_Receive(..., timeout)` | `DL_UART_Main_receiveDataCheck()` + contador de tiempo | |
| `HAL_Delay(1000)` | `DELAY_MS(1000)` | Ver el [Blink](/PerifericosBasicos/HelloWorld/README.md#retardos-con-delay_cycles) |
| `HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13)` | `DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN)` | |

# Resultado Esperado

**`UART_SendData_Polling`**
- Al arrancar aparece `=== Ejemplo Integral UART MSPM0 ===` una sola vez.
- Después se repite cada ~11,5 s: `Hello World`, `Numero uint8_t: 123` y `Numero int: 65535` (con 1,5 s entre ellas), las cuatro líneas de colores (rojo, verde, amarillo y azul) con el valor `65535` (0,5 s entre ellas) y una pausa de 5 s.
- El LED azul se enciende 0,5 s con cada línea.

**`UART_Receive`**
- Cada 5 caracteres recibidos, el LED azul cambia de estado y los 5 caracteres vuelven a la terminal.
- Si escribes menos de 5, no pasa nada: `UART_Receive()` sigue esperando hasta completar el bloque.

**Si algo falla**
- **No aparece nada, pero el LED parpadea**: el programa corre; el problema está en la conexión. Comprueba que la terminal está abierta en el puerto correcto y que el cable USB-C es de datos: si es solo de carga, la placa se enciende pero el puerto no aparece. Con un convertidor externo, revisa que TX y RX estén cruzados y que el `GND` esté conectado.
- **No aparece nada (o solo un carácter) y el LED nunca enciende**: el programa está atorado esperando el bit `BUSY`. Pasa si usas `DL_UART_Main_transmitDataBlocking()` o `DL_UART_Main_isBusy()` con RX desconectado. Usa la `UART_Transmit()` de este tutorial, que espera EOT (ver [la trampa del bit BUSY](#la-trampa-de-transmitdatablocking-y-el-bit-busy)).
- **Aparecen caracteres basura**: el baud rate de la terminal no coincide con el de SysConfig (115200), o falta el `GND` (con un convertidor externo).
- **El texto sale en escalera**: alguna línea termina solo en `\n`; usa `\r\n`.
- **El primer carácter sale mal y los demás bien**: añade un `DELAY_MS(5)` después de `SYSCFG_DL_init()` (ver la [estructura del ejemplo](#estructura-del-ejemplo-de-transmisión)).
- **En recepción se pierden caracteres al pegar texto**: es el *overrun* descrito en la [recepción bloqueante](#recepción-bloqueante). Se soluciona con recepción por interrupción (ver Próximas Implementaciones).
- **La compilación falla con `use of undeclared identifier 'UART_0_INST'`**: el `Name` del UART en SysConfig no es `UART_0`.

# Estructura del Directorio

```
UART/
├── README.md
├── UART_SendData_Polling/    # Modo bloqueante: transmisión (texto, números, colores ANSI)
│   ├── main.c
│   ├── ANSII_Codes.h         # Macros de secuencias ANSI (colores, cursor, pantalla)
│   └── UART_SendData_Polling.syscfg
└── UART_Receive/             # Modo bloqueante: recepción con eco (próximamente)
```

Cada carpeta incluye un proyecto creado con **Code Composer Studio**, listo para su importación.

# Próximas Implementaciones
- **Modo por interrupción**: transmisión no bloqueante y recepción con la interrupción `RX` del UART (`UART0_IRQHandler`).
- **Buffer circular**: recepción de comandos de longitud variable (`ON`, `OFF`, `TOGGLE`) sin perder bytes.
- **Modo DMA**: transmisión y recepción sin intervención de la CPU, con el evento de *RX timeout* para detectar el fin de un mensaje.
- Redirigir `printf()` al UART.

# Referencias
- [MSPM0 G-Series Technical Reference Manual (SLAU846)](https://www.ti.com/lit/ug/slau846/slau846.pdf), capítulo *UART* (baud rate, FIFO, `RXDATA`).
- [MSPM0G3507 Datasheet (SLASEX6)](https://www.ti.com/lit/ds/symlink/mspm0g3507.pdf), tabla de pines del VQFN-32 y funciones de `PA10`/`PA11`.
- Documentación de DriverLib (incluida en el SDK): `~/ti/mspm0_sdk_2_12_00_08/docs/english/driverlib/mspm0g1x0x_g3x0x_api_guide/`, módulo UART.
- Ejemplo del SDK (es para la LaunchPad: copia la lógica, no los pines): `examples/nortos/LP_MSPM0G3507/driverlib/uart_rw_multibyte_fifo_poll`.
- [Repositorio de la WeAct MSPM0G3507 Core Board](https://github.com/WeActStudio/WeActStudio.MSPM0G3507CoreBoard) (esquemático y ejemplos).
- [Versión STM32 de este tutorial (UART)](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/UART).

# Licencia
Este proyecto está bajo la licencia MIT. Consulta el archivo [LICENSE](/LICENSE) para más detalles.
