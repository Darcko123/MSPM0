# Interrupciones por GPIO (GPIO_Interrupt) en MSPM0

[![License](https://img.shields.io/badge/License-MIT-blue.svg)](https://opensource.org/licenses/MIT)
[![MSPM0](https://img.shields.io/badge/Platform-MSPM0G3507-red)](https://www.ti.com/product/MSPM0G3507)
[![SDK](https://img.shields.io/badge/MSPM0_SDK-2.12.00.08-lightgrey)](https://www.ti.com/tool/MSPM0-SDK)

## Índice
- [Interrupciones por GPIO (GPIO\_Interrupt) en MSPM0](#interrupciones-por-gpio-gpio_interrupt-en-mspm0)
  - [Índice](#índice)
  - [Introducción](#introducción)
  - [¿Qué es una interrupción y para qué sirve?](#qué-es-una-interrupción-y-para-qué-sirve)
  - [Características Principales](#características-principales)
  - [Componentes Requeridos](#componentes-requeridos)
- [Interrupciones de GPIO en MSPM0](#interrupciones-de-gpio-en-mspm0)
  - [Del pin a la CPU](#del-pin-a-la-cpu)
  - [Un solo vector: `GROUP1_IRQHandler`](#un-solo-vector-group1_irqhandler)
  - [Polling vs. Interrupción](#polling-vs-interrupción)
- [Configuración del Proyecto en CCS](#configuración-del-proyecto-en-ccs)
  - [1. Crear el Proyecto](#1-crear-el-proyecto)
  - [2. Configurar los LEDs](#2-configurar-los-leds)
  - [3. Configurar los Botones con Interrupción](#3-configurar-los-botones-con-interrupción)
  - [4. Configurar el SysTick](#4-configurar-el-systick)
  - [5. Generar el Código](#5-generar-el-código)
  - [6. Conexiones Físicas](#6-conexiones-físicas)
- [Implementación de la Interrupción](#implementación-de-la-interrupción)
  - [Habilitar la interrupción en el NVIC](#habilitar-la-interrupción-en-el-nvic)
  - [Estructura de `GROUP1_IRQHandler()`](#estructura-de-group1_irqhandler)
  - [Callback común](#callback-común)
  - [1. ISR Básica (Sin Anti-Rebote)](#1-isr-básica-sin-anti-rebote)
  - [2. Anti-Rebote con `millis()` dentro de la ISR](#2-anti-rebote-con-millis-dentro-de-la-isr)
  - [3. Procesamiento Diferido con Banderas](#3-procesamiento-diferido-con-banderas)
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
Este proyecto hace lo mismo que [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md), pero sin leer los botones en el `while (1)`: el hardware detecta el flanco y la CPU solo interviene cuando de verdad se pulsa un botón.

Se usan dos botones, cada uno con su LED:
- El botón integrado de la **WeAct MSPM0G3507 Core Board** (`PA18`) invierte el LED azul integrado (`PA0`) **al soltarlo**.
- Un botón externo en `PA23` invierte un LED externo (`PA14`) **al pulsarlo**.

Los dos botones son activos en alto (leen `1` cuando están pulsados). La diferencia está en el flanco que dispara cada interrupción, y así puedes comparar los dos casos.

Es el equivalente del **EXTI** de STM32. Cambian tres cosas importantes: no hay un periférico EXTI aparte (cada puerto GPIO tiene sus propias banderas), todas las interrupciones de GPIO llegan por **un solo vector** (`GROUP1_IRQHandler`) y SysConfig **no** habilita la interrupción en el NVIC: eso lo haces tú. Para que el código se lea igual que en STM32, la ISR llama a un *callback* común, `GPIO_EXTI_Callback()`, que hace el papel de `HAL_GPIO_EXTI_Callback()`.

>[!Tip]
>Este tutorial parte del [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md). Si no lo has hecho, empieza por ahí: aquí no se repiten la lectura con `DL_GPIO_readPins()`, el rebote ni el contador `millis()` con SysTick.

## ¿Qué es una interrupción y para qué sirve?
Imagina que esperas un paquete. Puedes asomarte a la puerta cada minuto (eso es *polling*, lo que hacía el ButtonToggleLed) o seguir con lo tuyo hasta que suene el **timbre**. Una **interrupción** es ese timbre: el hardware detecta que ha pasado algo, la CPU deja un momento lo que estaba haciendo, ejecuta una función especial (la **ISR**, *Interrupt Service Routine*) y después sigue por donde iba.

Sirve para reaccionar rápido a algo que no sabes cuándo va a ocurrir (un botón, un dato que llega, el final de una cuenta) sin gastar tiempo en preguntar.

**Pasos generales para usar una interrupción de un pin**
1. En SysConfig, marca `Enable Interrupts` en el pin y elige el **flanco** que la dispara: subida (0 → 1) o bajada (1 → 0) ([paso 3](#3-configurar-los-botones-con-interrupción)).
2. En `main()`, después de `SYSCFG_DL_init()`, da permiso a la CPU para atenderla con `NVIC_EnableIRQ()`.
3. Escribe la ISR con su nombre exacto (`GROUP1_IRQHandler` para los GPIO).
4. Dentro de la ISR, averigua qué pin fue (con `&` y `switch`, explicados en la [guía](/PerifericosBasicos/README.md#c-que-quizá-no-hayas-visto)), borra su bandera y haz **lo mínimo**: una ISR tiene que ser corta.

>[!Tip]
>Si algún término no te suena, búscalo en el [glosario](/PerifericosBasicos/README.md#glosario).

## Características Principales
- ✅ Configuración de interrupciones por flanco de subida y de bajada en SysConfig.
- ✅ Uso de la resistencia *pull-down* externa de `PA18` y de la *pull-down* interna de `PA23`.
- ✅ Habilitación de la interrupción en el **NVIC** con `NVIC_EnableIRQ()`.
- ✅ Un único vector compartido (`GROUP1_IRQHandler`) para varios pines.
- ✅ Lectura y limpieza de las banderas de interrupción de cada pin.
- ✅ *Callback* común por pin (`GPIO_EXTI_Callback()`), igual que `HAL_GPIO_EXTI_Callback()` en STM32.
- ✅ Anti-rebote con `millis()` y patrón de **procesamiento diferido** con banderas `volatile`.
- ✅ Bajo consumo: la CPU duerme con `__WFI()` mientras no pasa nada.

## Componentes Requeridos
- [Code Composer Studio 12.8.1](https://www.ti.com/tool/CCSTUDIO) con TI Clang 3.2.2.LTS.
- [MSPM0 SDK 2.12.00.08](https://www.ti.com/tool/MSPM0-SDK) y [SysConfig 1.28.0](https://www.ti.com/tool/SYSCONFIG).
- Placa WeAct MSPM0G3507 Core Board V1.0 (MSPM0G3507SRHBR, VQFN-32).
- WCH-LinkE en modo DAP y [TI OpenOCD](https://www.ti.com/tool/download/CCSTUDIO-OPENOCD) 1.5.2 (igual que en el [Blink](/PerifericosBasicos/HelloWorld/README.md#cargar-el-programa-en-la-placa)).
- Un botón/pulsador externo.
- Un LED y una resistencia de 330 Ω (el mismo montaje del ButtonToggleLed).
- Protoboard y cables.
- Cable USB-C para alimentar la placa.

>[!Tip]
>Si solo quieres probar la interrupción rápido, el botón de `PA18` y el LED azul ya vienen en la placa: no necesitas nada externo.

# Interrupciones de GPIO en MSPM0

## Del pin a la CPU
Cada puerto GPIO tiene un bit por pin en una serie de registros. Al llegar el flanco configurado, el hardware hace esto sin que la CPU intervenga:

```
PA18 ──► POLARITY31_16 ──► RIS ──► MIS = RIS & IMASK ──► INT_GROUP1 ──► NVIC (IRQ 1) ──► GROUP1_IRQHandler()
         ¿qué flanco?     bandera   ¿está habilitada?      GPIOA, GPIOB,   ¿está habilitada?
                                                            COMP, TRNG
```

| Registro | Qué hace | Función de DriverLib |
|---|---|---|
| `POLARITY15_0` / `POLARITY31_16` | Elige el flanco de cada pin: subida, bajada o ambos. Pines 0-15 y 16-31 por separado | `DL_GPIO_setLowerPinsPolarity()` / `DL_GPIO_setUpperPinsPolarity()` |
| `RIS` | Bandera cruda: se pone a 1 al detectar el flanco, aunque la interrupción esté deshabilitada | `DL_GPIO_getRawInterruptStatus()` |
| `IMASK` | Habilita la interrupción de cada pin | `DL_GPIO_enableInterrupt()` |
| `MIS` | `RIS & IMASK`: banderas de los pines que sí pueden interrumpir | `DL_GPIO_getEnabledInterruptStatus()` |
| `ICLR` | Escribir un 1 limpia la bandera de ese pin | `DL_GPIO_clearInterruptStatus()` |

| Polaridad en SysConfig | Se dispara cuando... |
|---|---|
| `Trigger on Rising Edge` | La señal pasa de `0` a `1` |
| `Trigger on Falling Edge` | La señal pasa de `1` a `0` |
| `Trigger on Both Edges` | Ocurre cualquiera de los dos flancos |

>[!Note]
>En STM32, `PA0` y `PB0` no pueden usar interrupción a la vez porque comparten la línea `EXTI0`. En MSPM0 no existe esa restricción: cada puerto tiene sus propias 32 banderas, así que `PA18` y `PB18` podrían interrumpir a la vez. En el VQFN-32 de la WeAct, de todas formas, todos los pines son del puerto A.

## Un solo vector: `GROUP1_IRQHandler`
En STM32 hay vectores dedicados (`EXTI0` a `EXTI4`) y compartidos (`EXTI9_5`, `EXTI15_10`). En MSPM0, **todas** las interrupciones de GPIO llegan por el mismo vector del NVIC, el del grupo de interrupciones 1:

| `INT_GROUP1` (IRQ 1) | Código del grupo (`DL_Interrupt_getPendingGroup()`) |
|---|---|
| GPIOA | `DL_INTERRUPT_GROUP1_IIDX_GPIOA` |
| GPIOB | `DL_INTERRUPT_GROUP1_IIDX_GPIOB` |
| COMP0, COMP1, COMP2 | `DL_INTERRUPT_GROUP1_IIDX_COMP0` … `COMP2` |
| TRNG | `DL_INTERRUPT_GROUP1_IIDX_TRNG` |

Por eso dentro de `GROUP1_IRQHandler()` hay que averiguar el origen en dos pasos: **qué periférico** del grupo interrumpió y, si fue un puerto GPIO, **qué pin**.

## Polling vs. Interrupción

| Aspecto | Polling ([ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md)) | Interrupción (este tutorial) |
|---|---|---|
| Uso de CPU | Lee el pin cada 10 ms | Solo actúa cuando hay un flanco |
| Latencia (lo que tarda en reaccionar) | Hasta 10 ms (o lo que tarde el `while (1)`) | Unos pocos ciclos de reloj |
| Pulsos breves | Pueden perderse entre dos lecturas | El hardware los guarda en `RIS` |
| Bajo consumo | La CPU no puede dormir | La CPU duerme con `__WFI()` |
| Complejidad | Baja | Hay que cuidar las variables compartidas y la duración de la ISR |

# Configuración del Proyecto en CCS

## 1. Crear el Proyecto
Sigue los pasos 1 a 4 del [Blink](/PerifericosBasicos/HelloWorld/README.md#configuración-del-proyecto-en-ccs) con estos nombres:

  | Elemento | Nombre original | Nombre nuevo |
  |---|---|---|
  | Proyecto | `empty_mspm0g3507_nortos_ticlang` | `GPIO_Interrupt` |
  | Código fuente | `empty_mspm0g3507.c` | `main.c` |
  | Configuración | `empty_mspm0g3507.syscfg` | `GPIO_Interrupt.syscfg` |

  No te olvides de cambiar el encapsulado a **`VQFN-32(RHB)`** y de bajar la optimización a **`0`**.

  >[!Tip]
  >¿Prefieres partir del proyecto ya hecho? Impórtalo como se explica en [Usar un proyecto ya hecho](/PerifericosBasicos/README.md#usar-un-proyecto-ya-hecho). Los pasos siguientes te servirán para entender su configuración.

## 2. Configurar los LEDs
Igual que en el [paso 2 del ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md#2-configurar-los-leds): un grupo **`GPIO_LEDS`** con dos salidas.

  | Campo | Pin 1 | Pin 2 |
  |---|---|---|
  | `Name` | `BLUE` | `EXT` |
  | `Direction` | `Output` | `Output` |
  | `Initial Value` | `Set` | `Cleared` |
  | `Assigned Port` | `PORTA` | `PORTA` |
  | `Assigned Pin` | `0` | `14` |

## 3. Configurar los Botones con Interrupción
Añade un módulo `GPIO` llamado **`GPIO_BUTTONS`** con dos pines (pulsa `ADD` dentro de `Group Pins` para el segundo). Al poner `Direction` en `Input` aparece la sección **`Interrupts/Events`**, que es donde se configura la interrupción:

  | Campo | Pin 1 | Pin 2 | Por qué |
  |---|---|---|---|
  | `Name` | `ButtonInterrupt` | `AUX` | Generan `GPIO_BUTTONS_ButtonInterrupt_PIN` y `GPIO_BUTTONS_AUX_PIN` |
  | `Direction` | `Input` | `Input` | Son botones |
  | `Assigned Port` | `PORTA` | `PORTA` | |
  | `Assigned Pin` | `18` | `23` | `PA18` (integrado) y `PA23` (externo) |
  | `Internal Resistor` | `No Resistor` | `Pull-Down Resistor` | `PA18` ya tiene *pull-down* externa; `PA23` no tiene nada. Está dentro de `Digital IOMUX Features`, que viene plegado |
  | `Enable Interrupts` | ✅ | ✅ | Pone a 1 su bit en `IMASK` |
  | `Interrupt Priority` | `Default` | `Default` | Es la misma para todo `INT_GROUP1` |
  | `Trigger Polarity` | `Trigger on Falling Edge` | `Trigger on Rising Edge` | `PA18` avisa al **soltar** y `PA23`, al **pulsar** |

  ![Pin ButtonInterrupt del grupo GPIO_BUTTONS: entrada en PA18, con la interrupción habilitada y Trigger on Falling Edge](images/ButtonsInterruptConfiguration.png)

  >[!Note]
  >Los dos botones son **activos en alto**: al pulsarlos, el pin pasa de `0` a `1` (flanco de **subida**) y al soltarlos, de `1` a `0` (flanco de **bajada**). Si quieres que `PA18` también reaccione al pulsar, pon su `Trigger Polarity` en `Trigger on Rising Edge`. El código de `main.c` no cambia. En la [implementación 3](#3-procesamiento-diferido-con-banderas), además, tendrías que comprobar `KEY_IS_PRESSED()` en lugar de `!KEY_IS_PRESSED()`.

  >[!Warning]
  >Los nombres de los pines tienen que ser únicos en todo el proyecto, no solo dentro del grupo. Por eso el botón externo se llama `AUX` y no `EXT`: SysConfig da el error `Duplicate name: 'EXT'` porque ya existe `GPIO_LEDS_EXT`.

  >[!Tip]
  >`PA23` es un pin de propósito general. Si prefieres otro, cámbialo en SysConfig: el código no cambia porque usa las macros `GPIO_BUTTONS_AUX_*`. Evita `PA0`/`PA1` (*open-drain*), `PA14` (LED externo), `PA18` (botón) y `PA19`/`PA20` (SWD).

  Comprueba en el dibujo del chip que los pines 1 (`PA0`), 18 (`PA14`), 22 (`PA18`) y 27 (`PA23`) están en verde. Con los del SWD, el contador debe decir `GPIO Used 6/28`.

## 4. Configurar el SysTick
Igual que en el [paso 4 del ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md#4-configurar-el-systick): módulo `SYSTICK` con `Period (In MCLK Cycles)` = `32000` (1 ms), la interrupción habilitada y `Enable SysTick And Start Counting` marcado. Hace falta para `millis()`.

## 5. Generar el Código
Compila con `Ctrl + B`. En `Debug/syscfg/ti_msp_dl_config.c`, `SYSCFG_DL_GPIO_init()` queda así (comentarios añadidos):

  ```C
  SYSCONFIG_WEAK void SYSCFG_DL_GPIO_init(void)
  {
      DL_GPIO_initDigitalOutput(GPIO_LEDS_BLUE_IOMUX);                   // IOMUX: PA0 como GPIO
      DL_GPIO_initDigitalOutput(GPIO_LEDS_EXT_IOMUX);                    // IOMUX: PA14 como GPIO

      DL_GPIO_initDigitalInputFeatures(GPIO_BUTTONS_ButtonInterrupt_IOMUX,  // PA18: entrada sin resistencia
           DL_GPIO_INVERSION_DISABLE, DL_GPIO_RESISTOR_NONE,
           DL_GPIO_HYSTERESIS_DISABLE, DL_GPIO_WAKEUP_DISABLE);
      DL_GPIO_initDigitalInputFeatures(GPIO_BUTTONS_AUX_IOMUX,           // PA23: entrada con pull-down
           DL_GPIO_INVERSION_DISABLE, DL_GPIO_RESISTOR_PULL_DOWN,
           DL_GPIO_HYSTERESIS_DISABLE, DL_GPIO_WAKEUP_DISABLE);

      DL_GPIO_clearPins(GPIOA, GPIO_LEDS_EXT_PIN);
      DL_GPIO_setPins(GPIOA, GPIO_LEDS_BLUE_PIN);
      DL_GPIO_enableOutput(GPIOA, GPIO_LEDS_BLUE_PIN | GPIO_LEDS_EXT_PIN);

      DL_GPIO_setUpperPinsPolarity(GPIOA, DL_GPIO_PIN_18_EDGE_FALL |  // POLARITY31_16: flancos
           DL_GPIO_PIN_23_EDGE_RISE);
      DL_GPIO_clearInterruptStatus(GPIOA, GPIO_BUTTONS_ButtonInterrupt_PIN |  // ICLR: borra banderas viejas
           GPIO_BUTTONS_AUX_PIN);
      DL_GPIO_enableInterrupt(GPIOA, GPIO_BUTTONS_ButtonInterrupt_PIN |  // IMASK: habilita los dos pines
           GPIO_BUTTONS_AUX_PIN);
  }
  ```

  Y en `ti_msp_dl_config.h` aparecen macros nuevas para la interrupción:

  ```C
  #define GPIO_BUTTONS_INT_IRQN               (GPIOA_INT_IRQn)              // Número de IRQ en el NVIC (1)
  #define GPIO_BUTTONS_INT_IIDX               (DL_INTERRUPT_GROUP1_IIDX_GPIOA)  // Código de GPIOA dentro del grupo 1
  #define GPIO_BUTTONS_ButtonInterrupt_IIDX   (DL_GPIO_IIDX_DIO18)
  #define GPIO_BUTTONS_AUX_IIDX               (DL_GPIO_IIDX_DIO23)
  ```

  Fíjate en dos cosas:
  - Se usa `setUpperPinsPolarity()` porque `PA18` y `PA23` están en la mitad alta del puerto (16-31). Un pin entre 0 y 15 usaría `setLowerPinsPolarity()`.
  - **No hay ninguna llamada a `NVIC_EnableIRQ()`.** El pin ya genera la petición de interrupción, pero el NVIC la ignora hasta que la habilites en `main()` (ver más abajo).

## 6. Conexiones Físicas
El botón de `PA18` y el LED azul (`PA0`) ya están en la placa. El LED externo es el mismo del ButtonToggleLed. Solo hay que añadir el botón externo:

  ```
  PA14 ──[330 Ω]──▶|── GND      LED externo (activo en alto)
                  LED

  PA23 ──[BTN]── 3V3            Suelto  → la pull-down interna lleva PA23 a 0 V → lee 0
                                Pulsado → el botón lleva PA23 a 3,3 V           → lee 1
  ```

  | Elemento | Pin | Conexión |
  |---|---|---|
  | Botón integrado | `PA18` | En la placa (`BSL/A18`) |
  | LED azul | `PA0` | En la placa |
  | Botón externo | `PA23` | Un terminal a `PA23` y el otro a `3V3` |
  | LED externo | `PA14` | `PA14` → 330 Ω → ánodo; cátodo → `GND` |

  >[!Note]
  >Con la *pull-down* interna el botón externo no necesita resistencia. Conéctalo a `3V3`, **nunca a `5V`**: `PA23` no admite 5 V. Si tu pulsador tiene cuatro patas, usa dos que estén en diagonal: las otras parejas pueden estar unidas por dentro.

# Implementación de la Interrupción

Todas las implementaciones usan el `millis()` del ButtonToggleLed y esta definición al principio de `main.c`:

```C
#define DEBOUNCE_MS 50   // Tiempo de anti-rebote
```

Los nombres de las variables (`lastKeyTick`, `lastBtnTick`, `now`) son los mismos que en el [tutorial de EXTI en STM32](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/EXTI): *Key* es el botón integrado y *Btn* el externo.

## Habilitar la interrupción en el NVIC
SysConfig configura el GPIO, pero **no habilita la línea en el NVIC**. Hay que hacerlo en `main()`, después de `SYSCFG_DL_init()`:

```C
int main(void)
{
    SYSCFG_DL_init();
    NVIC_EnableIRQ(GPIO_BUTTONS_INT_IRQN);  // Sin esto, GROUP1_IRQHandler() nunca se ejecuta

    while (1) {
        __WFI();   // Dormir hasta la siguiente interrupción
    }
}
```

`NVIC_EnableIRQ()` es de CMSIS, igual que `SysTick_Config()`. `GPIO_BUTTONS_INT_IRQN` vale `GPIOA_INT_IRQn`, que es `1`: el mismo número que `GPIOB_INT_IRQn`, porque los dos puertos comparten el grupo 1.

>[!Warning]
>Si te olvidas de `NVIC_EnableIRQ()` el programa compila y arranca sin errores, pero los botones no hacen nada. Las banderas sí se ponen a 1 en `RIS` (puedes verlas con el depurador), pero el NVIC no llama a la ISR.

`__WFI()` (*Wait For Interrupt*) duerme la CPU hasta que llega cualquier interrupción. Ahora el `while (1)` no tiene nada que hacer: todo el trabajo ocurre en la ISR. El SysTick despierta la CPU cada 1 ms, pero vuelve a dormir enseguida.

## Estructura de `GROUP1_IRQHandler()`
```C
void GROUP1_IRQHandler(void)
{
    switch (DL_Interrupt_getPendingGroup(DL_INTERRUPT_GROUP_1)) {   // 1. ¿Qué periférico del grupo?
        case GPIO_BUTTONS_INT_IIDX: {                               //    GPIOA
            uint32_t pending = DL_GPIO_getEnabledInterruptStatus(   // 2. ¿Qué pines? (MIS)
                GPIO_BUTTONS_PORT, GPIO_BUTTONS_ButtonInterrupt_PIN | GPIO_BUTTONS_AUX_PIN);
            DL_GPIO_clearInterruptStatus(GPIO_BUTTONS_PORT, pending);  // 3. Limpiar sus banderas

            if (pending & GPIO_BUTTONS_ButtonInterrupt_PIN) {       // 4. Un callback por pin
                GPIO_EXTI_Callback(GPIO_BUTTONS_ButtonInterrupt_PIN);  //    PA18
            }
            if (pending & GPIO_BUTTONS_AUX_PIN) {
                GPIO_EXTI_Callback(GPIO_BUTTONS_AUX_PIN);           //    PA23
            }
            break;
        }
        default:                                                    // COMP, TRNG… (no se usan)
            break;
    }
}
```

1. `DL_Interrupt_getPendingGroup()` devuelve qué miembro del grupo 1 pidió la interrupción. Si solo usas GPIOA podrías saltarte este paso, pero así el código no se rompe el día que añadas un comparador.
2. `DL_GPIO_getEnabledInterruptStatus()` devuelve la máscara de los pines pedidos cuya bandera está a 1 (`MIS`). Igual que `readPins()`, **no devuelve `0`/`1`**: devuelve `DL_GPIO_PIN_18`, `DL_GPIO_PIN_23` o los dos a la vez si se pulsaron juntos.
3. `DL_GPIO_clearInterruptStatus()` borra esas banderas.
4. Por cada pin pendiente se llama a `GPIO_EXTI_Callback()` con ese pin. Si se pulsan los dos a la vez, el *callback* se ejecuta dos veces, una por pin.

Los pasos 2 a 4 son lo que hace `HAL_GPIO_EXTI_IRQHandler(GPIO_Pin)` en STM32: comprobar la bandera, limpiarla y llamar a `HAL_GPIO_EXTI_Callback(GPIO_Pin)`. En MSPM0 no existe esa capa, así que la escribes tú dentro de la ISR.

>[!Important]
>DriverLib **no limpia la bandera por ti** (en STM32, `HAL_GPIO_EXTI_IRQHandler()` sí lo hace). Si no la limpias, el bit de `PA18` sigue a 1 en `MIS`: la próxima vez que pulses `PA23`, `pending` incluirá también `PA18` y el LED azul cambiará sin que lo hayas pulsado.

>[!Warning]
>El nombre **`GROUP1_IRQHandler`** tiene que ser exacto, por el mismo motivo que `SysTick_Handler`: en `startup_mspm0g350x_ticlang.c` es *weak*. Si lo escribes mal, compila sin errores y la primera pulsación cuelga el programa en `Default_Handler()`. El nombre del *callback*, en cambio, es libre: solo lo llama tu ISR.

>[!Note]
>SysConfig también genera `GPIO_BUTTONS_ButtonInterrupt_IIDX` y `GPIO_BUTTONS_AUX_IIDX`, pensadas para un `switch` sobre `DL_GPIO_getPendingInterrupt()`, que devuelve **un** pin por llamada (el de mayor prioridad). Aquí se usa la máscara porque atiende todos los pines pendientes en una sola entrada a la ISR y la limpieza queda explícita.

## Callback común
En STM32, todas las líneas EXTI terminan en el mismo `HAL_GPIO_EXTI_Callback(GPIO_Pin)`, y dentro se compara `GPIO_Pin` para saber qué botón fue. Aquí se imita con una función propia, declarada antes de `main()`:

```C
static void GPIO_EXTI_Callback(uint32_t gpioPin);   // Prototipo: la definición está después de main()
```

La ISR de arriba es la misma en las tres implementaciones que siguen: **solo cambia el cuerpo del *callback***. Así el código de aplicación se lee igual que en el [tutorial de EXTI en STM32](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/EXTI).

>[!Note]
>El *callback* se ejecuta **dentro de la ISR**: todo lo que se diga de la duración y las prioridades de `GROUP1_IRQHandler()` vale también para él.

## 1. ISR Básica (Sin Anti-Rebote)
La forma más directa: invertir el LED en el *callback*.

```C
static void GPIO_EXTI_Callback(uint32_t gpioPin)
{
    if (gpioPin == GPIO_BUTTONS_ButtonInterrupt_PIN) {
        DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
    }
    if (gpioPin == GPIO_BUTTONS_AUX_PIN) {
        DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_EXT_PIN);
    }
}
```

>[!Warning]
>Los botones **rebotan**: una pulsación genera varios flancos en pocos milisegundos y cada uno es una interrupción. Con este código el LED cambia varias veces por pulsación y acaba en un estado aleatorio. Con *polling* cada 10 ms el rebote casi no se notaba; la interrupción es tan rápida que los ve todos.

## 2. Anti-Rebote con `millis()` dentro de la ISR
Se guarda el instante del último flanco aceptado y se ignoran los que llegan antes de `DEBOUNCE_MS`:

```C
static uint32_t lastKeyTick = 0;   // Solo las usa el callback: no necesitan volatile
static uint32_t lastBtnTick = 0;

static void GPIO_EXTI_Callback(uint32_t gpioPin)
{
    uint32_t now = millis();

    if (gpioPin == GPIO_BUTTONS_ButtonInterrupt_PIN && (now - lastKeyTick) > DEBOUNCE_MS) {
        lastKeyTick = now;
        DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
    }
    if (gpioPin == GPIO_BUTTONS_AUX_PIN && (now - lastBtnTick) > DEBOUNCE_MS) {
        lastBtnTick = now;
        DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_EXT_PIN);
    }
}
```

Es la misma lógica que el `HAL_GPIO_EXTI_Callback()` de la versión STM32, cambiando `HAL_GetTick()` por `millis()` y `HAL_GPIO_TogglePin()` por `DL_GPIO_togglePins()`.

Ya no se cuentan los rebotes seguidos, pero queda un problema: el botón rebota **al pulsarlo y también al soltarlo**, y cada rebote tiene flancos de los dos tipos. Por ejemplo, con `PA23`:
1. Lo pulsas: llega el primer flanco de subida y el LED cambia.
2. Lo sueltas más de `DEBOUNCE_MS` después (lo normal). Si rebota, aparece otro flanco de subida, que pasa el filtro, y el LED **vuelve a cambiar**.

El resultado es que a veces parece que el botón "no hace nada". Con `PA18` ocurre lo mismo al revés: el cambio de más llega al pulsar.

>[!Caution]
>Dentro de `GROUP1_IRQHandler()` (y por tanto del *callback*), **`millis()` no avanza**. `SysTick_Config()` deja el SysTick en la prioridad más baja del Cortex-M0+ (`3`) y el grupo 1 queda en la más alta (`0`, la de `Default`), así que el SysTick no puede interrumpir a la ISR de GPIO. Leer `millis()` está bien, pero un `while (millis() - inicio < DEBOUNCE_MS)` dentro del *callback* **no termina nunca**. Es el mismo problema que `HAL_Delay()` dentro de un *callback* de EXTI en STM32.

## 3. Procesamiento Diferido con Banderas
El *callback* solo **anota** que hubo un flanco y cuándo. El `while (1)` espera a que pasen `DEBOUNCE_MS` sin más flancos y entonces **lee el pin**, para comprobar que ha quedado como se esperaba: `PA23` pulsado (avisa al pulsar) y `PA18` suelto (avisa al soltar). Si no es así, eran rebotes del movimiento contrario y se ignoran.

```C
#define KEY_IS_PRESSED()   (DL_GPIO_readPins(GPIO_BUTTONS_PORT, GPIO_BUTTONS_ButtonInterrupt_PIN) != 0)
#define BTN_IS_PRESSED()   (DL_GPIO_readPins(GPIO_BUTTONS_PORT, GPIO_BUTTONS_AUX_PIN) != 0)

volatile bool     g_keyEdge     = false;   // El callback vio un flanco en PA18
volatile bool     g_btnEdge     = false;   // El callback vio un flanco en PA23
volatile uint32_t g_keyEdgeTick = 0;       // Instante del último flanco
volatile uint32_t g_btnEdgeTick = 0;

int main(void)
{
    SYSCFG_DL_init();
    NVIC_EnableIRQ(GPIO_BUTTONS_INT_IRQN);

    while (1) {
        if (g_keyEdge && (millis() - g_keyEdgeTick >= DEBOUNCE_MS)) {   // 50 ms sin flancos
            g_keyEdge = false;
            if (!KEY_IS_PRESSED()) {                                    // PA18 avisa al soltar: ¿está suelto?
                DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
            }
        }

        if (g_btnEdge && (millis() - g_btnEdgeTick >= DEBOUNCE_MS)) {
            g_btnEdge = false;
            if (BTN_IS_PRESSED()) {                                     // PA23 avisa al pulsar: ¿está pulsado?
                DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_EXT_PIN);
            }
        }

        __WFI();   // Dormir hasta el siguiente SysTick o flanco
    }
}

static void GPIO_EXTI_Callback(uint32_t gpioPin)
{
    uint32_t now = millis();

    if (gpioPin == GPIO_BUTTONS_ButtonInterrupt_PIN) {
        g_keyEdgeTick = now;   // Cada rebote reinicia la cuenta
        g_keyEdge     = true;
    }
    if (gpioPin == GPIO_BUTTONS_AUX_PIN) {
        g_btnEdgeTick = now;
        g_btnEdge     = true;
    }
}
```

Así se comporta con una pulsación larga de `PA23`:

```
                pulsas                               sueltas
PA23:            ┌┐┌┐┌───────────────────────────────┐┌┐┌┐
            ─────┘└┘└┘                               └┘└┘└────────────────────
Flancos ↑:       ↑ ↑ ↑                                ↑ ↑
                     └ 50 ms → lee 1: cambia LED        └ 50 ms → lee 0: se ignora
                     (cada flanco reinicia la cuenta de 50 ms)
```

Ventajas frente a la versión 2:
- Filtra los rebotes al pulsar **y** al soltar.
- La ISR dura muy poco: el *callback* no toca los LEDs ni espera nada. En el `while (1)` puede ir cualquier tarea larga (enviar por UART, actualizar una pantalla…) sin retrasar otras interrupciones.
- No hay ningún `DELAY_MS()`: la CPU pasa casi todo el tiempo dormida en `__WFI()`.

>[!Important]
>Las cuatro variables que comparten el *callback* y `main()` deben ser **`volatile`**, por el mismo motivo que `g_msTicks`: las modifica la interrupción y el compilador no lo ve. En la versión 2, `lastKeyTick` y `lastBtnTick` no lo necesitaban porque solo las usaba el *callback*.

>[!Tip]
>Si una pulsación cuenta doble o no cuenta, sube `DEBOUNCE_MS`. Cada botón rebota de forma distinta: si hace falta, usa un tiempo para `PA18` y otro para `PA23`.

## Código completo de `main.c`
Está en [`main.c`](/PerifericosBasicos/GPIO_Interrupt/GPIO_Interrupt/main.c). Es la implementación 2: la misma lógica que el `HAL_GPIO_EXTI_Callback()` con anti-rebote del tutorial de EXTI en STM32. Para probar la 1 o la 3, sustituye el cuerpo de `GPIO_EXTI_Callback()` (y, en la 3, también el `while (1)`, y añade sus variables y los `#define` de `KEY_IS_PRESSED()` y `BTN_IS_PRESSED()`). `GROUP1_IRQHandler()` no cambia.

```C
/**
 * @file    main.c
 * @brief   GPIO_Interrupt: dos botones que invierten dos LEDs por interrupción en la WeAct MSPM0G3507.
 *
 * - Botón de la placa (PA18): invierte el LED azul (PA0) al soltarlo (flanco de bajada).
 * - Botón externo (PA23, a 3V3): invierte el LED externo (PA14) al pulsarlo (flanco de subida).
 *
 * GROUP1_IRQHandler() identifica los pines pendientes, limpia sus banderas y
 * llama a un callback común por cada pin (equivalente a HAL_GPIO_EXTI_Callback()
 * en STM32). El anti-rebote usa millis(), que cuenta con el SysTick (1 ms).
 */

/* Includes ------------------------------------------------------------------*/
#include "ti_msp_dl_config.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* USER CODE BEGIN PD */
#define DEBOUNCE_MS 50   // Tiempo de anti-rebote
/* USER CODE END PD */

/* USER CODE BEGIN PV */
volatile uint32_t g_msTicks = 0;   // Milisegundos desde el arranque
static uint32_t lastKeyTick = 0;
static uint32_t lastBtnTick = 0;
/* USER CODE END PV */

/* USER CODE BEGIN PFP */
uint32_t millis(void);
static void GPIO_EXTI_Callback(uint32_t gpioPin);
/* USER CODE END PFP */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void)
{
    SYSCFG_DL_init();   /* Reloj, GPIO y SysTick, todo lo configurado en GPIO_Interrupt.syscfg */
    NVIC_EnableIRQ(GPIO_BUTTONS_INT_IRQN);  // Sin esto, GROUP1_IRQHandler() nunca se ejecuta

    /* Infinite loop */
    while (1) {
        __WFI();   // Dormir hasta la siguiente interrupción
    }
}

/* USER CODE BEGIN 4 */

/**
 * @brief  Milisegundos desde el arranque (equivalente a HAL_GetTick() en STM32).
 */
uint32_t millis(void)
{
    return g_msTicks;
}

/**
 * @brief  Callback ejecutado cuando un pin de GPIO_BUTTONS detecta un flanco.
 *         Equivalente a HAL_GPIO_EXTI_Callback() en STM32.
 * @param  gpioPin: pin que generó la interrupción.
 * @retval None
 */
static void GPIO_EXTI_Callback(uint32_t gpioPin)
{
    uint32_t now = millis();

    if (gpioPin == GPIO_BUTTONS_ButtonInterrupt_PIN && (now - lastKeyTick) > DEBOUNCE_MS)
    {
        lastKeyTick = now;
        DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_BLUE_PIN);
    }

    if (gpioPin == GPIO_BUTTONS_AUX_PIN && (now - lastBtnTick) > DEBOUNCE_MS)
    {
        lastBtnTick = now;
        DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_EXT_PIN);
    }
}

/* USER CODE END 4 */

/* Interrupt handlers --------------------------------------------------------*/
/* En STM32 estos viven en stm32xxxx_it.c (EXTIx_IRQHandler -> HAL_GPIO_EXTI_IRQHandler).
 * Aquí hacemos ese trabajo a mano: ver qué pines están pendientes (MIS), limpiar
 * sus banderas (DriverLib no lo hace) y llamar al callback por cada pin. */

/**
 * @brief  Interrupción del SysTick: el hardware la llama cada 1 ms.
 */
void SysTick_Handler(void)
{
    g_msTicks++;
}

void GROUP1_IRQHandler(void)
{
    switch (DL_Interrupt_getPendingGroup(DL_INTERRUPT_GROUP_1))         // 1. ¿Qué periférico del grupo?
    {
        case GPIO_BUTTONS_INT_IIDX:                                     //    GPIOA
        {
            uint32_t pending = DL_GPIO_getEnabledInterruptStatus(       // 2. ¿Qué pines? (MIS)
                    GPIO_BUTTONS_PORT, GPIO_BUTTONS_ButtonInterrupt_PIN | GPIO_BUTTONS_AUX_PIN);
            DL_GPIO_clearInterruptStatus(GPIO_BUTTONS_PORT, pending);   // 3. Limpiar sus banderas

            if (pending & GPIO_BUTTONS_ButtonInterrupt_PIN)             // 4. Un callback por pin
            {
                GPIO_EXTI_Callback(GPIO_BUTTONS_ButtonInterrupt_PIN);
            }
            if (pending & GPIO_BUTTONS_AUX_PIN)
            {
                GPIO_EXTI_Callback(GPIO_BUTTONS_AUX_PIN);
            }
            break;
        }
        default:                                                        // COMP, TRNG… (no se usan)
            break;
    }
}
```

# Cargar el Programa en la Placa
Igual que en el [Blink](/PerifericosBasicos/HelloWorld/README.md#cargar-el-programa-en-la-placa), cambiando el nombre del `.out`:

```bash
openocd -f interface/cmsis-dap.cfg -c "cmsis-dap vid_pid 0x1a86 0x8012" \
        -c "adapter speed 1000" -f target/ti_mspm0.cfg \
        -c "program Debug/GPIO_Interrupt.out verify reset exit"
```

Si importaste el proyecto del repositorio, también puedes usar su script, desde la raíz:

```bash
./scripts/flash.sh GPIO_Interrupt
```

Para depurar paso a paso, deja abierto el servidor GDB en otra terminal ([cómo se hace](/PerifericosBasicos/HelloWorld/README.md#depurar-paso-a-paso)) y ejecuta:

```bash
gdb-multiarch Debug/GPIO_Interrupt.out -ex "target extended-remote :3333" -ex "monitor reset halt" -ex "break GROUP1_IRQHandler" -ex "continue"
```

>[!Tip]
>Con el *breakpoint* en `GROUP1_IRQHandler`, pulsa un botón: el programa se detiene en la ISR. Avanza con `next` hasta después de `getEnabledInterruptStatus()` y escribe `print/x pending` para ver qué pin la disparó (`0x40000` = `PA18`, `0x800000` = `PA23`). También puedes poner el *breakpoint* en `GPIO_EXTI_Callback` y usar `print/x gpioPin`. Ten en cuenta que mientras el programa está detenido los rebotes se siguen acumulando en `RIS`.

>[!Caution]
>**No mantengas pulsado el botón de `PA18` al grabar, al pulsar `NRST` ni al conectar la placa.** Es también el pin de invocación del BSL: si está en alto al salir del *reset*, arranca el *bootloader* en lugar de tu programa (ver el [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md#cargar-el-programa-en-la-placa)). El botón de `PA23` no tiene este problema.

# ¿Por qué funciona así?

- **El flanco lo detecta el hardware.** La polaridad se guarda en `POLARITY31_16` (2 bits por pin: desactivado, subida, bajada o ambos). Al detectar el flanco, el GPIO pone a 1 el bit del pin en `RIS` aunque la CPU esté dormida o haciendo otra cosa. La bandera se queda ahí hasta que la limpias, así que una pulsación no se pierde aunque la ISR tarde en atenderla.
- **Dos niveles de habilitación.** `IMASK` (lo hace SysConfig con `DL_GPIO_enableInterrupt()`) decide qué pines pueden pedir interrupción, y el NVIC (lo haces tú con `NVIC_EnableIRQ()`) decide si la CPU la atiende. Hacen falta los dos.
- **Un vector para todos.** Los puertos GPIO, los comparadores (COMP) y el generador de números aleatorios (TRNG) comparten `INT_GROUP1`. Agruparlos ahorra entradas en la tabla de vectores del Cortex-M0+, a cambio de que la ISR tenga que averiguar el origen.
- **Varios flancos, una sola ISR.** Si los dos botones se pulsan a la vez, `getEnabledInterruptStatus()` devuelve los dos bits y se atienden en la misma entrada a la ISR: el *callback* se llama una vez por cada pin.
- **Prioridades.** El Cortex-M0+ tiene 4 niveles (`0` es la más alta). `SysTick_Config()` pone el SysTick en `3`; el grupo 1 queda en `0` mientras `Interrupt Priority` sea `Default`. Por eso la ISR de GPIO no puede ser interrumpida por el SysTick: si durara más de 1 ms, `millis()` perdería cuentas. Otra razón para mantenerla corta.
- **`__WFI()` y el SysTick.** En el modo `SLEEP0` (el que configura SysConfig por defecto) el reloj sigue funcionando, así que el SysTick cuenta y despierta la CPU cada 1 ms. Para dormir más profundo habría que prescindir del SysTick (ver Próximas Implementaciones).

# Equivalencia con STM32 HAL

| STM32 HAL | MSPM0 DriverLib | Nota |
|---|---|---|
| Periférico EXTI (líneas 0-15) | Banderas `RIS`/`IMASK`/`MIS` de cada puerto GPIO | En MSPM0 no hay periférico aparte |
| `PA0` y `PB0` comparten `EXTI0` | Cada pin de cada puerto tiene su propia bandera | Sin restricción de "una línea, un puerto" |
| `GPIO_MODE_IT_RISING` / `_FALLING` | `Trigger Polarity` en SysConfig → `DL_GPIO_setUpperPinsPolarity()` | |
| `EXTI0_IRQHandler`, `EXTI15_10_IRQHandler`… → `HAL_GPIO_EXTI_IRQHandler(pin)` | `GROUP1_IRQHandler` (uno para todo) | La ISR hace a mano el trabajo de `HAL_GPIO_EXTI_IRQHandler()` |
| `HAL_GPIO_EXTI_IRQHandler()` limpia `PR` | `DL_GPIO_clearInterruptStatus()` | En MSPM0 la limpias tú |
| `HAL_GPIO_EXTI_Callback(GPIO_Pin)` + `if (GPIO_Pin == KEY_Pin)` | `GPIO_EXTI_Callback(gpioPin)` + `if (gpioPin == GPIO_BUTTONS_ButtonInterrupt_PIN)` | DriverLib no lo trae: lo escribes tú y lo llama la ISR |
| CubeMX genera `HAL_NVIC_EnableIRQ(EXTI0_IRQn)` | `NVIC_EnableIRQ(GPIO_BUTTONS_INT_IRQN)` en `main()` | SysConfig no lo genera |
| `HAL_NVIC_SetPriority(EXTI0_IRQn, 1, 0)` | `Interrupt Priority` en SysConfig | Afecta a todo `INT_GROUP1` |
| `HAL_GetTick()` | `millis()` (propia) | Ver [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md#contador-de-milisegundos-con-systick) |
| `GPIO_PULLUP` / `GPIO_PULLDOWN` | `Internal Resistor` = `Pull-Up Resistor` / `Pull-Down Resistor` | |

# Resultado Esperado

- Al grabar, los dos LEDs arrancan **apagados**.
- Al **soltar** el botón de la placa (`PA18`), el LED azul cambia de estado al instante. Mientras lo mantienes pulsado no pasa nada.
- Al **pulsar** el botón externo (`PA23`), el LED externo cambia de estado. Los dos botones son independientes y se pueden pulsar a la vez.
- Si **ningún botón responde** pero el programa no está colgado: falta `NVIC_EnableIRQ(GPIO_BUTTONS_INT_IRQN)` en `main()`, o no marcaste `Enable Interrupts` en SysConfig.
- Si **el programa se cuelga con la primera pulsación**: revisa el nombre de `GROUP1_IRQHandler`. Detén el programa con GDB: si está en `Default_Handler`, el nombre está mal escrito.
- Si **solo responde `PA18`**: revisa la conexión del botón externo (de `PA23` a `3V3`) y que tenga `Pull-Down Resistor` y `Trigger on Rising Edge`.
- Si **un LED cambia sin pulsar su botón**: no se está limpiando la bandera con `DL_GPIO_clearInterruptStatus()`.
- Si a veces un LED **cambia también con el movimiento contrario** (el azul al pulsar o el externo al soltar): son los rebotes, la limitación de la [implementación 2](#2-anti-rebote-con-millis-dentro-de-la-isr). Se corrige con la [implementación 3](#3-procesamiento-diferido-con-banderas).
- Si una pulsación **cambia el LED dos veces o ninguna**, aunque sea un toque rápido: los rebotes duran más que `DEBOUNCE_MS`. Súbelo. Si solo ocurre al mantener pulsado el botón, es el caso del punto anterior.
- Si nada funciona y tenías pulsado el botón de `PA18` al encender o al pulsar `NRST`: arrancó el *bootloader*. Suelta el botón y pulsa `NRST`.

# Estructura del Directorio

```
GPIO_Interrupt/
├── README.md
├── images/                     # Capturas de SysConfig
└── GPIO_Interrupt/             # Proyecto de Code Composer Studio
    ├── main.c                  # ISR, callback y anti-rebote
    └── GPIO_Interrupt.syscfg   # Configuración de los pines, las interrupciones y el SysTick
```

# Próximas Implementaciones
- Usar el pin como fuente de **despertar** (`Wakeup Logic` en SysConfig) y dormir en `STOP` o `STANDBY` sin SysTick, midiendo el anti-rebote con un *timer* de bajo consumo.
- Detectar pulsaciones cortas y largas (como en el [ButtonToggleLed](/PerifericosBasicos/ButtonToggleLed/README.md#4-pulsación-corta-y-pulsación-larga)) con `Trigger on Both Edges`.
- Conectar el GPIO a otro periférico por el **Event Fabric** (`Event Publishing Channel`) sin pasar por la CPU.

# Referencias
- [MSPM0 G-Series Technical Reference Manual (SLAU846)](https://www.ti.com/lit/ug/slau846/slau846.pdf), capítulos *GPIO* (interrupciones y eventos) y *Interrupts and Events* (grupos de interrupción).
- [MSPM0G3507 Datasheet (SLASEX6)](https://www.ti.com/lit/ds/symlink/mspm0g3507.pdf), tabla de pines del VQFN-32 y tabla de interrupciones.
- [MSPM0 Bootloader User's Guide (SLAU887)](https://www.ti.com/lit/ug/slau887/slau887.pdf), invocación del BSL por GPIO.
- Documentación de DriverLib (incluida en el SDK): `~/ti/mspm0_sdk_2_12_00_08/docs/english/driverlib/mspm0g1x0x_g3x0x_api_guide/`, módulos GPIO e Interrupt.
- Ejemplos del SDK (son para la LaunchPad: copia la lógica, no los pines): `examples/nortos/LP_MSPM0G3507/driverlib/gpio_input_capture` y `gpio_simultaneous_interrupts`.
- [Repositorio de la WeAct MSPM0G3507 Core Board](https://github.com/WeActStudio/WeActStudio.MSPM0G3507CoreBoard) (esquemático y ejemplos).
- [Versión STM32 de este tutorial (EXTI)](https://github.com/Darcko123/STM32/tree/main/PerifericosBasicos/EXTI).

# Licencia
Este proyecto está bajo la licencia MIT. Consulta el archivo [LICENSE](/LICENSE) para más detalles.
