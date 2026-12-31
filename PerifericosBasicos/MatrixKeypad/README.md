# Teclado Matricial 4x4 (MatrixKeypad) en MSPM0

[![License](https://img.shields.io/badge/License-MIT-blue.svg)](https://opensource.org/licenses/MIT)
[![MSPM0](https://img.shields.io/badge/Platform-MSPM0G3507-red)](https://www.ti.com/product/MSPM0G3507)
[![SDK](https://img.shields.io/badge/MSPM0_SDK-2.12.00.08-lightgrey)](https://www.ti.com/tool/MSPM0-SDK)

## Índice
- [Teclado Matricial 4x4 (MatrixKeypad) en MSPM0](#teclado-matricial-4x4-matrixkeypad-en-mspm0)
  - [Índice](#índice)
  - [Introducción](#introducción)
  - [¿Qué es un teclado matricial y para qué sirve?](#qué-es-un-teclado-matricial-y-para-qué-sirve)
  - [Características Principales](#características-principales)
  - [Componentes Requeridos](#componentes-requeridos)
- [Funcionamiento de un Teclado Matricial](#funcionamiento-de-un-teclado-matricial)
  - [Escaneo por filas](#escaneo-por-filas)
  - [Rebote mecánico](#rebote-mecánico)
- [Configuración del Proyecto en CCS](#configuración-del-proyecto-en-ccs)
  - [1. Crear el Proyecto](#1-crear-el-proyecto)
  - [2. Configurar las Filas](#2-configurar-las-filas)
  - [3. Configurar las Columnas](#3-configurar-las-columnas)
  - [4. Configurar el SysTick, el UART y el LED](#4-configurar-el-systick-el-uart-y-el-led)
  - [5. Generar el Código](#5-generar-el-código)
  - [6. Conexiones Físicas](#6-conexiones-físicas)
- [Implementación del Escaneo](#implementación-del-escaneo)
  - [Mapa de teclas](#mapa-de-teclas)
  - [Función `Read_Keypad()`](#función-read_keypad)
  - [Parámetros de temporización](#parámetros-de-temporización)
  - [Bucle principal](#bucle-principal)
- [Interfaz en la Terminal](#interfaz-en-la-terminal)
  - [Partes fijas y partes variables](#partes-fijas-y-partes-variables)
  - [Por qué se redibuja por secciones](#por-qué-se-redibuja-por-secciones)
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
Este proyecto lee un **teclado matricial 4x4** con la **WeAct MSPM0G3507 Core Board** y muestra las teclas en una terminal serial. El objetivo es aprender a leer 16 teclas con solo 8 pines, a filtrar los **rebotes mecánicos** (*debounce*) y a controlar la repetición cuando una tecla se mantiene pulsada.

Es la versión MSPM0 del [tutorial de MatrixKeypad en STM32](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/MatrixKeypad). El algoritmo de escaneo es el mismo; cambian dos cosas:
- **La base de tiempo.** DriverLib no tiene `HAL_GetTick()`, así que se usa un `millis()` propio basado en el SysTick.
- **La salida.** En lugar de una sola línea `KEY = 5`, la terminal muestra una interfaz con colores: tecla actual, historial de las últimas 10 teclas, total de pulsaciones y distribución del teclado.

>[!Tip]
>Este tutorial parte del [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md) (entradas, `millis()` y anti-rebote) y del [UART](/PerifericosBasicos/UART/README.md) (`UART_Transmit()`, colores ANSI y terminal serial). Si no los has hecho, empieza por ahí: aquí no se repiten esas explicaciones.

## ¿Qué es un teclado matricial y para qué sirve?
Es un conjunto de botones conectados en **filas y columnas** en lugar de uno a uno, para ahorrar pines: 16 teclas con solo 8 pines. Es el teclado de las alarmas, las cerraduras electrónicas y las calculadoras.

A cambio, el programa no puede leer una tecla directamente. Tiene que **escanear**: activar las filas de una en una y mirar qué columna responde, muchas veces por segundo.

**Pasos generales para leerlo**
1. En SysConfig, configura las filas como **salidas** y las columnas como **entradas con *pull-up*** (pasos [2](#2-configurar-las-filas) y [3](#3-configurar-las-columnas)).
2. Pon una fila a `0` y las demás a `1`.
3. Lee las columnas: la que esté a `0` indica la tecla pulsada.
4. Repite con las demás filas y filtra los rebotes.

De los pasos 2 a 4 se encarga la función [`Read_Keypad()`](#función-read_keypad).

>[!Tip]
>Si algún término no te suena, búscalo en el [glosario](/PerifericosBasicos/README.md#glosario).

## Características Principales
- ✅ Lectura de un teclado matricial 4x4 con 8 pines GPIO.
- ✅ Columnas como entradas con la **pull-up interna**, sin resistencias externas.
- ✅ Escaneo por filas con `DL_GPIO_clearPins()`, `DL_GPIO_setPins()` y `DL_GPIO_readPins()`.
- ✅ Anti-rebote por software con `millis()`.
- ✅ Repetición controlada al mantener una tecla pulsada.
- ✅ Interfaz por **UART** a 115200 baudios con colores ANSI, historial y contador.
- ✅ Redibujado por secciones, para reducir el tiempo que el UART bloquea el escaneo.

## Componentes Requeridos
- [Code Composer Studio 12.8.1](https://www.ti.com/tool/CCSTUDIO) con TI Clang 3.2.2.LTS.
- [MSPM0 SDK 2.12.00.08](https://www.ti.com/tool/MSPM0-SDK) y [SysConfig 1.28.0](https://www.ti.com/tool/SYSCONFIG).
- Placa WeAct MSPM0G3507 Core Board V1.0 (MSPM0G3507SRHBR, VQFN-32).
- WCH-LinkE en modo DAP y [TI OpenOCD](https://www.ti.com/tool/download/CCSTUDIO-OPENOCD) 1.5.2 (igual que en el [Blink](/PerifericosBasicos/HelloWorld/README.md#cargar-el-programa-en-la-placa)).
- **Teclado matricial 4x4** (de membrana o de botones).
- **4 resistencias de 330 Ω a 1 kΩ** (recomendadas), una para cada fila. Protegen los pines si se pulsan dos teclas a la vez.
- Un programa de terminal serial con soporte de **ANSI y UTF-8**: `picocom` en Linux o PuTTY en Windows.
- Protoboard y cables.
- Cable USB-C de datos: alimenta la placa y lleva los mensajes a la terminal.

# Funcionamiento de un Teclado Matricial
Un teclado matricial es una **malla de filas y columnas** con un pulsador en cada cruce. Al presionar una tecla, su fila queda conectada con su columna:

```
              C1     C2     C3     C4
              │      │      │      │
      R1 ─────1──────2──────3──────A
              │      │      │      │
      R2 ─────4──────5──────6──────B
              │      │      │      │
      R3 ─────7──────8──────9──────C
              │      │      │      │
      R4 ─────*──────0──────#──────D
```

Con un pin por tecla harían falta 16 pines. Con la matriz bastan **8** (4 filas + 4 columnas).

## Escaneo por filas
Las filas son **salidas** y las columnas, **entradas con pull-up**. Si no hay ninguna tecla pulsada, la pull-up mantiene cada columna en `1`. Para saber qué tecla está pulsada, el programa pone **una sola fila en `0`** y lee las cuatro columnas: si una está en `0`, la tecla pulsada es la del cruce.

Por ejemplo, con la tecla `6` (fila 2, columna 3) pulsada:

| Paso | R1 | R2 | R3 | R4 | C1 | C2 | C3 | C4 | Resultado |
|---|---|---|---|---|---|---|---|---|---|
| 1 | **0** | 1 | 1 | 1 | 1 | 1 | 1 | 1 | Nada en la fila 1 |
| 2 | 1 | **0** | 1 | 1 | 1 | 1 | **0** | 1 | Fila 2, columna 3 → `6` |
| 3 | 1 | 1 | **0** | 1 | 1 | 1 | 1 | 1 | Nada en la fila 3 |
| 4 | 1 | 1 | 1 | **0** | 1 | 1 | 1 | 1 | Nada en la fila 4 |

## Rebote mecánico
Al cerrarse, los contactos de una tecla rebotan y generan varias transiciones en pocos milisegundos. Sin anti-rebote, una sola pulsación se contaría varias veces. Aquí se resuelve ignorando el teclado durante un tiempo (`DEBOUNCE_TIME`, 50 ms) después de cada tecla aceptada.

# Configuración del Proyecto en CCS

## 1. Crear el Proyecto
Sigue los pasos 1 a 3 del [Blink](/PerifericosBasicos/HelloWorld/README.md#configuración-del-proyecto-en-ccs) con estos nombres:

  | Elemento | Nombre original | Nombre nuevo |
  |---|---|---|
  | Proyecto | `empty_mspm0g3507_nortos_ticlang` | `MatrixKeypad` |
  | Código fuente | `empty_mspm0g3507.c` | `main.c` |
  | Configuración | `empty_mspm0g3507.syscfg` | `MatrixKeypad.syscfg` |

  No te olvides de cambiar el encapsulado a **`VQFN-32(RHB)`**.

  Copia también [`ANSII_Codes.h`](/PerifericosBasicos/MatrixKeypad/MatrixKeypad/ANSII_Codes.h) a la carpeta del proyecto: contiene las macros de colores y de control del cursor.

  >[!Note]
  >Este proyecto compila con la optimización por defecto (`-O2`). Si vas a depurar paso a paso, bájala a **`0`** como en el [paso 4 del Blink](/PerifericosBasicos/HelloWorld/README.md#4-desactivar-la-optimización).

  >[!Tip]
  >¿Prefieres partir del proyecto ya hecho? Impórtalo como se explica en [Usar un proyecto ya hecho](/PerifericosBasicos/README.md#usar-un-proyecto-ya-hecho). Los pasos siguientes te servirán para entender su configuración.

  >[!Warning]
  >**Cambia el pin de `C3`, tanto si creas el proyecto como si lo importas.** El proyecto del repositorio usa `PA2`, que **en la WeAct V1.0 no sale a los conectores** (solo va a una resistencia de 100 kΩ y a un punto de prueba). Sin el cambio, las teclas `3`, `6`, `9` y `#` no se pueden cablear.
  >
  >Si lo importaste: abre `MatrixKeypad.syscfg`, entra en `GPIO` > `COLUMNS` > `C3`, pon `Assigned Pin` en **`12`**, guarda y compila. `main.c` funciona igual porque usa las macros de SysConfig; solo su comentario inicial seguirá diciendo `PA2`.

## 2. Configurar las Filas
  - En SysConfig, añade un módulo `GPIO` y ponle como nombre **`ROWS`**.
  - En `Group Pins`, pulsa `ADD` hasta tener cuatro pines y configúralos:

  | `Name` | `Direction` | `Initial Value` | `Assigned Port` | `Assigned Pin` | Pin del chip |
  |---|---|---|---|---|---|
  | `R4` | `Output` | `Cleared` | `PORTA` | `5` | 9 |
  | `R3` | `Output` | `Cleared` | `PORTA` | `6` | 10 |
  | `R2` | `Output` | `Cleared` | `PORTA` | `7` | 11 |
  | `R1` | `Output` | `Cleared` | `PORTA` | `8` | 12 |

  El valor inicial no importa: `Read_Keypad()` pone todas las filas en `1` antes de cada escaneo.

## 3. Configurar las Columnas
Añade otro módulo `GPIO` llamado **`COLUMNS`**, también con cuatro pines:

  | `Name` | `Direction` | `Internal Resistor` | `Assigned Port` | `Assigned Pin` | Pin del chip |
  |---|---|---|---|---|---|
  | `C4` | `Input` | `Pull-Up Resistor` | `PORTA` | `9` | 13 |
  | `C3` | `Input` | `Pull-Up Resistor` | `PORTA` | `12` (el proyecto del repositorio trae `2`, ver el [paso 1](#1-crear-el-proyecto)) | 16 |
  | `C2` | `Input` | `Pull-Up Resistor` | `PORTA` | `3` | 7 |
  | `C1` | `Input` | `Pull-Up Resistor` | `PORTA` | `4` | 8 |

  `Internal Resistor` está dentro de `Digital IOMUX Features`, que viene plegado.

  >[!Important]
  >La **pull-up es imprescindible** en las cuatro columnas. Sin ella, una columna sin tecla pulsada queda flotando y el programa detecta teclas que nadie ha presionado.

  >[!Note]
  >`PA3` a `PA6` son también los pines para cristales externos (`LFXT` y `HFXT`), unos componentes que dan un reloj más preciso. En la WeAct quedan libres porque la placa no lleva cristales. En otra placa, compruébalo antes de usarlos.

## 4. Configurar el SysTick, el UART y el LED
Estos tres módulos se configuran igual que en los tutoriales anteriores:

  | Módulo | Nombre | Configuración | Dónde se explica |
  |---|---|---|---|
  | `SYSTICK` | — | `Period` = `32000` (1 ms), con interrupción y arranque habilitados | [ButtonToggleLed, paso 4](/PerifericosBasicos/ButtonToggleLed/README.md#4-configurar-el-systick) |
  | `UART` | `UART_0` | `115200`, 8N1, `Enable FIFOs` ✅, TX en `PA10` y RX en `PA11` | [UART, paso 2](/PerifericosBasicos/UART/README.md#2-configurar-el-uart) |
  | `GPIO` | `LEDS` | Pin `BLUE`, salida en `PA0`, `Initial Value` = `Set` | [GPIO_Interrupt, paso 2](/PerifericosBasicos/GPIO_Interrupt/README.md#2-configurar-los-leds) |

  El LED azul queda configurado pero `main.c` no lo usa: `Set` lo mantiene **apagado**, porque es activo en bajo.

  Comprueba en el dibujo del chip que los pines 1 (`PA0`) y 7 a 16 (`PA3` a `PA12`) están en verde.

## 5. Generar el Código
Compila con `Ctrl + B`. En `Debug/syscfg/ti_msp_dl_config.h` aparecen las macros del teclado:

  ```C
  #define ROWS_PORT          (GPIOA)
  #define ROWS_R4_PIN        (DL_GPIO_PIN_5)
  #define ROWS_R3_PIN        (DL_GPIO_PIN_6)
  #define ROWS_R2_PIN        (DL_GPIO_PIN_7)
  #define ROWS_R1_PIN        (DL_GPIO_PIN_8)

  #define COLUMNS_PORT       (GPIOA)
  #define COLUMNS_C4_PIN     (DL_GPIO_PIN_9)
  #define COLUMNS_C3_PIN     (DL_GPIO_PIN_12)
  #define COLUMNS_C2_PIN     (DL_GPIO_PIN_3)
  #define COLUMNS_C1_PIN     (DL_GPIO_PIN_4)
  ```

  Y en `ti_msp_dl_config.c`, la inicialización de cada pin (se muestra uno de cada grupo):

  ```C
  DL_GPIO_initDigitalOutput(ROWS_R4_IOMUX);

  DL_GPIO_initDigitalInputFeatures(COLUMNS_C4_IOMUX,
       DL_GPIO_INVERSION_DISABLE, DL_GPIO_RESISTOR_PULL_UP,
       DL_GPIO_HYSTERESIS_DISABLE, DL_GPIO_WAKEUP_DISABLE);
  ```

  Comprueba que las cuatro columnas tienen `DL_GPIO_RESISTOR_PULL_UP`.

## 6. Conexiones Físicas

**Teclado.** En los teclados 4x4 de membrana más comunes, mirando las teclas de frente y con el conector hacia abajo, los pines van de izquierda a derecha en este orden:

  | Conector del teclado | Señal | WeAct MSPM0G3507 |
  |---|---|---|
  | 1 | `R1` (fila `1 2 3 A`) | `PA8` |
  | 2 | `R2` (fila `4 5 6 B`) | `PA7` |
  | 3 | `R3` (fila `7 8 9 C`) | `PA6` |
  | 4 | `R4` (fila `* 0 # D`) | `PA5` |
  | 5 | `C1` (columna `1 4 7 *`) | `PA4` |
  | 6 | `C2` (columna `2 5 8 0`) | `PA3` |
  | 7 | `C3` (columna `3 6 9 #`) | `PA12` (después del cambio del [paso 1](#1-crear-el-proyecto)) |
  | 8 | `C4` (columna `A B C D`) | `PA9` |

  Los seis primeros van a pines consecutivos (`PA8` a `PA3`); **`C3` y `C4` rompen el orden**. En cada fila, intercala una resistencia de 330 Ω a 1 kΩ entre el pin y el teclado. El programa funciona sin ellas, pero protegen los pines si se pulsan dos teclas de la misma columna (ver [Limitaciones](#limitaciones)). El teclado no necesita alimentación ni `GND`.

  >[!Tip]
  >El orden del conector cambia según el fabricante. Para comprobarlo, usa un multímetro en modo continuidad (pita si dos puntos están conectados): con la tecla `1` pulsada solo deben conducir los pines de `R1` y `C1`; con la tecla `D`, los de `R4` y `C4`.

**Terminal.** Usa el propio cable USB-C de la placa: no hay que conectar nada más (ver el [UART](/PerifericosBasicos/UART/README.md#5-conexiones-físicas)).

# Implementación del Escaneo
Esta sección explica las partes principales. El código completo está en [`main.c`](/PerifericosBasicos/MatrixKeypad/MatrixKeypad/main.c).

>[!Important]
>Si creaste el proyecto desde cero, **copia todo el contenido de [`main.c`](/PerifericosBasicos/MatrixKeypad/MatrixKeypad/main.c) en el tuyo** (borra antes el del ejemplo) y vuelve a compilar. Los fragmentos de esta sección están recortados para explicarlos y no compilan por separado.

## Mapa de teclas
Una matriz relaciona cada cruce con su carácter. Si las teclas de tu teclado tienen otros símbolos impresos, solo hay que cambiar esta tabla:

```C
static const char keyMap[4][4] =
{
 {'1', '2', '3', 'A'}, // Fila 1
 {'4', '5', '6', 'B'}, // Fila 2
 {'7', '8', '9', 'C'}, // Fila 3
 {'*', '0', '#', 'D'}  // Fila 4
};
```

Los puertos y los pines también van en arreglos (`rowPorts`, `rowPins`, `colPorts`, `colPins`), en el mismo orden que la matriz. Así el escaneo son dos bucles `for` y no 16 comprobaciones escritas a mano.

## Función `Read_Keypad()`
Devuelve el carácter de la tecla cuando **acepta una pulsación** y `0` en cualquier otro caso. Esta es su estructura, resumida:

```C
char Read_Keypad(void)
{
    uint32_t currentTime = millis();

    // 1. Anti-rebote: no lee si la última tecla se aceptó hace menos de 50 ms
    if ((currentTime - lastKeyTime) < DEBOUNCE_TIME)
    {
        return 0;
    }

    // 2. Todas las filas en HIGH
    for(int i = 0; i < 4; i++)
    {
        DL_GPIO_setPins(rowPorts[i], rowPins[i]);
    }

    for(int row = 0; row < 4; row++)
    {
        // 3. Activa una sola fila (LOW) y espera a que la señal se estabilice
        DL_GPIO_clearPins(rowPorts[row], rowPins[row]);
        DELAY_MS(1);

        // 4. Lee las cuatro columnas
        for(int col = 0; col < 4; col++)
        {
            if(DL_GPIO_readPins(colPorts[col], colPins[col]) == 0)
            {
                pressedKey = keyMap[row][col];

                // 5. La acepta si es otra tecla o si ya pasó el tiempo de repetición
                if(pressedKey != lastKey || (currentTime - lastKeyTime) > KEY_REPEAT_TIME)
                {
                    lastKey = pressedKey;
                    lastKeyTime = currentTime;
                    /* ... restaura todas las filas a HIGH ... */
                    return pressedKey;
                }
            }
        }

        // 6. Restaura la fila antes de pasar a la siguiente
        DL_GPIO_setPins(rowPorts[row], rowPins[row]);
    }

    // 7. Sin teclas aceptadas durante 500 ms: olvida la última
    if((currentTime - lastKeyTime) > KEY_RELEASE_TIME)
    {
        lastKey = 0;
    }

    return 0;
}
```

>[!Important]
>`DL_GPIO_readPins()` devuelve la **máscara** del pin, no `0` o `1`. Compararla con `== 0` (tecla pulsada) es correcto; compararla con `== 1` fallaría en todas las columnas.

## Parámetros de temporización

```C
#define DEBOUNCE_TIME       50      // Tiempo mínimo entre lecturas de teclas
#define KEY_REPEAT_TIME     200     // Tiempo antes de permitir la repetición de la misma tecla
#define KEY_RELEASE_TIME    500     // Tiempo de espera antes de borrar la última tecla
```

Los tres se miden desde la **última tecla aceptada**:

| Tiempo transcurrido | Otra tecla | La misma tecla |
|---|---|---|
| Menos de 50 ms | Ignorada | Ignorada |
| De 50 a 200 ms | **Aceptada** | Ignorada |
| Más de 200 ms | **Aceptada** | **Aceptada** (repetición o nueva pulsación) |
| Más de 500 ms sin aceptar ninguna | `lastKey` vuelve a `0` y la pantalla muestra `[Esperando...]` | |

De aquí salen dos comportamientos:
- **Mantener una tecla pulsada la repite** unas 5 veces por segundo, y cada repetición cuenta en el historial y en el total. Si quieres una sola detección por pulsación, tienes que esperar a que se suelte (ver [Próximas Implementaciones](#próximas-implementaciones)).
- **`KEY_RELEASE_TIME` controla sobre todo la pantalla**: es lo que tarda en desaparecer la tecla después de soltarla. Para volver a pulsar la misma tecla basta con `KEY_REPEAT_TIME`.

>[!Tip]
>Cada teclado rebota de forma distinta. Si una pulsación corta cuenta dos veces, sube `KEY_REPEAT_TIME`. Si al escribir rápido se pierden repeticiones de la misma tecla, bájalo.

## Bucle principal

```C
while (1)
{
    // Escanea la matriz del teclado para detectar pulsaciones de teclas
    keyPressed = Read_Keypad();

    if (keyPressed != 0)
    {
        AddToHistory(keyPressed);
    }

    if (keyPressed != 0 || lastKey != shownKey)
    {
        Terminal_Update(lastKey);            // Hay algo nuevo que mostrar
        shownKey = lastKey;
    }
    else if ((millis() - lastRefreshTime) > UI_REFRESH_TIME)
    {
        lastRefreshTime = millis();
        /* ... redibuja la siguiente sección de la interfaz ... */
    }

    // Pequeña pausa para evitar uso excesivo de CPU
    DELAY_MS(10);
}
```

`shownKey` guarda lo que hay en pantalla. La condición `lastKey != shownKey` detecta que la tecla se ha soltado, que es el único cambio que `Read_Keypad()` no comunica con su valor de retorno.

El historial es un **buffer circular** de 10 posiciones: `AddToHistory()` escribe en `historyIndex` y avanza con `% HISTORY_SIZE`, de modo que la tecla nueva sustituye a la más antigua sin mover las demás.

# Interfaz en la Terminal

## Partes fijas y partes variables
La pantalla ocupa **35 filas x 58 columnas** y no se borra cada vez que cambia algo. Se divide en dos:

| Parte | Quién la dibuja | Filas |
|---|---|---|
| Fija: título, recuadros, distribución del teclado | `uiSections[]`, textos constantes en flash | El resto |
| Variable: tecla actual, historial y total | `Terminal_Update()` | 5-7, 12 y 18 |

`Terminal_Update()` lleva el cursor directamente a cada fila con `CURSOR_POS(fila, columna)` y escribe encima. Así solo se envía lo que cambia y la pantalla no parpadea.

Cada línea termina en la macro `EOL`, que restablece el color, borra lo que quede a la derecha y baja de línea:

```C
#define EOL           COLOR_RESET CLEAR_TO_LINE_END "\r\n"
```

## Por qué se redibuja por secciones
Mientras el UART transmite, el programa no escanea el teclado. A 115200 baudios cada byte tarda ~87 µs, y los caracteres de los recuadros (`═`, `│`, `┌`…) ocupan **3 bytes** cada uno en UTF-8:

| Qué se envía | Bytes | Tiempo |
|---|---|---|
| Título | 424 | 37 ms |
| Historial (recuadro) | 583 | 51 ms |
| Estadísticas (recuadro) | 584 | 51 ms |
| Distribución del teclado y pie | 1689 | 147 ms |
| **Las cuatro secciones seguidas** | **3280** | **285 ms** |
| `Terminal_Update()` | ~580 | ~50 ms |

Por eso, al pulsar una tecla solo se llama a `Terminal_Update()`. Las partes fijas se vuelven a enviar **de una en una**, cada 500 ms y solo si no hay cambios que mostrar. Este refresco sirve para que la interfaz aparezca completa aunque abras la terminal con el programa ya en marcha: tarda unos 2,5 s.

# Cargar el Programa en la Placa
Igual que en el [Blink](/PerifericosBasicos/HelloWorld/README.md#cargar-el-programa-en-la-placa), cambiando el nombre del `.out`:

```bash
openocd -f interface/cmsis-dap.cfg -c "cmsis-dap vid_pid 0x1a86 0x8012" \
        -c "adapter speed 1000" -f target/ti_mspm0.cfg \
        -c "program Debug/MatrixKeypad.out verify reset exit"
```

Si importaste el proyecto del repositorio, también puedes usar su script, desde la raíz (después de cambiar `C3` y compilar):

```bash
./scripts/flash.sh MatrixKeypad
```

Después abre la terminal en una ventana de **al menos 35 filas x 58 columnas**:

```bash
picocom -b 115200 /dev/ttyUSB0
```

En PuTTY, comprueba que `Window` > `Translation` > `Remote character set` está en `UTF-8` y ajusta el tamaño en `Window` (por defecto son 24 filas).

>[!Note]
>La interfaz oculta el cursor. Si al salir de `picocom` tu terminal sigue sin cursor, recupéralo con `tput cnorm`.

>[!Caution]
>**No mantengas pulsado el botón de `PA18` al grabar, al pulsar `NRST` ni al conectar la placa**: arrancaría el *bootloader* en lugar de tu programa (ver el [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md#cargar-el-programa-en-la-placa)).

# ¿Por qué funciona así?

- **Lógica invertida.** La pull-up pone la columna en `1` en reposo, así que una tecla pulsada se lee como `0`. Es la misma idea que un botón entre el pin y GND, pero aquí el "GND" es la fila que está activa en ese momento.
- **Una sola fila activa.** Si todas las filas estuvieran en `0` a la vez, se sabría la columna pero no la fila.
- **La espera de 1 ms.** La pull-up interna es débil, y la columna tarda en volver a `1` por la capacidad de los cables. 1 ms sobra para que se estabilice, y fija la duración del escaneo: 4 filas x 1 ms ≈ **4 ms**. Con la pausa de 10 ms, cada vuelta del bucle dura unos 14 ms si no hay nada que transmitir.
- **Sin `volatile` en `lastKeyTime`.** Solo la usa `main()`. La que modifica la interrupción es `g_msTicks`, y esa sí es `volatile`.
- **Restas y no sumas.** `currentTime - lastKeyTime` funciona aunque `millis()` se desborde a los 49,7 días (ver el [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md#desbordamiento-a-los-497-días)).
- **EOT, no BUSY.** `UART_Transmit()` espera la bandera EOT, así que el teclado sigue funcionando aunque el pin RX esté sin conectar (ver [la trampa del bit BUSY](/PerifericosBasicos/UART/README.md#la-trampa-de-transmitdatablocking-y-el-bit-busy)).

# Limitaciones
- **Una tecla a la vez.** Si mantienes dos teclas pulsadas, el programa las ve como teclas distintas de la anterior y las registra **alternadas** (`1`, `5`, `1`, `5`…), sin esperar los 200 ms de repetición.
- **Teclas fantasma.** Con tres teclas pulsadas que formen las esquinas de un rectángulo (por ejemplo `1`, `2` y `4`), la corriente encuentra un camino hasta la cuarta (`5`) y puede detectarse sin que nadie la pulse. Es una propiedad de la matriz: solo se evita con un diodo por tecla.
- **Toques muy cortos.** Si un toque ocurre por completo mientras se transmite la sección más larga (147 ms), se pierde. Es poco frecuente, porque esa sección se envía una vez cada ~2,5 s.

>[!Warning]
>Dos teclas de la **misma columna** pulsadas a la vez (por ejemplo `1` y `4`) unen dos filas entre sí: una salida en `0` queda en cortocircuito con otra en `1`. Para proteger los pines, pon una resistencia de **330 Ω a 1 kΩ en serie con cada fila**, o activa `High-Impedance` en `Digital IOMUX Features` de las cuatro filas: así, una fila en `1` queda en alta impedancia en lugar de entregar corriente.

# Equivalencia con STM32 HAL

| STM32 HAL | MSPM0 DriverLib | Nota |
|---|---|---|
| `GPIO_Output` en `PA4`-`PA7` | Grupo `ROWS` en `PA5`-`PA8` | Filas |
| `GPIO_Input` en `PA0`-`PA3` | Grupo `COLUMNS` en `PA3`, `PA4`, `PA9` y `PA12` | Columnas |
| `GPIO Pull-up/Pull-down` = `Pull-up` | `Internal Resistor` = `Pull-Up Resistor` | |
| `User Label`: `R1` → `R1_Pin`, `R1_GPIO_Port` | `Name`: `R1` → `ROWS_R1_PIN`, `ROWS_PORT` | |
| `HAL_GPIO_WritePin(port, pin, GPIO_PIN_RESET)` | `DL_GPIO_clearPins(port, pin)` | Activa la fila |
| `HAL_GPIO_WritePin(port, pin, GPIO_PIN_SET)` | `DL_GPIO_setPins(port, pin)` | Desactiva la fila |
| `HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_RESET` | `DL_GPIO_readPins(port, pin) == 0` | Tecla pulsada |
| `HAL_GetTick()` | `millis()` (propia) | Con el módulo `SYSTICK` |
| `HAL_Delay(10)` | `DELAY_MS(10)` | Basado en `delay_cycles()` |
| `USART1` (`PA9` TX, `PA10` RX) | `UART0` (`PA10` TX, `PA11` RX) | Ojo: `PA10` es RX en STM32 y TX aquí |
| `HAL_UART_Transmit(&huart1, ...)` | `UART_Transmit(UART_0_INST, ...)` | Función propia |

# Resultado Esperado
Después de pulsar `1`, `2`, `3`, `B`, `5`, `*`, `0` y `#`, la terminal muestra (en color):

```text
╔═══════════════════════════════════════════════╗
║         MONITOR TECLADO MATRICIAL 4x4         ║
╠═══════════════════════════════════════════════╣

╔═══════════════════════════════════════════════╗
║ TECLA ACTUAL: [#]                             ║
╚═══════════════════════════════════════════════╝

┌───────────────────────────────────────────────┐
│ HISTORIAL DE TECLAS (Últimas 10 teclas):      │
├───────────────────────────────────────────────┤
│ [#] [0] [*] [5] [B] [3] [2] [1] [_] [_]       │
└───────────────────────────────────────────────┘

┌───────────────────────────────────────────────┐
│ ESTADÍSTICAS:                                 │
├───────────────────────────────────────────────┤
│ Total de Teclas Presionadas:  8               │
└───────────────────────────────────────────────┘

╔═══════════════════════════════════════════════╗
║            Distribución de teclado            ║
╠═══════════════════════════════════════════════╣
║             ┌────┬────┬────┬────┐             ║
║             │ 1  │ 2  │ 3  │ A  │             ║
║             ├────┼────┼────┼────┤             ║
║             │ 4  │ 5  │ 6  │ B  │             ║
║             ├────┼────┼────┼────┤             ║
║             │ 7  │ 8  │ 9  │ C  │             ║
║             ├────┼────┼────┼────┤             ║
║             │ *  │ 0  │ #  │ D  │             ║
║             └────┴────┴────┴────┘             ║
╚═══════════════════════════════════════════════╝

  Estado: ACTIVO | Presiona cualquier tecla para probar...
```

- La tecla más reciente aparece a la **izquierda** del historial. `[_]` es una posición vacía.
- Medio segundo después de la última detección, `TECLA ACTUAL` vuelve a `[Esperando...]`.
- El historial y el total se conservan hasta que se reinicia la placa.

**Si algo falla**
- **No aparece nada en la terminal**: revisa la conexión del UART y el puerto (ver [Resultado Esperado del UART](/PerifericosBasicos/UART/README.md#resultado-esperado)).
- **La interfaz aparece, pero ninguna tecla responde**: comprueba el cableado del teclado con el multímetro.
- **Aparecen teclas sin tocar nada**: falta la pull-up en alguna columna.
- **No responde una fila o una columna entera** (por ejemplo `A`, `B`, `C` y `D`): ese cable está suelto o en otro pin. Con la cuarta columna, comprueba que `C4` va a `PA9`. Con la tercera (`3`, `6`, `9` y `#`), que cambiaste `C3` a `PA12` en SysConfig ([paso 1](#1-crear-el-proyecto)).
- **Pulsas `2` y aparece `4`**: las filas y las columnas están intercambiadas.
- **Pulsas `1` y aparece `D`**: el conector del teclado está al revés.
- **La pantalla se desplaza o los recuadros se repiten**: la ventana tiene menos de 35 filas.
- **Los recuadros salen como `â•`**: la terminal no está en UTF-8.
- **El programa se queda colgado al arrancar**: revisa que la función se llame exactamente `SysTick_Handler`.

# Estructura del Directorio

```
MatrixKeypad/
├── README.md
└── MatrixKeypad/             # Proyecto de Code Composer Studio
    ├── main.c                # Escaneo del teclado e interfaz
    ├── ANSII_Codes.h         # Macros de secuencias ANSI (colores, cursor, pantalla)
    └── MatrixKeypad.syscfg   # Configuración de pines, SysTick y UART
```

# Próximas Implementaciones
- **Una detección por pulsación**: esperar a que la tecla se suelte antes de aceptar otra.
- **UART por interrupción o DMA**: dibujar la interfaz sin detener el escaneo.
- **Bajo consumo**: dormir con `__WFI()` y despertar con una interrupción en las columnas (ver el [GPIO_Interrupt](/PerifericosBasicos/GPIO_Interrupt/README.md)).
- **Entrada de datos**: usar `#` como *Enter* y `*` como borrar para leer números o una contraseña.

# Referencias
- [MSPM0 G-Series Technical Reference Manual (SLAU846)](https://www.ti.com/lit/ug/slau846/slau846.pdf), capítulos *GPIO*, *IOMUX* y *UART*.
- [MSPM0G3507 Datasheet (SLASEX6)](https://www.ti.com/lit/ds/symlink/mspm0g3507.pdf), tabla de pines del VQFN-32.
- Documentación de DriverLib (incluida en el SDK): `~/ti/mspm0_sdk_2_12_00_08/docs/english/driverlib/mspm0g1x0x_g3x0x_api_guide/`, módulos GPIO, SYSTICK y UART.
- Ejemplos del SDK (son para la LaunchPad: copia la lógica, no los pines): `examples/nortos/LP_MSPM0G3507/driverlib/gpio_software_poll` y `gpio_toggle_output_hiz`.
- [Repositorio de la WeAct MSPM0G3507 Core Board](https://github.com/WeActStudio/WeActStudio.MSPM0G3507CoreBoard) (esquemático y ejemplos).
- [Versión STM32 de este tutorial](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/MatrixKeypad).

# Licencia
Este proyecto está bajo la licencia MIT. Consulta el archivo [LICENSE](/LICENSE) para más detalles.
