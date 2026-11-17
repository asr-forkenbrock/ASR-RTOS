# ASR RTOS

**ASR RTOS** is a lightweight, real-time operating system for ARM Cortex-M microcontrollers that lets you **dynamically load and execute compiled `.elf` and `.bin` programs directly from an SD card at runtime**[cite: 8, 12, 14, 21]. Built from scratch in C/C++, it combines preemptive multithreading, a canary-guarded page heap allocator, synchronization primitives, automated resource garbage collection, and hardware-level fault diagnostics[cite: 11, 13, 15, 16, 20].

---

## Key Features

* **Dynamic `.elf` & `.bin` SD Card Execution:** Load compiled ELF executables (with automatic `.got` relocation and `.bss` zeroing) or raw position-independent binaries from an SD card into executable RAM and spawn them as tasks without reflashing the MCU[cite: 8, 12, 21].
* **Multi-Mode Scheduler:** Supports **Fixed-Priority Preemptive** (with hog watchdog and starvation override), **Round-Robin** (`TIME_SLICE_MS` time slicing), and **Cooperative** scheduling modes[cite: 7, 16, 20, 21].
* **Synchronization & IPC Primitives:** Includes non-recursive **Mutexes** with ownership hand-off on task termination, **Binary & Counting Semaphores** with timeout management, and **Event Groups** (`WaitBits` / `SetBits` with `ANY` or `ALL` bit matching)[cite: 16, 20].
* **Canary-Guarded Heap Allocator (`alloc.h`):** Custom 128-byte page-based allocator featuring `0xBEEFC0DE` canary corruption detection, heap auditing, per-task allocation tracking, and SRAM usage telemetry[cite: 11].
* **Automated Task Resource Reaper:** Tracks per-task heap allocations, stack memory, dynamic program slots, mutex ownership, and open SD file handles—automatically reclaiming all resources when a task returns or is killed[cite: 15, 16, 21].
* **Hardware Fault Diagnostics (`Exceptions.h`):** Relocates the vector table to RAM and catches `HardFault`, `MemManage`, `BusFault`, and `UsageFault` exceptions—dumping stacked CPU registers alongside `CFSR`, `HFSR`, `MMFAR`, and `BFAR` status registers over dedicated debug UART before optional auto-reboot[cite: 13, 14, 21].
* **Multi-Board Support:** Out-of-the-box target configurations for:
  * **Teensy 4.1 / 4.0** (NXP i.MX RT1062 — ARM Cortex-M7 with FPU & MPU)[cite: 14, 21]
  * **Raspberry Pi Pico 2** (RP2350 — Dual ARM Cortex-M33)[cite: 11, 21]
  * **Raspberry Pi Pico** (RP2040 — ARM Cortex-M0+)[cite: 11, 21]

---

## Project Structure

```text
├── Config.h                 # Global system configuration and board selection
├── RTOS.h                   # TCB, Scheduler, Mutexes, Semaphores, Event Groups, and Reaper
├── OS_Functions.h           # High-level kernel APIs, task/heap management, and FS wrappers
├── dynamic_tasks.h          # ELF/BIN parser, GOT patcher, and dynamic program loader
├── alloc.h                  # Page-based canary heap allocator and SRAM telemetry
├── syscalls.h               # SVC Handler and system call dispatch table
├── Serial.h                 # Thread-safe formatted UART/USB serial print library
├── Exceptions.h             # Fault status register decoding and crash dump output
├── iMXRT1062_Config.h       # Board port for Teensy 4.0 / 4.1 (Cortex-M7)
├── RP2350_Config.h          # Board port for Raspberry Pi Pico 2 (Cortex-M33)
└── RP2040_Config.h          # Board port for Raspberry Pi Pico (Cortex-M0+)
```[cite: 11, 12, 13, 14, 15, 17, 18, 20, 21]

---

## Supported Boards & Architecture Summary

| Board | Microcontroller | Core Architecture | Dynamic Exec RAM Region |
| :--- | :--- | :--- | :--- |
| **Teensy 4.1 / 4.0** | NXP i.MX RT1062 | ARM Cortex-M7 | Heap / DMAMEM (MPU Executable + I/D Cache Flush) |
| **Pico 2** | RP2350 | ARM Cortex-M33 | SRAM |
| **Pico** | RP2040 | ARM Cortex-M0+ | SRAM |

---

## Getting Started

### 1. Basic Setup in Sketch

Include `OS_Functions.h` in your sketch, define your initial tasks inside `init_sys_tasks()`, and call `os_start()` inside `setup()`[cite: 15, 21].

```cpp
#include "ASR_RTOS.h"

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

void init_sys_tasks() {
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
```[cite: 15, 21]

### 2. Loading `.elf` or `.bin` Programs from an SD Card

When `EXECUTE_BINARY_ENABLE` and `SD_CARD_ENABLE` are enabled in `Config.h`, you can dynamically load and execute compiled programs from the SD card at runtime[cite: 12, 15, 21]:

```cpp
void init_sys_tasks() {
    // Spawns LauncherTask, parses the ELF/BIN headers, relocates .got, and executes
    os_create_dynamic_task("APP.ELF", 2048, 4);
}
```[cite: 12, 15, 21]

---

## Configuration Options (`Config.h`)

Customize kernel behavior in `Config.h`:

* **Scheduler Policy:** Define one of `FIXED_PRIORITY_PREEMPTIVE`, `ROUND_ROBIN`, or `COOPERATIVE`[cite: 20, 21].
* **Time Slicing & Watchdog:** Configure `TIME_SLICE_MS` for Round-Robin rotation, or enable `WATCHDOG_ENABLED` (`WATCHDOG_HOG_TIME` / `WATCHDOG_LAZY_TIME`) for starvation prevention in Fixed-Priority mode[cite: 20].
* **Task & Memory Limits:** Configure `MAX_TASKS`, `DEFAULT_STACK_SIZE`, `PROGRAM_MAX_SIZE`, and `MAX_TASK_ALLOCATIONS`[cite: 12, 16, 21].
* **Stack Watermarking:** Set `STACK_FILL_PATTERN` to track per-task stack high-water usage[cite: 16, 18, 21].

---

## System Calls (`syscalls.h`)

Tasks and dynamically loaded SD programs invoke kernel services through ARM `SVC` software interrupts[cite: 18, 21]:

| SVC # | Category | Functionality |
| :---: | :--- | :--- |
| `1–3` | Task | Create/exec dynamic task, destroy task (`PID`), delay (`ms`) |
| `4–10` | Task | Get state, get name, get `PID`, yield, suspend, resume, set priority |
| `11` | Scheduler | Start first task (kernel internal; rejected once running) |
| `12–18` | Serial | UART available, read, and formatted print (`%s`, `%d`, `%c`, `%x`, `%b`) |
| `20–25` | Memory | Per-task `os_malloc` / `os_free`, heap stats, stack high-water, task & SRAM info |
| `30–43` | File System | Directory & file I/O (`mkdir`, `open`, `read`, `write`, `close`, `seek`, `open_next`) |
| `50–54` | Peripherals | `pinMode`, `digitalRead`, `digitalWrite`, `analogRead` (returns `float`), `analogWrite` |
| `55–58` | Hardware | System reset, hardware/CPU info, system ticks, real-time clock struct |

---

## Known Limitations

* **Privileged Execution & Flat Memory Space:** Tasks currently execute in privileged Thread mode without strict per-task hardware MPU isolation; dynamically loaded programs share the global address space[cite: 8, 21].
* **Non-Recursive Mutexes without Priority Inheritance:** Mutexes are non-recursive and do not yet implement priority inheritance (planned for v1.1)[cite: 7, 20]. Keep mutex-protected critical sections short and avoid blocking while holding a lock[cite: 20].

---

## License & Third-Party Notices

**ASR RTOS** is dual-licensed:
* **Open-Source License (GPLv3):** Free to use, modify, and distribute under the terms of the **GNU General Public License v3.0 (GPLv3)** for open-source projects, hobbyists, and educational use.
* **Commercial License:** Available for companies and developers who wish to integrate ASR RTOS into proprietary, closed-source commercial products without GPLv3 copyleft obligations. Contact the maintainer for commercial licensing inquiries.

Underlying board cores and HAL drivers (such as Arduino Core, PJRC Teensyduino, and Raspberry Pi Pico SDK) remain subject to their respective open-source licenses (LGPLv2.1+, MIT, and BSD-3-Clause)[cite: 14].
