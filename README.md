# ASR RTOS

**ASR RTOS** is a lightweight, real-time operating system for ARM Cortex-M microcontrollers that lets you **dynamically load and run compiled `.elf` and `.bin` programs from an SD card or RAM at runtime**. Built from scratch in C/C++, it combines preemptive, round-robin, and cooperative multithreading with a standalone user-space C SDK (`sdk/`), a canary-guarded page heap allocator, synchronization primitives, automated task resource cleanup, and hardware-level fault diagnostics.

### Kernel Boot & Console Output (`LOGGER_ENABLED`)

![ASR RTOS Serial Console with Logging Enabled](docs/images/logging_enabled.png)
*ASR RTOS startup banner and real-time kernel event log over `USB_UART1` with `LOGGER_ENABLED` active in `Config.h`.*

## Key Features

* **Dynamic `.elf` & `.bin` Execution + User-Space SDK (`sdk/`):** Compile standalone C programs against the modular `sdk/` headers (`asr_os.h`, `asr_gpio.h`, `asr_uart.h`, `asr_sync.h`, `asr_string.h`, `asr_std.h`) and load them from an SD card or RAM with automatic `.got` relocation and `.bss` zeroing—no kernel reflashing required.

* **Multi-Mode Scheduler:** Supports **Fixed-Priority Preemptive** (with hog watchdog and starvation boost), **Round-Robin** (`TIME_SLICE_MS` time slicing), and **Cooperative** scheduling modes.

* **Multi-Waiter Synchronization & IPC Primitives:** Includes non-recursive **Mutexes** with ownership hand-off on task termination, **Binary & Counting Semaphores** with per-waiter timeout management, and **Event Groups** (`WaitBits_EventGroup` / `SetBits_EventGroup` with `ANY` or `ALL` bit matching across multiple concurrent waiting tasks).

* **Canary-Guarded Heap Allocator (`alloc.h` / `alloc.cpp`):** Custom 128-byte page-based allocator featuring `0xBEEFC0DE` canary corruption detection, heap auditing, per-task allocation tracking (`os_malloc` / `os_free`), and SRAM usage telemetry across split-bank (ITCM/DTCM/OCRAM2) and contiguous memory architectures.

* **Automated Task Resource Reaper:** Tracks per-task heap allocations, stack memory, dynamic program slots, mutex ownership, and open SD file handles—automatically reclaiming all resources when a task returns or is killed.

* **Hardware Fault Diagnostics (`Exceptions.h` / `Exceptions.cpp`):** Relocates the vector table to RAM and catches `HardFault`, `MemManage`, `BusFault`, and `UsageFault` exceptions—dumping stacked CPU registers alongside `CFSR`, `HFSR`, `MMFAR`, and `BFAR` status registers over dedicated debug UART before optional auto-reboot.

* **Multi-Board Support:** Out-of-the-box target configurations for:

  * **Teensy 4.1 / 4.0** (NXP i.MX RT1062 — ARM Cortex-M7 with FPU & MPU)

  * **Raspberry Pi Pico 2** (RP2350 — ARM Cortex-M33)

  * **Raspberry Pi Pico** (RP2040 — ARM Cortex-M0+)

## Documentation

* [**Getting Started with ASR RTOS**](docs/getting_started_with_asr_rtos.md) — Installation, IDE/Triple Serial setup, `Config.h` options, and starter examples.

* [**Supported Hardware & Port Reference**](docs/supported_hardware_port_reference.md) — MCU specs, `USB_UARTx` / `HARDWARE_UARTx` pin maps, ADC/PWM behavior, and exception handling.

* [**ASR RTOS API Reference**](docs/asr_rtos_reference.md) — Complete function reference for kernel, task, IPC, memory, filesystem, HAL, and `SVC` syscalls.

* [**Troubleshooting & FAQ**](docs/troubleshooting_faq.md) — Solutions for Triple Serial setup, RP2040/RP2350 build flags, stack watermarks, and dynamic `.elf` builds.

## Project Structure

ASR RTOS follows the Arduino 1.5+ library specification (`library.properties` + `src/`) alongside PlatformIO metadata (`library.json`, `platformio.ini`) and a standalone C SDK (`sdk/`) for dynamic binaries:

```
ASR_RTOS/
├── docs/                                  # Guides, port reference, API reference & FAQ
│   ├── images/
│   │   └── logging_enabled.png            # Console screenshot with LOGGER_ENABLED
│   ├── getting_started_with_asr_rtos.md
│   ├── supported_hardware_port_reference.md
│   ├── asr_rtos_reference.md
│   └── troubleshooting_faq.md
├── examples/
│   ├── Hardcoded_Tasks/                   # 15 compiled-in task & HAL example sketches
│   └── Dynamic_programs/                  # Standalone .elf/.bin SDK programs & host sketches
│       └── Dynamic_Template/              # Starter template with program.c, Makefile, board.config & program.ld
├── sdk/                                   # User-space C SDK for dynamic .elf / .bin apps
│   ├── asr_gpio.h
│   ├── asr_os.h
│   ├── asr_std.h
│   ├── asr_string.h
│   ├── asr_sync.h
│   ├── asr_types.h
│   └── asr_uart.h
├── src/
│   ├── ASR_RTOS.h                         # Top-level public API header
│   ├── kernel/                            # Hardware-independent RTOS core
│   │   ├── alloc.h / .cpp                 # Page-based canary heap allocator & SRAM telemetry
│   │   ├── dynamic_tasks.h / .cpp         # ELF/BIN parser, GOT patcher & dynamic loader
│   │   ├── Exceptions.h / .cpp            # Cortex-M fault handlers & register dump
│   │   ├── init_tasks.h / .cpp            # Built-in system tasks (idle, CPU_Mon, HighWaterTask)
│   │   ├── OS_Functions.h / .cpp          # High-level task, heap, time & SD filesystem APIs
│   │   ├── RTOS.h / .cpp                  # TCB, Scheduler, Mutexes, Semaphores, Event Groups & Reaper
│   │   └── syscalls.h                     # SVC Handler and 73-call system call dispatch table
│   ├── drivers/                           # Kernel peripherals
│   │   └── Serial.h / .cpp                # Thread-safe formatted UART/USB serial print library
│   └── ports/                             # MCU-specific configs, HAL drivers & assembly stubs
│       ├── imxrt1062/                     # Teensy 4.0 / 4.1 port (Cortex-M7)
│       ├── rp2040/                        # Raspberry Pi Pico port (Cortex-M0+)
│       └── rp2350/                        # Raspberry Pi Pico 2 port (Cortex-M33)
├── Config.h                               # User-editable kernel configuration
├── library.json                           # PlatformIO library manifest
├── library.properties                     # Arduino IDE / CLI library metadata
├── platformio.ini                         # Multi-board PlatformIO build environments
├── LICENSE
└── README.md
```

## Installation

### Arduino IDE / Arduino CLI

1. Download or clone this repository into your Arduino `libraries` folder (e.g., `~/Arduino/libraries/ASR_RTOS` or `Documents\Arduino\libraries\ASR_RTOS`).

   * *For active kernel development on Linux/macOS:* Symlink your working repo so edits show up right away:

     ```
     ln -s /path/to/ASR_RTOS ~/Arduino/libraries/ASR_RTOS
     ```

2. Restart the Arduino IDE.

3. For **Teensy 4.x**, set **Tools → USB Type → Triple Serial** so `KERNEL_CONSOLE_PORT` (`USB_UART1` / `SerialUSB1`) is available.

4. Include `<ASR_RTOS.h>` at the top of your sketch, or open a starter sketch via **File → Examples → ASR_RTOS**.

### PlatformIO

Add the repository to `lib_deps` or `lib_extra_dirs` in your `platformio.ini` (see the included `platformio.ini` for Teensy 4.1, Pico, and Pico 2 build flags), then `#include <ASR_RTOS.h>`.

## Supported Boards & Architecture Summary

| Board | Microcontroller | Core Architecture | Dynamic Exec RAM Region | 
| ----- | ----- | ----- | ----- | 
| **Teensy 4.1 / 4.0** | NXP i.MX RT1062 | ARM Cortex-M7 | RAM2 / Heap (MPU Executable + I/D Cache Flush) | 
| **Pico 2** | RP2350 | ARM Cortex-M33 | Contiguous SRAM (`0x20000000` – `__StackTop`) | 
| **Pico** | RP2040 | ARM Cortex-M0+ | Contiguous SRAM (`0x20000000` – `__StackTop`) | 

## Getting Started

### 1. Basic Setup in a Sketch

Include `<ASR_RTOS.h>`, create your user tasks in `setup()`, and launch the scheduler with `os_start()` (`os_start()` never returns):

```
#include <ASR_RTOS.h>

void Task1(void) {
    while (1) {
        os_SEND_EVENT("Task 1 Running...", -1);
        os_delay(1000); // Sleep for 1000 ms
    }
}

void Task2(void) {
    while (1) {
        os_SEND_EVENT("Task 2 Running...", -1);
        os_delay(500);  // Sleep for 500 ms
    }
}

void setup() {
    // os_create_task(entry_function, task_name, stack_size_words, priority)
    os_create_task(Task1, "Task_1", 1024, 3);
    os_create_task(Task2, "Task_2", 1024, 5);

    os_start(); // Initializes UART, system tasks, hardware info, SD filesystem & scheduler
}

void loop() {
    // Never reached once os_start() starts the scheduler
}
```

### 2. Loading `.elf` or `.bin` Programs from an SD Card or RAM

When `EXECUTE_BINARY_ENABLE` is enabled in `Config.h`, you can dynamically load and run standalone programs built with the `sdk/` headers from an SD card (`SD_CARD_ENABLE`) or directly from a RAM buffer:

```
void setup() {
    // From SD card: spawns LauncherTask, parses ELF/BIN headers, relocates .got, and executes
    os_create_dynamic_task("APP.ELF", 2048, 4);

    os_start();
}
```

## Building Dynamic `.elf` & `.bin` Programs (`sdk/`)

Standalone user programs live outside the kernel binary and talk to the kernel only through ARM `SVC` syscalls using the headers in `sdk/`. Each dynamic program project (see `examples/Dynamic_programs/Dynamic_Template/`) uses a `build/` directory containing `board.config`, `program.ld`, and a `Makefile`.

### Prerequisites

Make sure the ARM GNU Embedded Toolchain and `xxd` are installed and on your `PATH`:

* `arm-none-eabi-gcc`

* `arm-none-eabi-objcopy`

* `arm-none-eabi-size`

* `xxd` (for generating C++ byte-array headers for RAM execution)

### 1. Configure `build/board.config`

Edit `board.config` before running `make` to select your target CPU, SDK location, and terminal output options:

```
# Target CPU architecture:
#   core=m7       (Teensy 4.0 / 4.1 - ARMv7E-M, Hard Float, -fPIC)
#   core=m0plus   (Raspberry Pi Pico RP2040 - ARMv6-M, Soft Float, -fPIE)
#   core=m33      (Raspberry Pi Pico 2 RP2350 - ARMv8-M, Soft Float, -fPIE)
core=m0plus

# Optional explicit path to ASR_RTOS/sdk (auto-detected if omitted)
# sdk_dir=/path/to/Arduino/libraries/ASR_RTOS/sdk

# Set to 1 to print ELF section sizes and the xxd C++ byte array to the terminal
terminal_buffer=1
```

#### Architecture Flags Applied Automatically by the `Makefile`

| `core` Setting | Target Board(s) | Compiler & ABI Flags | Linker Flags | 
| ----- | ----- | ----- | ----- | 
| `core=m7` | Teensy 4.0 / 4.1 | `-mcpu=cortex-m7 -mthumb -mfloat-abi=hard -mfpu=fpv5-d16 -O2 -ffreestanding -fno-builtin -fPIC` | `-nostdlib -Wl,-T,program.ld -Wl,--gc-sections` | 
| `core=m0plus` | Raspberry Pi Pico | `-mcpu=cortex-m0plus -mthumb -mfloat-abi=soft -Os -ffreestanding -fno-builtin -fPIE` | `-nostdlib -nostartfiles -Wl,-T,program.ld -Wl,--gc-sections -Wl,-e,program_entry -lgcc` | 
| `core=m33` | Raspberry Pi Pico 2 | `-mcpu=cortex-m33 -mthumb -mfloat-abi=soft -Os -ffreestanding -fno-builtin -fPIE -mpic-data-is-text-relative` | `-nostdlib -nostartfiles -Wl,-T,program.ld -Wl,--gc-sections -Wl,-e,program_entry -lgcc` | 

### 2. Build Pipeline & Generated Artifacts

Navigate to your program's `build/` directory and run `make` (or `make clean` to remove build outputs):

```
cd examples/Dynamic_programs/Dynamic_Template/build
make
```

The `Makefile` finds `SDK_DIR` (checking `sdk_dir` in `board.config`, `../../sdk`, and the default Arduino `libraries/ASR_RTOS/sdk` folder), compiles `../program.c` alongside any `.c` files in `sdk/`, links against `program.ld` with `program_entry` as the entry point, and produces five files:

1. **`program.S`** — Annotated assembly listing generated from `program.c` (`-S`) for inspecting generated instructions and `SVC` traps.

2. **`program.o` & `sdk_*.o`** — Position-independent relocatable object files.

3. **`program.elf`** — Linked 32-bit ARM ELF executable containing `.text`, `.rodata`, `.data`, `.got`, and `.bss` sections. Copy this file onto your SD card and load it via `os_create_dynamic_task("PROGRAM.ELF", stack_size, priority)` or `LoadDiskProgram()`.

4. **`program.bin`** — Raw flat binary image stripped via `arm-none-eabi-objcopy -O binary`. Copy this onto your SD card or run it directly from memory with `exec()`.

5. **`program_bin.cpp`** — C++ `unsigned char program_bin[]` array and `program_bin_len` generated via `xxd -i` so you can embed a `.elf` or `.bin` directly in flash/RAM and launch it with `exec_elf()` or `exec()` without an SD card.

## Configuration Options (`Config.h`)

Customize kernel behavior in `Config.h`:

* **Console & Debug Ports:** Configure `KERNEL_CONSOLE_PORT` (default `USB_UART1`) and `DEBUG_VERBOSE_UART_PORT` (default `HARDWARE_UART1`).

* **Scheduler Policy:** Define one of `FIXED_PRIORITY_PREEMPTIVE`, `ROUND_ROBIN`, or `COOPERATIVE`.

* **Time Slicing & Watchdog:** Configure `TIME_SLICE_MS` for Round-Robin rotation, or enable `WATCHDOG_ENABLED` (`WATCHDOG_HOG_TIME` / `WATCHDOG_LAZY_TIME`) to prevent task starvation in Fixed-Priority mode.

* **Task, IPC & Memory Limits:** Configure `MAX_TASKS`, `DEFAULT_STACK_SIZE`, `PROGRAM_MAX_SIZE`, `MAX_TASK_ALLOCATIONS`, `MAX_MUTEXES`, `MAX_SEMAPHORES` (`MAX_WAITERS_SEMAPHORE`), and `MAX_EVENT_GROUPS` (`MAX_WAITERS_EVENT_GROUPS`).

* **Stack Watermarking & Features:** Toggle `ENABLE_STACK_CHECKING` (`STACK_FILL_PATTERN`), `SD_CARD_ENABLE`, `EXECUTE_BINARY_ENABLE`, `LOGGER_ENABLED`, and `PANIC_REBOOT_ENABLE`.

## System Calls (`src/kernel/syscalls.h`)

Tasks and dynamically loaded SD programs call kernel services through ARM `SVC` software interrupts:

| SVC # | Category | Functionality | 
| ----- | ----- | ----- | 
| `1–3` | Task | Create/exec dynamic task, destroy task (`PID`), delay (`ms`) | 
| `4–10` | Task | Get state, get name, get `PID`, yield, suspend, resume, set priority | 
| `11` | Scheduler | Start first task (kernel internal; rejected once running) | 
| `12–18` | Serial | UART available, read, and formatted print (`%s`, `%d`, `%c`, `%x`, `%b`) | 
| `20–25` | Memory | Per-task `os_malloc` / `os_free`, heap stats (`HEAP*`), stack high-water (`STACK*`), task & SRAM info (`MEM_STAT*`) | 
| `30–43` | File System | Directory & file I/O (`mkdir`, `open`, `read`, `write`, `close`, `seek`, `open_next`) | 
| `50–54` | Peripherals | `GPIO_Init`, `GPIO_ReadDigital`, `GPIO_Write`, `GPIO_ReadAnalog`, `GPIO_WritePWM` | 
| `55–58` | Hardware | System reset, hardware/CPU info (`HARDWARE*`), system ticks, real-time clock struct (`TIME*`) | 
| `61–72` | Sync / IPC | Mutexes (`create`, `lock`, `unlock`, `free`), Semaphores (`create`, `give`, `take`, `release`), Event Groups (`create`, `set`, `wait`, `release`) | 
| `73` | Task | Create static task from dynamic program (`os_create_task`) | 
| `255` | Debug | Dump stacked registers to `USB_UART1` | 

## Known Limitations

* **Privileged Execution & Flat Memory Space:** Tasks currently run in privileged Thread mode without strict per-task hardware MPU isolation; dynamically loaded programs share the global address space.

* **Non-Recursive Mutexes without Priority Inheritance:** Mutexes are non-recursive and do not yet support priority inheritance. Keep mutex-protected critical sections short and avoid blocking while holding a lock.

## License & Third-Party Notices

**ASR RTOS** is dual-licensed:

* **Open-Source License (GPLv3):** Free to use, modify, and distribute under the terms of the **GNU General Public License v3.0 (GPLv3)** for open-source projects, hobbyists, and educational use.

* **Commercial License:** Available for companies and developers who want to integrate ASR RTOS into proprietary, closed-source commercial products without GPLv3 copyleft obligations. Contact the maintainer for commercial licensing inquiries.

Underlying board cores and HAL drivers (such as Arduino Core, PJRC Teensyduino, and Raspberry Pi Pico SDK) remain subject to their respective open-source licenses (LGPLv2.1+, MIT, and BSD-3-Clause).
