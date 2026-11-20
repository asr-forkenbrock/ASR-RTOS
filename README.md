# ASR RTOS

**ASR RTOS** is a lightweight, real-time operating system for ARM Cortex-M microcontrollers that lets you **dynamically load and execute compiled `.elf` and `.bin` programs directly from an SD card at runtime**. Built from scratch in C/C++, it combines preemptive multithreading, a canary-guarded page heap allocator, synchronization primitives, automated resource garbage collection, and hardware-level fault diagnostics.

---

## Key Features

* **Dynamic `.elf` & `.bin` SD Card Execution:** Load compiled ELF executables (with automatic `.got` relocation and `.bss` zeroing) or raw position-independent binaries from an SD card into executable RAM and spawn them as tasks without reflashing the MCU.
* **Multi-Mode Scheduler:** Supports **Fixed-Priority Preemptive** (with hog watchdog and starvation override), **Round-Robin** (`TIME_SLICE_MS` time slicing), and **Cooperative** scheduling modes.
* **Synchronization & IPC Primitives:** Includes non-recursive **Mutexes** with ownership hand-off on task termination, **Binary & Counting Semaphores** with timeout management, and **Event Groups** (`WaitBits` / `SetBits` with `ANY` or `ALL` bit matching).
* **Canary-Guarded Heap Allocator (`alloc.h` / `alloc.cpp`):** Custom 128-byte page-based allocator featuring `0xBEEFC0DE` canary corruption detection, heap auditing, per-task allocation tracking, and SRAM usage telemetry across split-bank (ITCM/DTCM/OCRAM2) and contiguous memory architectures.
* **Automated Task Resource Reaper:** Tracks per-task heap allocations, stack memory, dynamic program slots, mutex ownership, and open SD file handles—automatically reclaiming all resources when a task returns or is killed.
* **Hardware Fault Diagnostics (`Exceptions.h`):** Relocates the vector table to RAM and catches `HardFault`, `MemManage`, `BusFault`, and `UsageFault` exceptions—dumping stacked CPU registers alongside `CFSR`, `HFSR`, `MMFAR`, and `BFAR` status registers over dedicated debug UART before optional auto-reboot.
* **Multi-Board Support:** Out-of-the-box target configurations for:
  * **Teensy 4.1 / 4.0** (NXP i.MX RT1062 — ARM Cortex-M7 with FPU & MPU)
  * **Raspberry Pi Pico 2** (RP2350 — Dual ARM Cortex-M33)
  * **Raspberry Pi Pico** (RP2040 — ARM Cortex-M0+)

---

## Project Structure

ASR RTOS follows the Arduino 1.5+ library specification (`library.properties` + `src/`), separating the portable kernel core from hardware-specific MCU ports:

```text
/ASR_RTOS
├── Docs/                        # Architecture notes and hardware guides
├── examples/                    # Example sketches (#include <ASR_RTOS.h>)
├── src/
│   ├── ASR_RTOS.h               # Top-level public API header
│   ├── kernel/                  # Hardware-independent RTOS core
│   │   ├── alloc.h / .cpp       # Page-based canary heap allocator & SRAM telemetry
│   │   ├── dynamic_tasks.h/.cpp # ELF/BIN parser, GOT patcher, and dynamic loader
│   │   ├── os_functions.h/.cpp  # High-level kernel APIs, task/heap & FS wrappers
│   │   ├── rtos.h / .cpp        # TCB, Scheduler, Mutexes, Semaphores, Event Groups & Reaper
│   │   └── syscalls.h / .cpp    # SVC Handler and system call dispatch table
│   ├── drivers/                 # Kernel peripherals
│   │   └── serial.h / .cpp      # Thread-safe formatted UART/USB serial print library
│   └── ports/                   # MCU-specific configs, GPIO maps & assembly stubs
│       ├── imxrt1062/           # Teensy 4.0 / 4.1 port (Cortex-M7)
│       ├── rp2040/              # Raspberry Pi Pico port (Cortex-M0+)
│       └── rp2350/              # Raspberry Pi Pico 2 port (Cortex-M33)
├── tests/                       # Host-side unit tests & allocator fuzzers
│   └── test_alloc.cpp
├── rtos_config.h                # User-editable kernel configuration
├── library.properties           # Arduino IDE / CLI library metadata
├── LICENSE
└── README.md
```

---

## Installation

### Arduino IDE / Arduino CLI
1. Download or clone this repository into your Arduino `libraries` folder (e.g., `~/Arduino/libraries/ASR_RTOS` or `Documents\Arduino\libraries\ASR_RTOS`).
   * *For active kernel development on Linux/macOS:* Symlink your working repo so edits reflect immediately:
     ```bash
     ln -s /path/to/ASR_RTOS ~/Arduino/libraries/ASR_RTOS
     ```
2. Restart the Arduino IDE.
3. Include `<ASR_RTOS.h>` at the top of your sketch, or open a starter sketch via **File → Examples → ASR_RTOS**.

### PlatformIO
Add the repository path to `lib_deps` or `lib_extra_dirs` in your `platformio.ini`, then `#include <ASR_RTOS.h>`.

---

## Supported Boards & Architecture Summary

| Board | Microcontroller | Core Architecture | Dynamic Exec RAM Region |
| :--- | :--- | :--- | :--- |
| **Teensy 4.1 / 4.0** | NXP i.MX RT1062 | ARM Cortex-M7 | RAM2 / Heap (MPU Executable + I/D Cache Flush) |
| **Pico 2** | RP2350 | ARM Cortex-M33 | Contiguous SRAM (`0x20000000` – `__StackTop`) |
| **Pico** | RP2040 | ARM Cortex-M0+ | Contiguous SRAM (`0x20000000` – `__StackTop`) |

---

## Getting Started

### 1. Basic Setup in Sketch

Include `<ASR_RTOS.h>` in your sketch, define your initial tasks inside `Start_tasks()` (or `init_sys_tasks()`), and call `os_start()` inside `setup()`.

```cpp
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

void Start_tasks() {
    // os_create_task(entry_function, task_name, stack_size_words, priority)
    os_create_task(Task1, "Task_1", 1024, 3);
    os_create_task(Task2, "Task_2", 1024, 5);
}

void setup() {
    os_start(); // Initializes UART, hardware info, SD filesystem, and starts scheduler
}

void loop() {
    // Execution is managed by the RTOS scheduler
}
```

### 2. Loading `.elf` or `.bin` Programs from an SD Card

When `EXECUTE_BINARY_ENABLE` and `SD_CARD_ENABLE` are enabled in `rtos_config.h`, you can dynamically load and execute compiled programs from the SD card at runtime:

```cpp
void Start_tasks() {
    // Spawns LauncherTask, parses the ELF/BIN headers, relocates .got, and executes
    os_create_dynamic_task("APP.ELF", 2048, 4);
}
```

---

## Configuration Options (`rtos_config.h`)

Customize kernel behavior in `rtos_config.h`:

* **Scheduler Policy:** Define one of `FIXED_PRIORITY_PREEMPTIVE`, `ROUND_ROBIN`, or `COOPERATIVE`.
* **Time Slicing & Watchdog:** Configure `TIME_SLICE_MS` for Round-Robin rotation, or enable `WATCHDOG_ENABLED` (`WATCHDOG_HOG_TIME` / `WATCHDOG_LAZY_TIME`) for starvation prevention in Fixed-Priority mode.
* **Task & Memory Limits:** Configure `MAX_TASKS`, `DEFAULT_STACK_SIZE`, `PROGRAM_MAX_SIZE`, and `MAX_TASK_ALLOCATIONS`.
* **Stack Watermarking:** Set `STACK_FILL_PATTERN` to track per-task stack high-water usage.

---

## System Calls (`syscalls.h` / `syscalls.cpp`)

Tasks and dynamically loaded SD programs invoke kernel services through ARM `SVC` software interrupts:

| SVC # | Category | Functionality |
| :---: | :--- | :--- |
| `1–3` | Task | Create/exec dynamic task, destroy task (`PID`), delay (`ms`) |
| `4–10` | Task | Get state, get name, get `PID`, yield, suspend, resume, set priority |
| `11` | Scheduler | Start first task (kernel internal; rejected once running) |
| `12–18` | Serial | UART available, read, and formatted print (`%s`, `%d`, `%c`, `%x`, `%b`) |
| `20–25` | Memory | Per-task `os_malloc` / `os_free`, heap stats (`HEAP*`), stack high-water (`STACK*`), task & SRAM info (`MEM_STAT*`) |
| `30–43` | File System | Directory & file I/O (`mkdir`, `open`, `read`, `write`, `close`, `seek`, `open_next`) |
| `50–54` | Peripherals | `pinMode`, `digitalRead`, `digitalWrite`, `analogRead`, `analogWrite` |
| `55–58` | Hardware | System reset, hardware/CPU info (`HARDWARE*`), system ticks, real-time clock struct (`TIME*`) |

---

## Known Limitations

* **Privileged Execution & Flat Memory Space:** Tasks currently execute in privileged Thread mode without strict per-task hardware MPU isolation; dynamically loaded programs share the global address space.
* **Non-Recursive Mutexes without Priority Inheritance:** Mutexes are non-recursive and do not yet implement priority inheritance (planned for v1.1). Keep mutex-protected critical sections short and avoid blocking while holding a lock.

---

## License & Third-Party Notices

**ASR RTOS** is dual-licensed:
* **Open-Source License (GPLv3):** Free to use, modify, and distribute under the terms of the **GNU General Public License v3.0 (GPLv3)** for open-source projects, hobbyists, and educational use.
* **Commercial License:** Available for companies and developers who wish to integrate ASR RTOS into proprietary, closed-source commercial products without GPLv3 copyleft obligations. Contact the maintainer for commercial licensing inquiries.

Underlying board cores and HAL drivers (such as Arduino Core, PJRC Teensyduino, and Raspberry Pi Pico SDK) remain subject to their respective open-source licenses (LGPLv2.1+, MIT, and BSD-3-Clause).
