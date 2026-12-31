# Blink (Hola Mundo) en MSPM0

[![License](https://img.shields.io/badge/License-MIT-blue.svg)](https://opensource.org/licenses/MIT)
[![MSPM0](https://img.shields.io/badge/Platform-MSPM0G3507-red)](https://www.ti.com/product/MSPM0G3507)
[![SDK](https://img.shields.io/badge/MSPM0_SDK-2.12.00.08-lightgrey)](https://www.ti.com/tool/MSPM0-SDK)

## Índice
- [Blink (Hola Mundo) en MSPM0](#blink-hola-mundo-en-mspm0)
  - [Índice](#índice)
  - [Introducción](#introducción)
  - [¿Qué es un GPIO y para qué sirve?](#qué-es-un-gpio-y-para-qué-sirve)
  - [Características Principales](#características-principales)
  - [Componentes Requeridos](#componentes-requeridos)
- [Configuración del Proyecto en CCS](#configuración-del-proyecto-en-ccs)
  - [1. Importar el Proyecto Base](#1-importar-el-proyecto-base)
  - [2. Renombrar el Proyecto y sus Archivos](#2-renombrar-el-proyecto-y-sus-archivos)
  - [3. Seleccionar el Encapsulado (VQFN-32)](#3-seleccionar-el-encapsulado-vqfn-32)
  - [4. Desactivar la Optimización](#4-desactivar-la-optimización)
  - [5. Configurar el Pin del LED](#5-configurar-el-pin-del-led)
  - [6. Renombrar el Grupo y el Pin](#6-renombrar-el-grupo-y-el-pin)
  - [7. Generar el Código](#7-generar-el-código)
- [Estructura del Código y Buenas Prácticas](#estructura-del-código-y-buenas-prácticas)
- [Implementación del Blink](#implementación-del-blink)
  - [Retardos con `delay_cycles()`](#retardos-con-delay_cycles)
    - [Calcular los ciclos para un retardo en ms](#calcular-los-ciclos-para-un-retardo-en-ms)
  - [1. Usando `DL_GPIO_clearPins()` y `DL_GPIO_setPins()`](#1-usando-dl_gpio_clearpins-y-dl_gpio_setpins)
  - [2. Usando `DL_GPIO_writePinsVal()`](#2-usando-dl_gpio_writepinsval)
  - [3. Usando `DL_GPIO_togglePins()`](#3-usando-dl_gpio_togglepins)
  - [Secuencia completa de `main.c`](#secuencia-completa-de-mainc)
- [Cargar el Programa en la Placa](#cargar-el-programa-en-la-placa)
  - [Conexiones Físicas](#conexiones-físicas)
  - [Preparar OpenOCD](#preparar-openocd)
  - [Grabar](#grabar)
  - [Depurar paso a paso](#depurar-paso-a-paso)
- [¿Por qué funciona así?](#por-qué-funciona-así)
- [Equivalencia con STM32 HAL](#equivalencia-con-stm32-hal)
- [Resultado Esperado](#resultado-esperado)
- [Estructura del Directorio](#estructura-del-directorio)
- [Próximas Implementaciones](#próximas-implementaciones)
- [Referencias](#referencias)
- [Licencia](#licencia)

## Introducción
Este proyecto implementa el programa básico de *blink* (parpadeo de un LED), el "Hola Mundo" de los microcontroladores, con el LED azul integrado en la placa **WeAct MSPM0G3507 Core Board**.

El objetivo del tutorial es guiar paso a paso en la creación del proyecto en Code Composer Studio (CCS), la configuración de un pin de salida con **SysConfig** y el control del LED con las funciones de **DriverLib**, la biblioteca de bajo nivel de Texas Instruments (el equivalente a la HAL de STM32).

>[!Tip]
>Si vienes de STM32, las comparaciones con CubeMX y la HAL (y la tabla [Equivalencia con STM32 HAL](#equivalencia-con-stm32-hal)) te ayudarán a ubicarte. Si es tu primer microcontrolador, puedes saltártelas: el tutorial se entiende sin ellas.

## ¿Qué es un GPIO y para qué sirve?
Un **GPIO** (*General Purpose Input/Output*, entrada/salida de propósito general) es un pin del chip que controla tu programa. Puede funcionar de dos formas:

- **Salida**: el programa decide si el pin está a 3,3 V (un `1`) o a 0 V (un `0`). Sirve para encender un LED, activar un relé o hacer sonar un zumbador.
- **Entrada**: el programa lee si en el pin hay un `1` o un `0`. Sirve para leer un botón o un sensor digital.

Aquí se usa una salida. La entrada se ve en el siguiente tutorial, [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md).

**Pasos generales para usar una salida**
1. En SysConfig, añade un módulo `GPIO`, elige el pin y ponlo como salida ([paso 5](#5-configurar-el-pin-del-led)).
2. Dale un nombre. SysConfig crea con él las macros que usarás en el código ([paso 6](#6-renombrar-el-grupo-y-el-pin)).
3. Llama a `SYSCFG_DL_init()` una vez, al principio de `main()`.
4. Cambia el pin cuando quieras: `DL_GPIO_setPins()` lo pone a 1, `DL_GPIO_clearPins()` a 0 y `DL_GPIO_togglePins()` lo invierte.

>[!Tip]
>Si algún término no te suena, búscalo en el [glosario](/PerifericosBasicos/README.md#glosario).

## Características Principales
- ✅ Creación del proyecto a partir del ejemplo `empty` del MSPM0 SDK.
- ✅ Selección del encapsulado correcto (VQFN-32) en SysConfig.
- ✅ Configuración de `PA0` como salida digital.
- ✅ Nombres propios para el pin (`GPIO_LEDS` / `BLUE`) y cómo se convierten en macros.
- ✅ Explicación de `DL_GPIO_setPins()`, `DL_GPIO_clearPins()`, `DL_GPIO_writePinsVal()` y `DL_GPIO_togglePins()`.

## Componentes Requeridos
- [Code Composer Studio 12.8.1](https://www.ti.com/tool/CCSTUDIO) con TI Clang 3.2.2.LTS.
- [MSPM0 SDK 2.12.00.08](https://www.ti.com/tool/MSPM0-SDK) y [SysConfig 1.28.0](https://www.ti.com/tool/SYSCONFIG).
- Placa WeAct MSPM0G3507 Core Board V1.0 (MSPM0G3507SRHBR, VQFN-32).
- WCH-LinkE en modo DAP (programador/depurador) y [TI OpenOCD](https://www.ti.com/tool/download/CCSTUDIO-OPENOCD) 1.5.2.
- Opcional: `gdb-multiarch` para depurar paso a paso (`sudo apt install gdb-multiarch`).
- Cable USB-C para alimentar la placa.

# Configuración del Proyecto en CCS

## 1. Importar el Proyecto Base
CCS no tiene un asistente tipo "STM32 Project" para MSPM0. Se parte de un ejemplo vacío del SDK.

  - Abre CCS y ve a `File` > `Import` > `Code Composer Studio` > `CCS Projects`.
  - En `Select search-directory` busca:
    ```
    ~/ti/mspm0_sdk_2_12_00_08/examples/nortos/CUSTOM_BOARD/driverlib/empty_mspm0g3507/ticlang
    ```
  - Marca `empty_mspm0g3507_nortos_ticlang` y haz clic en `Finish`.

  ![Diálogo Import CCS Projects con el ejemplo empty_mspm0g3507_nortos_ticlang marcado](images/ImportProject.png)

  >[!Note]
  >Usa el ejemplo de `CUSTOM_BOARD`, **no** el de `LP_MSPM0G3507`. El de la LaunchPad trae configurados sus pines `PBx`, que la WeAct no tiene.

  CCS copia el ejemplo a tu *workspace*, la carpeta que eligió al arrancar por primera vez. Para saber dónde está tu proyecto, haz clic derecho sobre él > `Properties` > `Resource` y mira `Location`. Necesitarás esa ruta para [grabar la placa](#grabar).

## 2. Renombrar el Proyecto y sus Archivos
El SDK llama a todo `empty_mspm0g3507`. Para que el proyecto sea reconocible:

  | Elemento | Nombre original | Nombre nuevo | Cómo |
  |---|---|---|---|
  | Proyecto | `empty_mspm0g3507_nortos_ticlang` | `HelloWorld` | Clic derecho en el proyecto > `Rename` (o `F2`) |
  | Código fuente | `empty_mspm0g3507.c` | `main.c` | Clic derecho en el archivo > `Rename` |
  | Configuración | `empty_mspm0g3507.syscfg` | `HelloWorld.syscfg` | Clic derecho en el archivo > `Rename` |

  >[!Note]
  >Renombra el `.syscfg` antes de abrirlo en SysConfig (si ya está abierto, cierra su editor primero). CCS lo reconoce por la extensión, así que el nombre puede ser cualquiera, pero **debe haber un solo `.syscfg` por proyecto**.

## 3. Seleccionar el Encapsulado (VQFN-32)
  - Abre `HelloWorld.syscfg` con doble clic. Se abre SysConfig dentro de CCS.
  - En el panel de la derecha, el que muestra el dibujo del chip, haz clic en `SWITCH`.

  ![SysConfig dentro de CCS con el botón SWITCH en el panel del dispositivo](images/syscfg.png)

  La captura se hizo cuando el proyecto se llamaba `HolaMundo`; lo demás es igual.

  - Se abre el diálogo `Migrate Settings`. Cambia `Package` de `LQFP-64(PM)` a **`VQFN-32(RHB)`** y pulsa `CONFIRM`.

  ![Diálogo Migrate Settings con Package en VQFN-32(RHB)](images/SwitchPackage.png)

  En la captura, el proyecto ya está migrado: por eso `Current Value` y `New Value` coinciden y `CONFIRM` aparece deshabilitado. Al hacerlo por primera vez, `Current Value` muestra `LQFP-64(PM)`. Cuando termines, el encabezado del panel debe decir `VQFN-32(RHB) (Package)`.

  >[!Warning]
  >Si te saltas este paso, SysConfig te ofrecerá pines que el chip de la WeAct no tiene (todo el puerto B) y el programa no funcionará.

## 4. Desactivar la Optimización
El ejemplo compila con `-O2`, que reordena y elimina código. Para depurar paso a paso:

  - `Project` > `Properties` > `Build` > `Arm Compiler` > `Optimization`.
  - Cambia `Optimization level` a **`0`**.

## 5. Configurar el Pin del LED
El LED azul de la WeAct está conectado a `PA0` y es **activo en bajo**: se enciende cuando el pin vale `0` y se apaga cuando vale `1`. Es al revés de lo que se suele esperar, porque el LED no recibe la corriente del pin: va conectado a 3,3 V y el pin, al ponerse a 0 V, cierra el circuito hacia tierra.

  ```
  3,3 V ──[R]──▶|── PA0      PA0 = 0 → circula corriente → LED encendido
               LED           PA0 = 1 → no circula        → LED apagado
  ```

  - En SysConfig, en la columna izquierda, busca `MSPM0 Driver Library` > `GPIO` y haz clic en `ADD`.
  - En `Group Pins` ya aparece un pin. Configúralo:

  | Campo | Valor | Por qué |
  |---|---|---|
  | `Direction` | `Output` | Es un LED |
  | `Initial Value` | `Cleared` | `PA0` arranca en bajo → el LED arranca **encendido** (es activo en bajo) |
  | `Assigned Port` | `PORTA` | El LED está en el puerto A |
  | `Assigned Pin` | `0` | `PA0` |
  | `Internal Resistor` | `No Resistor` | En una salida no se usa (está dentro de `Digital IOMUX Features`, que viene plegado) |

  ![Configuración del grupo GPIO_LEDS con el pin BLUE como salida en PA0](images/GPIO_Output.png)

  - Comprueba la asignación en el dibujo del chip: el pin 1 (`PA0`) debe aparecer en verde (*Pin Assigned*). Los pines 23 y 24 también están en verde porque son `PA19`/`PA20`, los del SWD; por eso el contador dice `GPIO Used 3/28`.

## 6. Renombrar el Grupo y el Pin
SysConfig pone nombres genéricos (`GPIO_GRP_0` y `PIN_0`). **Con esos nombres genera las macros que usarás en el código**, así que conviene darles nombres con significado:

  - En el campo `Name` del grupo escribe **`GPIO_LEDS`**.
  - En el campo `Name` del pin (dentro de `Group Pins`) escribe **`BLUE`**.

  En la captura del paso 5 ya se ven los dos nombres: el grupo `GPIO_LEDS` y, dentro de `Group Pins`, el pin `BLUE`.

  Las macros se forman como `<GRUPO>_PORT` y `<GRUPO>_<PIN>_PIN`:

  | Macro | Con los nombres por defecto | Con los nombres nuevos | Valor |
  |---|---|---|---|
  | Puerto | `GPIO_GRP_0_PORT` | `GPIO_LEDS_PORT` | `GPIOA` |
  | Pin | `GPIO_GRP_0_PIN_0_PIN` | `GPIO_LEDS_BLUE_PIN` | `DL_GPIO_PIN_0` |
  | Registro IOMUX | `GPIO_GRP_0_PIN_0_IOMUX` | `GPIO_LEDS_BLUE_IOMUX` | `IOMUX_PINCM1` |

  **¿Qué es el IOMUX?** En el MSPM0, configurar un pin se reparte entre dos módulos:

  | Módulo | Qué decide | Ejemplo |
  |---|---|---|
  | **IOMUX** | Qué **función** tiene el pin físico (GPIO, UART, timer…) y sus características eléctricas (resistencia *pull-up*/*pull-down*, entrada habilitada) | `PA0` funciona como GPIO |
  | **GPIO** (`GPIOA`) | El **valor** y la **dirección** del pin cuando funciona como GPIO | `PA0` es salida y vale `0` |

  Cada pin físico tiene su propio registro de configuración en el IOMUX, llamado `PINCMx` (*Pin Control Management*). El número `x` **no coincide** con el número del pin (`PA0` usa `PINCM1`), así que nunca lo escribas a mano: usa la macro `GPIO_LEDS_BLUE_IOMUX`.

  >[!Note]
  >En STM32 las dos cosas se configuran dentro del propio puerto (`GPIOx->MODER`, `GPIOx->AFR`…). En MSPM0, si un pin no responde, revisa ambos: el IOMUX (¿está en modo GPIO?) y el GPIO (¿está habilitada la salida?).

  >[!Tip]
  >Usa siempre las macros, no `GPIOA` ni `DL_GPIO_PIN_0` directamente. Si mañana mueves el LED a otro pin, solo cambias SysConfig y el código sigue igual.

  >[!Warning]
  >Si renombras el grupo o el pin después de escribir código, tienes que actualizar las macros en `main.c`. Si no, la compilación falla con `use of undeclared identifier`.

## 7. Generar el Código
A diferencia de CubeMX, no hay botón de "generar código": **SysConfig genera el código cada vez que compilas** (`Ctrl + B`).

  Los archivos generados quedan en `Debug/syscfg/`:

  | Archivo | Contenido | Equivalente en CubeMX |
  |---|---|---|
  | `ti_msp_dl_config.h` | Macros (`GPIO_LEDS_PORT`, `CPUCLK_FREQ`…) | `main.h` |
  | `ti_msp_dl_config.c` | `SYSCFG_DL_init()` y la inicialización de cada periférico | `MX_GPIO_Init()`, `SystemClock_Config()` |
  | `device_linker.cmd` | Mapa de memoria para el enlazador | `STM32F411CEUX_FLASH.ld` |

  Así queda la inicialización del LED en `ti_msp_dl_config.c`:

  ```C
  SYSCONFIG_WEAK void SYSCFG_DL_GPIO_init(void)
  {
      DL_GPIO_initDigitalOutput(GPIO_LEDS_BLUE_IOMUX);          // IOMUX: PA0 funciona como GPIO
      DL_GPIO_clearPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);    // GPIO: valor inicial 0 (Initial Value = Cleared)
      DL_GPIO_enableOutput(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN); // GPIO: dirección = salida
  }
  ```

  Fíjate en que la primera línea recibe la macro `_IOMUX` y las otras dos reciben `_PORT` y `_PIN`: son los dos módulos de la tabla del paso 6.

# Estructura del Código y Buenas Prácticas

SysConfig **no usa** secciones `USER CODE BEGIN` / `USER CODE END`, como hace CubeMX. En los `main.c` de este repositorio verás esas marcas, pero son comentarios para ordenar el archivo y puedes borrarlas. La regla es más simple:

- `ti_msp_dl_config.c/.h` (en `Debug/`) **se regeneran en cada compilación**. Nunca los edites: perderías los cambios.
- Tu código va en `main.c`, que SysConfig nunca toca.
- Lo que se versiona en git es el `.syscfg` (el equivalente al `.ioc`), no el código generado.

El esqueleto mínimo de `main.c` es:

```C
#include "ti_msp_dl_config.h"   // Macros y prototipos generados por SysConfig

int main(void)
{
    SYSCFG_DL_init();   // Reloj + periféricos (equivale a HAL_Init + SystemClock_Config + MX_xxx_Init)

    while (1) {
        // Aquí va el código a ciclar
    }
}
```

>[!Warning]
>No borres `SYSCFG_DL_init()`. Sin esa llamada, el puerto GPIO no se enciende (`DL_GPIO_enablePower`) ni el pin se configura como salida: el programa compila pero el LED no hace nada.

# Implementación del Blink

## Retardos con `delay_cycles()`
DriverLib no tiene `HAL_Delay()`. Lo más simple es `delay_cycles(n)`, un bucle que espera `n` ciclos de CPU. El reloj por defecto es de 32 MHz y SysConfig lo publica en la macro `CPUCLK_FREQ`:

```C
delay_cycles(CPUCLK_FREQ);        // 32 000 000 ciclos = 1 s
delay_cycles(CPUCLK_FREQ / 2);    // 500 ms
delay_cycles(CPUCLK_FREQ / 1000); // 1 ms
```

### Calcular los ciclos para un retardo en ms
Un ciclo de CPU dura `1 / f`. A 32 MHz, cada ciclo dura 31,25 ns, así que en 1 ms caben:

$$\text{ciclos} = f_{CPU} \times t = 32\,000\,000 \ \tfrac{\text{ciclos}}{\text{s}} \times 0{,}001 \ \text{s} = 32\,000 \ \text{ciclos}$$

Para cualquier retardo en milisegundos, basta con multiplicar los ciclos de 1 ms por los milisegundos que quieres esperar:

$$\text{ciclos} = \frac{f_{CPU}}{1000} \times t_{ms}$$

| Retardo | Cálculo | Ciclos a 32 MHz |
|---|---|---|
| 1 ms | `(CPUCLK_FREQ / 1000) * 1` | 32 000 |
| 10 ms | `(CPUCLK_FREQ / 1000) * 10` | 320 000 |
| 250 ms | `(CPUCLK_FREQ / 1000) * 250` | 8 000 000 |
| 500 ms | `(CPUCLK_FREQ / 1000) * 500` | 16 000 000 |
| 1 s | `(CPUCLK_FREQ / 1000) * 1000` | 32 000 000 |

Para no repetir la cuenta, define una macro en `main.c`:

```C
#define DELAY_MS(ms)  delay_cycles((CPUCLK_FREQ / 1000) * (ms))

while (1) {
    DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
    DELAY_MS(250);   // Parpadeo de 2 Hz: 250 ms encendido, 250 ms apagado
}
```

>[!Warning]
>Divide **antes** de multiplicar. `delay_cycles()` recibe un `uint32_t`, cuyo máximo es 4 294 967 295. Si escribes `CPUCLK_FREQ * ms / 1000`, la multiplicación se desborda a partir de 135 ms (32 000 000 × 135 > 2³²) y el retardo sale mucho más corto, sin ningún aviso. Con `(CPUCLK_FREQ / 1000) * ms` el máximo es 4 294 967 295 / 32 000 ≈ 134 000 ms (unos 134 s).

>[!Tip]
>Usa siempre `CPUCLK_FREQ` y no el número 32 000 000 escrito a mano. Si más adelante subes el reloj a 80 MHz, SysConfig actualiza la macro y todos los retardos siguen durando lo mismo. El mismo cálculo sirve para microsegundos: `(CPUCLK_FREQ / 1000000) * us` (32 ciclos por µs a 32 MHz).

>[!Note]
>El retardo no es exacto al ciclo. El SYSOSC, tal como se usa aquí, puede desviarse hasta un 2,6 % (datasheet, *SYSOSC frequency accuracy*), así que 1 s puede durar unos 25 ms más o menos. Para un LED da igual. Si necesitas tiempos precisos, usa un *timer*.

>[!Note]
>`delay_cycles()` bloquea la CPU, igual que `HAL_Delay()`. En el tutorial `ButtonToggleLed` se construye un contador de milisegundos con SysTick (el equivalente a `HAL_GetTick()`).

## 1. Usando `DL_GPIO_clearPins()` y `DL_GPIO_setPins()`
DriverLib no tiene una función que reciba el estado como parámetro, como `HAL_GPIO_WritePin(..., GPIO_PIN_SET)`. Tiene una función para cada estado:

```C
DL_GPIO_setPins(
    gpio,   // Puerto GPIO (ej: GPIO_LEDS_PORT)
    pins    // Máscara de pines (ej: GPIO_LEDS_BLUE_PIN)
);          // Pone los pines en alto (1)

DL_GPIO_clearPins(gpio, pins);   // Pone los pines en bajo (0)
```

**¿Qué es una máscara de pines?** Cada puerto tiene hasta 32 pines y el microcontrolador los maneja con registros de 32 bits: **cada bit corresponde a un pin**. El bit 0 es `PA0`, el bit 1 es `PA1`, y así sucesivamente. Una máscara es un número con un `1` en los bits de los pines que quieres modificar:

| Macro | Valor | En binario | Pin |
|---|---|---|---|
| `DL_GPIO_PIN_0` | `1 << 0` = `0x01` | `0000 0001` | `PA0` |
| `DL_GPIO_PIN_1` | `1 << 1` = `0x02` | `0000 0010` | `PA1` |
| `DL_GPIO_PIN_5` | `1 << 5` = `0x20` | `0010 0000` | `PA5` |
| `DL_GPIO_PIN_0 \| DL_GPIO_PIN_5` | `0x21` | `0010 0001` | `PA0` y `PA5` |

Por eso las funciones reciben `pins` y no un número de pin: puedes actuar sobre uno o varios pines en una sola llamada. `GPIO_LEDS_BLUE_PIN` vale `DL_GPIO_PIN_0`.

Ejemplo de código:
```C
while (1) {
    DL_GPIO_clearPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);   // Encender LED
    delay_cycles(CPUCLK_FREQ);                               // Esperar 1 segundo
    DL_GPIO_setPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);     // Apagar LED
    delay_cycles(CPUCLK_FREQ);                               // Esperar 1 segundo
}
```

El IDE permite autocompletado con `Ctrl + Espacio`: escribe `DL_GPIO_` y verás todas las funciones disponibles.

>[!Note]
>💡 El LED azul de la WeAct se enciende con 0 y se apaga con 1, igual que el de la Black Pill. Su ánodo va a 3,3 V a través de una resistencia de 5,1 kΩ y su cátodo a `PA0`, así que el pin funciona como sumidero de corriente (*sink*).

## 2. Usando `DL_GPIO_writePinsVal()`
Si el estado viene en una variable, `DL_GPIO_writePinsVal()` es lo más parecido a `HAL_GPIO_WritePin()`:

```C
DL_GPIO_writePinsVal(
    gpio,       // Puerto GPIO
    pinsMask,   // Qué pines se modifican
    pinsVal     // Qué valor toman (solo cuentan los bits de pinsMask)
);
```

Ejemplo de código:
```C
while (1) {
    DL_GPIO_writePinsVal(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN, 0);                    // Encender
    delay_cycles(CPUCLK_FREQ);
    DL_GPIO_writePinsVal(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN, GPIO_LEDS_BLUE_PIN);   // Apagar
    delay_cycles(CPUCLK_FREQ);
}
```

>[!Warning]
>Para poner un pin en 1, `pinsVal` debe llevar **el bit del pin**, no un `1`. Con `PA0` coinciden (`DL_GPIO_PIN_0` = `0x1`), pero con `PA5` un `1` no hace nada: hay que pasar `DL_GPIO_PIN_5` (`0x20`).

>[!Caution]
>No confundas `DL_GPIO_writePinsVal()` con **`DL_GPIO_writePins()`**. Esta última escribe el **puerto completo**: `DL_GPIO_writePins(GPIOA, DL_GPIO_PIN_0)` pone `PA0` en 1 y **todos los demás pines de salida del puerto A en 0**.

## 3. Usando `DL_GPIO_togglePins()`
`DL_GPIO_togglePins()` invierte el estado de los pines: los que estaban en bajo pasan a alto y viceversa.

Los parámetros que recibe:

```C
DL_GPIO_togglePins(
    gpio,   // Puerto GPIO
    pins    // Máscara de pines
);
```

Ejemplo de código:

```C
int main(void)
{
    SYSCFG_DL_init();

    while (1) {
        DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);  // Cambiar estado
        delay_cycles(CPUCLK_FREQ);                               // Esperar 1 segundo
    }
}
```

>[!Tip]
>Las tres funciones aceptan varios pines a la vez con `|`. Por ejemplo, `DL_GPIO_togglePins(GPIOA, DL_GPIO_PIN_0 | DL_GPIO_PIN_1)` invierte `PA0` y `PA1` en la misma instrucción.

## Secuencia completa de `main.c`
[`HelloWorld/main.c`](/PerifericosBasicos/HelloWorld/HelloWorld/main.c) junta los tres métodos en el mismo `while (1)`. Cada bloque parpadea a un ritmo distinto, así que puedes saber a simple vista qué método se está ejecutando.

Borra todo el contenido de tu `main.c` (el del ejemplo) y escribe esto en su lugar:

```C
#include "ti_msp_dl_config.h"

#define DELAY_MS(ms)  delay_cycles((CPUCLK_FREQ / 1000) * (ms))

int main(void)
{
    SYSCFG_DL_init();

    while (1) {
        // 1. clearPins / setPins: 2 s encendido, 2 s apagado
        DL_GPIO_clearPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
        DELAY_MS(2000);
        DL_GPIO_setPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
        DELAY_MS(2000);

        // 2. writePinsVal: 1 s encendido, 1 s apagado
        DL_GPIO_writePinsVal(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN, 0);                    // Encender
        DELAY_MS(1000);
        DL_GPIO_writePinsVal(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN, GPIO_LEDS_BLUE_PIN);   // Apagar
        DELAY_MS(1000);

        // 3. togglePins: 200 ms encendido, 200 ms apagado
        DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
        DELAY_MS(200);
        DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
        DELAY_MS(200);
    }
}
```

| Bloque | Método | Intervalo (s) | LED | Duración | Ciclos (`DELAY_MS`) |
|---|---|---|---|---|---|
| 1 | `DL_GPIO_clearPins()` | 0,0 – 2,0 | Encendido | 2 s | 64 000 000 |
| 1 | `DL_GPIO_setPins()` | 2,0 – 4,0 | Apagado | 2 s | 64 000 000 |
| 2 | `DL_GPIO_writePinsVal(..., 0)` | 4,0 – 5,0 | Encendido | 1 s | 32 000 000 |
| 2 | `DL_GPIO_writePinsVal(..., PIN)` | 5,0 – 6,0 | Apagado | 1 s | 32 000 000 |
| 3 | `DL_GPIO_togglePins()` | 6,0 – 6,2 | Encendido | 200 ms | 6 400 000 |
| 3 | `DL_GPIO_togglePins()` | 6,2 – 6,4 | Apagado | 200 ms | 6 400 000 |

```
LED   ████████████▒▒▒▒▒▒▒▒▒▒▒▒██████▒▒▒▒▒▒█▒│ (se repite)
      0 s         2 s         4 s   5 s   6 s
      └──── bloque 1 ────────┘└ bloque 2 ┘└┘← bloque 3
                                                        █ = encendido   ▒ = apagado (1 carácter ≈ 167 ms)
```

Un ciclo completo dura **6,4 s** y después se repite.

>[!Note]
>Los dos `togglePins()` del bloque 3 dependen del estado anterior: funcionan porque el bloque 2 siempre deja el LED **apagado**, así que el primer *toggle* lo enciende. Si cambias el orden de los bloques, revisa que el bloque de *toggle* siga empezando con el LED apagado. Con `clearPins`/`setPins` y `writePinsVal` no pasa esto, porque fijan el estado sin mirar el anterior.

# Cargar el Programa en la Placa

CCS 12.8 no reconoce el WCH-LinkE (una sonda CMSIS-DAP) como depurador para MSPM0, así que **el botón de *Debug* (`F11`) no sirve con él**. CCS se usa para compilar y OpenOCD para grabar.

## Conexiones Físicas

| WCH-LinkE | WeAct (conector SWD de 4 pines) |
|---|---|
| `SWDIO` | `DIO` (`PA19`) |
| `SWCLK` | `CLK` (`PA20`) |
| `GND` | `G` |
| `3V3` | ❌ **No conectar** |

Alimenta la placa por su USB-C. No conectes también el 3,3 V del WCH-LinkE: tendrías dos fuentes de 3,3 V en paralelo.

>[!Note]
>El WCH-LinkE sale de fábrica en modo RISC-V. Para pasarlo a modo ARM (DAP), mantén pulsado `ModeS` mientras lo conectas al USB. El modo queda guardado. En Linux puedes comprobarlo con `lsusb`: `1a86:8012` es el modo DAP (el correcto) y `1a86:8010`, el RISC-V.

## Preparar OpenOCD
Al instalarlo, el TI OpenOCD no queda en el `PATH`, la lista de carpetas donde el sistema busca los programas. Añade esta línea al final de `~/.bashrc` y **abre una terminal nueva** para que tenga efecto. Puedes abrir el archivo con `nano ~/.bashrc` (guardar: `Ctrl + O` y `Enter`; salir: `Ctrl + X`). Si `echo $SHELL` termina en `zsh`, usa `~/.zshrc`:

```bash
export PATH="$HOME/ti/ti-openocd_1.5.2/openocd/bin:$PATH"
```

>[!Warning]
>No uses el `openocd` de los repositorios de tu distribución (`apt install openocd`): la versión 0.12 no incluye `target/ti_mspm0.cfg` y falla con `Can't find target/ti_mspm0.cfg`.

>[!Note]
>En Linux, si OpenOCD no encuentra el programador o da un error de permisos (`LIBUSB_ERROR_ACCESS`), copia el archivo de permisos que trae y vuelve a conectar el WCH-LinkE:
>```bash
>sudo cp ~/ti/ti-openocd_1.5.2/openocd/share/openocd/contrib/60-openocd.rules /etc/udev/rules.d/
>sudo udevadm control --reload-rules
>```

## Grabar
  - Compila en CCS con `Ctrl + B`.
  - Abre una terminal y entra en la carpeta de tu proyecto con `cd` y la ruta de `Location` ([paso 1](#1-importar-el-proyecto-base)). Dentro debe estar la carpeta `Debug`. Por ejemplo, si `Location` es `/home/ana/workspace_v12/HelloWorld`:
    ```bash
    cd /home/ana/workspace_v12/HelloWorld
    ```
  - Ejecuta:
    ```bash
    openocd -f interface/cmsis-dap.cfg -c "cmsis-dap vid_pid 0x1a86 0x8012" \
            -c "adapter speed 1000" -f target/ti_mspm0.cfg \
            -c "program Debug/HelloWorld.out verify reset exit"
    ```
  - Si todo va bien, al final aparece `** Verified OK **` y el LED empieza a parpadear. Si falla solo la verificación (*verify*), repite el comando: a veces se agota el tiempo de espera aunque el programa se haya grabado bien.

Si usas el proyecto del repositorio en lugar de crear el tuyo, hay un script que hace lo mismo, encuentra OpenOCD aunque no esté en el `PATH` y te avisa si falta compilar. Desde la raíz del repositorio:

```bash
./scripts/flash.sh HelloWorld
```

>[!Warning]
>`flash.sh` graba **la copia del repositorio** (`HelloWorld/HelloWorld`), no el proyecto que hayas creado en tu *workspace*. Esto vale para todos los tutoriales.

## Depurar paso a paso
Es opcional: sirve para detener el programa y ejecutarlo línea a línea. Usa **dos terminales** abiertas en la carpeta del proyecto. La primera se queda ocupada mientras depuras (se cierra con `Ctrl + C`):

  - Terminal 1 (servidor GDB):
    ```bash
    openocd -f interface/cmsis-dap.cfg -c "cmsis-dap vid_pid 0x1a86 0x8012" \
            -c "adapter speed 1000" -f target/ti_mspm0.cfg
    ```
  - Terminal 2:
    ```bash
    gdb-multiarch Debug/HelloWorld.out -ex "target extended-remote :3333" -ex "monitor reset halt" -ex "break main" -ex "continue"
    ```

El programa se detiene al llegar a `main()`. A partir de ahí, escribe estos comandos en la terminal 2:

| Comando de GDB | Qué hace |
|---|---|
| `next` | Ejecuta la línea actual y pasa a la siguiente |
| `step` | Igual, pero entra dentro de las funciones |
| `print variable` | Muestra el valor de una variable |
| `break main.c:33` | Pone un punto de parada (*breakpoint*) en esa línea |
| `continue` | Sigue hasta el próximo *breakpoint*. `Ctrl + C` lo detiene |
| `quit` | Sale de GDB |

>[!Caution]
>No reasignes `PA19`/`PA20` en SysConfig ni toques el módulo `Configuration NVM (NONMAIN)`. Podrías dejar el chip sin acceso SWD. La vía de rescate es el BSL por UART: mantén pulsado `BSL/A18`, pulsa `NRST` y graba por el USB-C.

# ¿Por qué funciona así?

- **Registros atómicos.** Cada puerto tiene registros dedicados para poner a 1 (`DOUTSET31_0`), poner a 0 (`DOUTCLR31_0`) e invertir (`DOUTTGL31_0`). `setPins`, `clearPins` y `togglePins` escriben en ellos en una sola instrucción, sin leer antes el puerto. Por eso no afectan a otros pines aunque una interrupción ocurra justo en medio. `writePinsVal` sí lee, modifica y escribe `DOUT31_0`: no es atómica.
- **`PA0` es *open-drain*.** En el MSPM0G3507, `PA0` y `PA1` son pines *5V Tolerant Open Drain*: pueden llevar el pin a 0 V, pero no a 3,3 V. Para un LED activo en bajo es justo lo que se necesita: en `0` el pin absorbe la corriente y el LED enciende; en `1` el pin queda flotando, no circula corriente y el LED se apaga.
- **¿Dónde está el reloj?** El ejemplo `empty` deja el reloj por defecto: **SYSOSC a 32 MHz**, sin PLL. Por eso `CPUCLK_FREQ` vale `32000000`. La placa no tiene cristales, así que no hay un equivalente al paso de HSE de STM32.
- **`SYSCONFIG_WEAK`.** Las funciones generadas son *weak*: si escribes en `main.c` una función con el mismo nombre (por ejemplo `SYSCFG_DL_GPIO_init`), la tuya sustituye a la generada sin tocar `Debug/`.

# Equivalencia con STM32 HAL

| STM32 HAL | MSPM0 DriverLib | Nota |
|---|---|---|
| `HAL_Init()` + `SystemClock_Config()` + `MX_GPIO_Init()` | `SYSCFG_DL_init()` | Una sola llamada |
| `HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET)` | `DL_GPIO_setPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN)` | |
| `HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET)` | `DL_GPIO_clearPins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN)` | |
| `HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, estado)` | `DL_GPIO_writePinsVal(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN, estado ? GPIO_LEDS_BLUE_PIN : 0)` | |
| `HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13)` | `DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN)` | |
| `HAL_Delay(1000)` | `delay_cycles(CPUCLK_FREQ)` | Depende del reloj; no hay *tick* global |
| `User Label` del pin en CubeMX (`LED`) → `LED_Pin`, `LED_GPIO_Port` | `Name` del grupo y del pin → `GPIO_LEDS_BLUE_PIN`, `GPIO_LEDS_PORT` | |
| Archivo `.ioc` | Archivo `.syscfg` | |

# Resultado Esperado

- Al grabar, el LED azul (`D1`) repite la [secuencia de 6,4 s](#secuencia-completa-de-mainc): 2 s encendido y 2 s apagado, 1 s encendido y 1 s apagado, y un destello rápido de 200 ms encendido y 200 ms apagado. Empieza **encendido**: `SYSCFG_DL_init()` ya deja `PA0` en bajo (`Initial Value = Cleared`) y el primer `DL_GPIO_clearPins()` lo mantiene así.
- Si el LED se queda **siempre encendido**: la CPU está detenida después de `SYSCFG_DL_init()`. Lo más habitual es que GDB la tenga en pausa (`monitor reset halt` o un *breakpoint*); escribe `continue` o pulsa `NRST`.
- Si el LED **no enciende nunca**: comprueba que `SYSCFG_DL_init()` se llama al principio de `main()` y que el pin asignado en SysConfig es `PA0`.
- Si el LED no hace nada y tenías pulsado `BSL/A18` al conectar o al pulsar `NRST`: arrancó el *bootloader*, no tu programa. Suelta el botón y pulsa `NRST`.

# Estructura del Directorio

```
HelloWorld/
├── README.md
├── images/                 # Capturas de SysConfig
└── HelloWorld/             # Proyecto de Code Composer Studio
    ├── main.c              # Parpadeo del LED con los tres métodos
    └── HelloWorld.syscfg   # Configuración del pin del LED
```

# Próximas Implementaciones
- [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/): leer el botón `PA18` y construir un `millis()` con SysTick.
- Subir el reloj a 80 MHz con el SYSPLL.

# Referencias
- [MSPM0 G-Series Technical Reference Manual (SLAU846)](https://www.ti.com/lit/ug/slau846/slau846.pdf), capítulo *GPIO*.
- [MSPM0G3507 Datasheet (SLASEX6)](https://www.ti.com/lit/ds/symlink/mspm0g3507.pdf), tabla de pines del VQFN-32.
- Documentación de DriverLib (incluida en el SDK): `~/ti/mspm0_sdk_2_12_00_08/docs/english/driverlib/mspm0g1x0x_g3x0x_api_guide/`, módulo GPIO.
- Ejemplo base del SDK: `examples/nortos/CUSTOM_BOARD/driverlib/empty_mspm0g3507`.
- [Repositorio de la WeAct MSPM0G3507 Core Board](https://github.com/WeActStudio/WeActStudio.MSPM0G3507CoreBoard) (esquemático y ejemplos).

# Licencia
Este proyecto está bajo la licencia MIT. Consulta el archivo [LICENSE](/LICENSE) para más detalles.
