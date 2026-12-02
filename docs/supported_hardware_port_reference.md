# Supported Hardware & Port Reference

ASR RTOS isolates architecture-specific registers, context switching, vector tables, and peripheral drivers inside `src/ports/`. The active port is selected automatically in `Config.h` via compiler target macros (`__IMXRT1062__`, `PICO_RP2350`, and `PICO_RP2040` / `ARDUINO_ARCH_RP2040`).

---

## 1. Supported Boards Overview

| Board | SoC | CPU Core | FPU / MPU | Default Max Tasks | Default Heap Cap | Default SD CS Pin |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Teensy 4.0 / 4.1** | NXP i.MX RT1062 | ARM Cortex-M7 (ARMv7E-M) | Yes (`HAS_FPU`, `HAS_MPU`) | `64` | `512 KB` (`RAM2`) | `BUILTIN_SDCARD` |
| **Raspberry Pi Pico** | RP2040 | ARM Cortex-M0+ (ARMv6-M) | No | `16` | `256 KB` (Contiguous SRAM) | `GP13` |
| **Raspberry Pi Pico 2** | RP2350 | ARM Cortex-M33 (ARMv8-M) | Software/Disabled by default | `32` | `512 KB` (Contiguous SRAM) | `GP13` |

> **Note on Raspberry Pi Pico 2:** ASR RTOS targets the **ARM Cortex-M33** mode of the RP2350 (`PICO_RP2350`). RISC-V Hazard3 mode is not supported.

---

## 2. Dynamic Execution & Memory Layout per Port

- **Teensy 4.x (`src/ports/imxrt1062/`):**
  - Heap spans from `_heap_start` (`end_heap_data` in RAM2) to `_heap_end` (`0x20280000`).
  - `make_program_memory_executable()` configures `MPU_RBAR`/`MPU_RASR` region `7` to permit instruction execution in RAM2 and flushes both the Data Cache (`SCB_CACHE_DCCMVAC`) and Instruction Cache (`SCB_CACHE_ICIALLU`) before jumping to loaded `.elf` or `.bin` code.
- **Raspberry Pi Pico & Pico 2 (`src/ports/rp2040/` & `src/ports/rp2350/`):**
  - Heap spans from `__end__` (`end_bss`) up to `__StackLimit` (`start_stack`) in contiguous SRAM (`0x20000000`–`__StackTop`), leaving `8 KB` reserved at the top for the main stack.
  - Execute-Never (`XN`) is not set on SRAM, so `make_program_memory_executable()` issues a `DSB`/`ISB` barrier before branching to dynamic code.

---

## 3. UART & Serial Port Mapping

ASR RTOS uses unified port constants across both the kernel and the user-space SDK (`sdk/asr_uart.h`) so application code remains portable.

### USB Serial Ports
| Constant | Teensy 4.x | Raspberry Pi Pico / Pico 2 |
| :--- | :--- | :--- |
| `USB_UART0` | `Serial` (Main USB CDC) | `Serial` (Main USB CDC) |
| `USB_UART1` | `SerialUSB1` *(requires Dual/Triple Serial)* | Mapped to `Serial` |
| `USB_UART2` | `SerialUSB2` *(requires Triple Serial)* | Mapped to `Serial` |

### Hardware UART Ports (Teensy 4.x)
| Constant | Peripheral | RX Pin | TX Pin |
| :--- | :--- | :--- | :--- |
| `HARDWARE_UART1` | `LPUART6` | Pin `0` | Pin `1` |
| `HARDWARE_UART2` | `LPUART4` | Pin `7` | Pin `8` |
| `HARDWARE_UART3` | `LPUART2` | Pin `15` | Pin `14` |
| `HARDWARE_UART4` | `LPUART3` | Pin `17` | Pin `16` |
| `HARDWARE_UART5` | `LPUART8` | Pin `21` | Pin `20` |
| `HARDWARE_UART6` | `LPUART1` | Pin `25` | Pin `24` |

### Hardware UART Ports (RP2040 / RP2350)
- `HARDWARE_UART1` through `HARDWARE_UART6` map to `Serial1` (`GP0` TX / `GP1` RX by default in the Arduino Pico core).
- **Important:** Because `GP0` and `GP1` are reserved for `Serial1` (`RP2040_RESERVED_PINS`), `GPIO_Init()` and `GPIO_Write()` ignore pins `0` and `1` on RP2040 and RP2350 targets.

---

## 4. GPIO, ADC, and PWM Behavior

- **Digital Modes:** `GPIO_INPUT`, `GPIO_OUTPUT`, `GPIO_INPUT_PULL_UP`, `GPIO_INPUT_PULL_DOWN`, `GPIO_ANALOG`
- **PWM Resolution:** `GPIO_WritePWM(pin, duty)` (and `GPIO_analog_write(pin, val)` in the SDK) accepts an 8-bit duty cycle (`0`–`255`) configured at ~`4 kHz` across all supported ports.
- **ADC Pins:**
  - **Teensy 4.x:** Pins `14`–`27` and `38`–`41` (`ADC1` / `ADC2`, 12-bit `0`–`4095`).
  - **Pico / Pico 2:** `GP26` (`ADC0`) through `GP29` (`ADC3`, 12-bit `0`–`4095`).

---

## 5. Fault & Exception Handling

All three ports relocate the Cortex-M Vector Table (`VTOR`) into SRAM during `setup_exception_vector()` and install handlers for:
- `SVC_Handler` (`#11`) — Supervisor calls (`syscalls.h`)
- `myPendSV` (`#14`) — Context switching (including FPU `S16`–`S31` save/restore on Cortex-M7 when `HAS_FPU` is defined)
- `mySysTick` (`#15`) — 1 ms system tick, semaphore/event-group timeout sweeps, and preemptive/round-robin scheduling
- `HardwareFault_Handler`, `MMUFault_Handler`, `BusFault_Handler`, `UsageFault_Handler` — Prints stacked registers (`R0`–`R3`, `R12`, `LR`, `PC`, `PSR`, `CFSR`, `HFSR`, plus `MMFAR`/`BFAR` when valid) to `DEBUG_VERBOSE_UART_PORT` and reboots if `PANIC_REBOOT_ENABLE` is defined.
