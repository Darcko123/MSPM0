# Periféricos Básicos en MSPM0

[![License](https://img.shields.io/badge/License-MIT-blue.svg)](https://opensource.org/licenses/MIT)
[![MSPM0](https://img.shields.io/badge/Platform-MSPM0G3507-red)](https://www.ti.com/product/MSPM0G3507)
[![SDK](https://img.shields.io/badge/MSPM0_SDK-2.12.00.08-lightgrey)](https://www.ti.com/tool/MSPM0-SDK)

Tutoriales paso a paso para aprender a usar los periféricos de un microcontrolador con la placa **WeAct MSPM0G3507 Core Board**. Solo necesitas saber lo básico de C: variables, funciones, `if` y `while`. Lo demás se explica por el camino.

## Índice
- [¿Qué es un periférico?](#qué-es-un-periférico)
- [Orden recomendado](#orden-recomendado)
- [Antes de empezar](#antes-de-empezar)
- [Dos formas de seguir un tutorial](#dos-formas-de-seguir-un-tutorial)
- [Usar un proyecto ya hecho](#usar-un-proyecto-ya-hecho)
- [Cómo está organizada cada carpeta](#cómo-está-organizada-cada-carpeta)
- [Cómo leer el código](#cómo-leer-el-código)
- [Glosario](#glosario)
- [Licencia](#licencia)

## ¿Qué es un periférico?
Un **microcontrolador** es un ordenador muy pequeño en un solo chip. Dentro tiene una **CPU**, que ejecuta tu programa, una memoria, y varios **periféricos**: circuitos especializados que hacen un trabajo concreto sin que la CPU tenga que ocuparse de cada detalle. Uno mide tiempo, otro lee tensiones, otro envía mensajes a un PC.

Usar cualquier periférico consiste siempre en lo mismo:

1. **Elegirlo y configurarlo** en SysConfig, una herramienta gráfica: qué pines usa, a qué velocidad va…
2. **Inicializarlo** en el código con `SYSCFG_DL_init()`, que aplica esa configuración.
3. **Arrancarlo**, si hace falta (los timers, por ejemplo, no cuentan hasta que se lo pides).
4. **Usarlo** con las funciones de DriverLib, la biblioteca de Texas Instruments: encender un pin, enviar un byte, leer una tensión…

## Orden recomendado
Cada tutorial da por sabido lo que se explica en los anteriores. Si estás empezando, síguelos en este orden:

| # | Tutorial | Qué aprendes | Qué necesitas además de la placa | Proyecto |
|---|---|---|---|---|
| 1 | [HelloWorld (Blink)](/PerifericosBasicos/HelloWorld/README.md) | Crear un proyecto, configurar un pin de **salida** (GPIO) y grabar la placa | Solo el programador | ✅ |
| 2 | [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md) | Leer un pin de **entrada** (GPIO), filtrar rebotes y medir tiempo | 1 LED y 1 resistencia de 330 Ω | ✅ |
| 3 | [GPIO_Interrupt](/PerifericosBasicos/GPIO_Interrupt/README.md) | Reaccionar a un botón con **interrupciones** | Lo anterior y 1 pulsador | ✅ |
| 4 | [TimerInterrupt](/PerifericosBasicos/TimerInterrupt/README.md) | Hacer tareas periódicas con un **timer** | 1 LED y 1 resistencia de 330 Ω | ✅ |
| 5 | [UART](/PerifericosBasicos/UART/README.md) | Enviar y recibir texto entre la placa y el PC | Convertidor USB a TTL de 3,3 V | ✅ envío, 🚧 recepción |
| 6 | [PWM](/PerifericosBasicos/PWM/README.md) | Regular el brillo de un LED y mover **servomotores** | LED y resistencia; servos y fuente de 5 V | ✅ |
| 7 | [ADC](/PerifericosBasicos/ADC/README.md) | Leer **tensiones** (potenciómetros, sensores analógicos) | Potenciómetro de 10 kΩ y el convertidor USB a TTL | 🚧 |
| 8 | [I2C](/PerifericosBasicos/I2C/README.md) | Hablar con **sensores y pantallas** por dos cables | Un módulo I2C (MPU6050) y el convertidor USB a TTL | 🚧 |

Y dos proyectos que combinan varios periféricos:

| Tutorial | Qué hace | Haz antes |
|---|---|---|
| [MatrixKeypad](/PerifericosBasicos/MatrixKeypad/README.md) | Lee un teclado de 16 teclas y lo muestra en la terminal | 2 y 5 |
| [StepperWithTimer](/PerifericosBasicos/StepperWithTimer/README.md) | Mueve un motor a pasos con velocidad y ángulo controlados | 4 |

✅ El proyecto está en el repositorio, listo para importar. 🚧 Todavía no está: el tutorial trae el código completo y los pasos para crearlo tú.

## Antes de empezar

**Material común a todos los tutoriales**
- Placa **WeAct MSPM0G3507 Core Board V1.0** y un cable USB-C para alimentarla.
- Programador **WCH-LinkE** en modo DAP, con 3 cables hembra-hembra. Es el aparato que copia tu programa del PC a la placa.

**Programas**

| Programa | Para qué sirve |
|---|---|
| [Code Composer Studio (CCS) 12.8.1](https://www.ti.com/tool/CCSTUDIO) | El editor en el que escribes y compilas. Incluye el compilador TI Clang |
| [MSPM0 SDK 2.12.00.08](https://www.ti.com/tool/MSPM0-SDK) | Las bibliotecas (DriverLib) y los ejemplos de TI |
| [SysConfig 1.28.0](https://www.ti.com/tool/SYSCONFIG) | La herramienta gráfica de configuración. Se abre dentro de CCS |
| [TI OpenOCD 1.5.2](https://www.ti.com/tool/download/CCSTUDIO-OPENOCD) | Graba el programa en la placa a través del WCH-LinkE |

Los comandos de los tutoriales están escritos para **Linux** y suponen que instalaste todo en la carpeta `~/ti`, la que proponen los instaladores (`~` es tu carpeta personal). Si usas otra, cambia la ruta.

>[!Note]
>Al abrir un `.syscfg` verás que pone `mspm0_sdk@2.11.00.15`, no `2.12`. No te falta nada: es el número con el que se identifica por dentro el SDK 2.12.00.08.

## Dos formas de seguir un tutorial
- **Crear el proyecto desde cero**, siguiendo el tutorial paso a paso. Es más lento, pero es como se aprende. Recomendado al menos para los tres primeros.
- **Importar el proyecto ya hecho** y leer el tutorial para entenderlo. Más rápido, y útil para comprobar que tu placa y tus conexiones funcionan.

## Usar un proyecto ya hecho
1. Descarga el repositorio, con `git clone https://github.com/Darcko123/MSPM0.git` o con el botón `Code` > `Download ZIP` de GitHub.
2. En CCS, ve a `File` > `Import` > `Code Composer Studio` > `CCS Projects`.
3. En `Select search-directory` elige la carpeta del tutorial (por ejemplo, `MSPM0/PerifericosBasicos/ButtonToggleLed`), marca el proyecto y pulsa `Finish`.
4. Compila con `Ctrl + B`. Se crea la carpeta `Debug/`, con el programa listo para grabar: `Debug/<Proyecto>.out`.
5. Haz las conexiones de la sección *Conexiones Físicas* del tutorial.
6. Graba la placa. Desde una terminal abierta en la carpeta `MSPM0`:
   ```bash
   ./scripts/flash.sh ButtonToggleLed
   ```

El nombre que recibe el script es el del proyecto. `./scripts/flash.sh --help` muestra los disponibles. Las conexiones del programador y qué hacer si falla están en [Cargar el Programa en la Placa](/PerifericosBasicos/HelloWorld/README.md#cargar-el-programa-en-la-placa) del primer tutorial.

>[!Note]
>Algunos proyectos compilan con la optimización `-O2`, la que trae el ejemplo de TI, aunque el tutorial recomiende `0`. Funcionan igual. Si vas a [depurar paso a paso](/PerifericosBasicos/HelloWorld/README.md#depurar-paso-a-paso), bájala como en el [paso 4 del HelloWorld](/PerifericosBasicos/HelloWorld/README.md#4-desactivar-la-optimización).

## Cómo está organizada cada carpeta

```
Tutorial/
├── README.md             # El tutorial
├── images/               # Capturas de SysConfig (si las hay)
└── Proyecto/             # Proyecto de Code Composer Studio (puede haber varios)
    ├── main.c            # El programa: lo que escribes tú
    ├── Proyecto.syscfg   # La configuración de pines y periféricos, hecha con SysConfig
    ├── targetConfigs/    # Archivos de CCS. No hace falta tocarlos
    └── Debug/            # Lo crea CCS al compilar. No está en el repositorio
```

Todos los tutoriales siguen el mismo orden: qué es el periférico y para qué sirve, componentes, conceptos, configuración en SysConfig, conexiones, código explicado, cómo grabarlo, resultado esperado y qué revisar si algo falla.

Las secciones **¿Por qué funciona así?** y **Equivalencia con STM32 HAL** son material extra: la primera entra en detalles internos y la segunda es para quien ya ha usado un STM32. Puedes saltártelas en la primera lectura.

## Cómo leer el código

| Si ves… | Significa |
|---|---|
| `SYSCFG_DL_init()` | Aplica todo lo configurado en SysConfig. Siempre es la primera línea de `main()` |
| `DL_GPIO_…`, `DL_TimerG_…`, `DL_UART_Main_…` | Funciones de DriverLib. El prefijo dice a qué periférico pertenecen |
| `LEDS_PORT`, `UART_0_INST`, `TIMER_BLUE_INST` | Macros que SysConfig crea a partir de los nombres que tú pones |
| `DELAY_MS(500)` | Macro propia: espera 500 ms sin hacer nada más |
| `UART_Transmit()`, `millis()`, `Servo_SetAngle()` | Funciones propias, escritas en el `main.c` del ejemplo |
| `…_IRQHandler`, `SysTick_Handler` | Funciones que llama el hardware, no tu código, cuando ocurre una interrupción |
| `static` delante de una función o variable global | Solo se usa dentro de ese archivo |
| `/* USER CODE BEGIN … */` | Solo comentarios, una costumbre de STM32 para ordenar el archivo. No hacen nada |

>[!Note]
>En unos proyectos el grupo de LEDs se llama `GPIO_LEDS` y en otros, `LEDS`. Es solo un nombre: las macros empiezan por `GPIO_LEDS_` o por `LEDS_`. Fíjate en cuál usa cada tutorial si copias código de uno a otro.

## Glosario

**Electricidad y pines**

| Término | Qué significa |
|---|---|
| **Pin** | Cada una de las patillas del chip. `PA18` es el pin 18 del **puerto** A (un puerto es un grupo de hasta 32 pines). En las tablas, "pin 22" es la posición física de la patilla en el chip, un número distinto |
| **Alto / bajo** (1 / 0) | Los dos valores de un pin digital: 3,3 V y 0 V |
| **GND** (tierra, masa) | La referencia de 0 V. Todo lo que conectes entre sí tiene que compartirla |
| **Activo en alto / en bajo** | Con qué valor "funciona" algo. Un LED activo en bajo se enciende con un `0` |
| **Pull-up / pull-down** | Resistencia que fija el valor de un pin cuando nadie lo controla: *pull-up* lo lleva a 1 y *pull-down*, a 0 |
| **Pin flotante** | Pin de entrada sin nada que fije su valor. Lee unos y ceros al azar |
| **Push-pull** | Salida normal: el pin puede dar tanto 3,3 V como 0 V |
| **Drenador abierto** (*open-drain*) | Salida que solo puede llevar la línea a 0 V. El 1 lo tiene que poner una *pull-up* |
| **Ánodo / cátodo** | Las patas de un LED: la larga (+) y la corta (−). La corriente entra por el ánodo |
| **Rebote** (*bounce*) | Al pulsar un botón, el contacto se abre y se cierra varias veces durante unos milisegundos |
| **Flanco** | El instante en que una señal cambia: de subida (0 → 1) o de bajada (1 → 0) |
| **Protoboard** | Placa con agujeros para conectar componentes sin soldar |

**Programación**

| Término | Qué significa |
|---|---|
| **Compilar** | Convertir tu código C en el programa que entiende el chip (el archivo `.out`) |
| **Grabar** (*flash*) | Copiar ese programa a la memoria **flash** del chip, que no se borra al quitar la alimentación |
| **Macro** (`#define`) | Un nombre que el compilador sustituye por un texto o valor antes de compilar |
| **Hexadecimal** (`0x40`) | Forma corta de escribir números binarios: cada cifra (0-9, A-F) son 4 bits. `0x40` = `0100 0000` = 64 |
| **Bit, byte** | Un bit es un 0 o un 1. Un byte son 8 bits |
| **Máscara** | Número en el que cada bit a 1 señala un elemento. Se explica en el [HelloWorld](/PerifericosBasicos/HelloWorld/README.md#1-usando-dl_gpio_clearpins-y-dl_gpio_setpins) |
| **`uint8_t`, `uint16_t`, `uint32_t`** | Enteros sin signo de 8, 16 y 32 bits: hasta 255, 65 535 y unos 4295 millones |
| **`volatile`** | Avisa al compilador de que una variable puede cambiar fuera del código que está viendo, por ejemplo en una interrupción |
| **Buffer** | Arreglo donde se guardan datos de paso, mientras se envían o se reciben |
| **Bloqueante** | Función que no regresa hasta terminar. Mientras tanto el programa no hace nada más |
| **Polling** | Preguntar una y otra vez "¿ya está?" |
| **Interrupción** | Aviso del hardware que detiene un momento el programa para atender algo |
| **ISR** (*handler*) | La función que se ejecuta cuando llega una interrupción |
| **Callback** | Función que escribes tú y a la que llama otro código cuando ocurre algo |
| **Bandera** (*flag*) | Bit o variable que indica que algo ha ocurrido |
| **Símbolo *weak*** | Función "de repuesto": si tú escribes otra con el mismo nombre, se usa la tuya |
| **Depurar** (*debug*) | Detener el programa y ejecutarlo línea a línea para buscar un fallo. Un ***breakpoint*** es el punto donde se detiene y **GDB** es el programa que lo hace |

**El microcontrolador y sus herramientas**

| Término | Qué significa |
|---|---|
| **Registro** | Casilla de memoria conectada al hardware. Escribir en ella cambia el comportamiento de un periférico. DriverLib lo hace por ti |
| **GPIO** | *General Purpose Input/Output*: el periférico que maneja los pines como entradas o salidas digitales |
| **IOMUX** | El "selector" que decide qué periférico usa cada pin |
| **DriverLib** | La biblioteca de funciones de TI (`DL_…`) |
| **SysConfig** | La herramienta gráfica de configuración. Guarda un `.syscfg` y genera `ti_msp_dl_config.c` y `.h` |
| **Reloj** | Señal que marca el ritmo del chip. A 32 MHz son 32 millones de **ciclos** por segundo, uno cada 31,25 ns |
| **`SYSOSC`, `MCLK`, `BUSCLK`, `ULPCLK`** | El oscilador interno y los relojes que salen de él: el de la CPU y los de los periféricos. En estos tutoriales todos van a 32 MHz |
| **Timer** | Contador que avanza solo con el reloj. Sirve para medir tiempo |
| **Divisor y *prescaler*** | Reducen la frecuencia de un reloj para que un timer cuente más despacio |
| **SysTick** | Timer sencillo que trae la propia CPU. Aquí se usa para contar milisegundos |
| **NVIC** | La parte de la CPU que decide qué interrupciones se atienden y con qué prioridad |
| **Vector** | Entrada de la tabla que indica qué ISR corresponde a cada interrupción |
| **FIFO** | Pequeña cola en el hardware: el primer dato que entra es el primero que sale |
| **DMA** | Periférico que copia datos por su cuenta, sin que intervenga la CPU |
| **Cortex-M0+** | El modelo de CPU que lleva este chip, diseñado por ARM. **CMSIS** es la biblioteca básica de ARM para usarla (`NVIC_EnableIRQ()`, `__WFI()`) |
| **`__WFI()`** | *Wait For Interrupt*: duerme la CPU hasta la siguiente interrupción, para ahorrar energía |
| **SWD** | Los dos cables (`SWDIO` y `SWCLK`) por los que se graba y se depura el chip |
| **OpenOCD** | El programa del PC que habla con el chip a través del programador |
| **BSL / *bootloader*** | Programa de fábrica que permite grabar el chip por UART. Arranca si `PA18` (el botón de la placa) está pulsado al encender |
| **Datasheet, TRM y erratas** | La hoja de datos del chip, su manual detallado y la lista de sus fallos conocidos |
| **HAL, CubeMX** | Los equivalentes a DriverLib y SysConfig en los microcontroladores STM32 |

## Licencia
Este proyecto está bajo la licencia MIT. Consulta el archivo [LICENSE](/LICENSE) para más detalles.
