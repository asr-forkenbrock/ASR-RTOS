# Getting Started with ASR RTOS

Welcome to **ASR RTOS**—a preemptive, cooperative, and round-robin real-time operating system built for ARM Cortex-M microcontrollers (Teensy 4.x, Raspberry Pi Pico, and Raspberry Pi Pico 2) with support for dynamic ELF/binary execution, a standalone user-space C SDK (`sdk/`), mutexes, multi-waiter semaphores and event groups, and SD filesystem access.

---

## 1. Installation

1. Download or clone the `ASR_RTOS` repository into your Arduino `libraries` folder:
   - **Linux:** `~/Arduino/libraries/ASR_RTOS` or `~/.arduino15/libraries/ASR_RTOS`
   - **Windows:** `Documents\Arduino\libraries\ASR_RTOS`
   - **macOS:** `~/Documents/Arduino/libraries/ASR_RTOS`
2. Restart the Arduino IDE (or reload your workspace) so the library is indexed.

---

## 2. Board & IDE Setup

### Teensy 4.0 / Teensy 4.1
1. Install the **Teensy** board package via the Arduino Boards Manager.
2. Select **Tools → Board → Teensy 4.1** (or **Teensy 4.0**).
3. **Important:** Set **Tools → USB Type → Triple Serial**. By default, `KERNEL_CONSOLE_PORT` in `Config.h` is set to `USB_UART1` (`SerialUSB1`), and the Teensy port compiles `USB_UART0` (`Serial`), `USB_UART1` (`SerialUSB1`), and `USB_UART2` (`SerialUSB2`).

### Raspberry Pi Pico (RP2040) & Pico 2 (RP2350)
1. Install the **Raspberry Pi Pico/RP2040/RP2350** board package by Earle Philhower.
2. Select **Tools → Board → Raspberry Pi Pico** or **Raspberry Pi Pico 2** (ARM Cortex-M33 mode—not RISC-V).

---

## 3. Configuring `Config.h`

Before compiling, review `Config.h` to tailor the kernel to your project:

| Macro | Default | Description |
| :--- | :--- | :--- |
| `KERNEL_CONSOLE_PORT` | `USB_UART1` | Default serial port for kernel logs and startup banner (`USB_UART0` = `Serial`, `USB_UART1` = `SerialUSB1`). |
| `DEBUG_VERBOSE_UART_PORT` | `HARDWARE_UART1` | Hardware UART used for HardFault / UsageFault / BusFault register dumps. |
| `FIXED_PRIORITY_PREEMPTIVE` | Enabled | Scheduler mode. Uncomment only **one** of `FIXED_PRIORITY_PREEMPTIVE`, `ROUND_ROBIN`, or `COOPERATIVE`. |
| `SYSTEM_TICK_HZ` | `1000` | System tick rate (default `1000` Hz = 1 ms tick). |
| `MAX_WAITERS_SEMAPHORE` | `16` | Maximum tasks that can wait concurrently on a single semaphore. |
| `MAX_WAITERS_EVENT_GROUPS` | `16` | Maximum tasks that can wait concurrently on a single event group. |
| `SD_CARD_ENABLE` | Enabled | Enables SD card initialization (`init_fs()`) on boot. Comment out if no SD card is attached. |
| `EXECUTE_BINARY_ENABLE` | Enabled | Enables loading `.elf` and `.bin` programs from SD storage or RAM via `os_create_dynamic_task()`, `exec_elf()`, or `exec()`. |
| `ENABLE_STACK_CHECKING` | Enabled | Enables background stack high-water mark monitoring and overflow protection. |

---

## 4. Minimal Blink & Multi-Task Example

Create a new sketch and include `ASR_RTOS.h`. Create your user tasks **before** calling `os_start()` (note that `os_start()` starts the scheduler and never returns):

```cpp
#include <ASR_RTOS.h>

void blink_task(void) {
    GPIO_Init(LED_BUILTIN, GPIO_OUTPUT);
    while (1) {
        GPIO_Write(LED_BUILTIN, GPIO_HIGH);
        os_delay(500);
        GPIO_Write(LED_BUILTIN, GPIO_LOW);
        os_delay(500);
    }
}

void logger_task(void) {
    int count = 0;
    while (1) {
        printf(KERNEL_CONSOLE_PORT, "Heartbeat #%d | Uptime: %lld ms\r\n", count++, os_get_sys_tick());
        os_delay(1000);
    }
}

void setup() {
    // Create tasks before starting the RTOS scheduler
    os_create_task(blink_task, "Blink", 512, DEFAULT_TASK_PRIORITY);
    os_create_task(logger_task, "Logger", 1024, DEFAULT_TASK_PRIORITY);

    // Initializes UARTs, system tasks, SD filesystem, and launches the scheduler
    os_start();
}

void loop() {
    // Never reached once os_start() runs
}
```

---

## 5. Building & Running a Dynamic User-Space App (`sdk/`)

Dynamic apps live outside the kernel binary and include `#include "asr_std.h"` from `sdk/`:

```c
#include "asr_std.h"

void program_entry(int *args) {
    (void)args;
    uart_println("Hello from a dynamic ELF task!", KERNEL_CONSOLE_PORT);

    while (1) {
        sleep(1000);
    }
}
```

1. Open `examples/Dynamic_programs/Dynamic_Template/build/board.config` and set `core=m7` (Teensy 4.x), `core=m0plus` (Pico), or `core=m33` (Pico 2).
2. Run `make` inside `build/` to generate `program.elf`, `program.bin`, and `program_bin.cpp`.
3. Copy `program.elf` onto your SD card and launch it from your sketch with `os_create_dynamic_task("program.elf", 2048, DEFAULT_TASK_PRIORITY);`, or embed `program_bin.cpp` and call `exec_elf(program_bin, nullptr, 0);`.

---

## 6. Core API Quick Reference

### Kernel API (`<ASR_RTOS.h>`)
- **Tasks:** `os_create_task()`, `os_create_dynamic_task()`, `os_delay(ms)`, `os_yield()`, `os_suspend_task(pid)`, `os_ready_task(pid)`, `os_kill_task(pid)`
- **Mutexes:** `os_create_mutex()`, `os_lock_mutex(id)`, `os_unlock_mutex(id)`, `os_free_mutex(id)`
- **Semaphores:** `Create_Semaphore(BOOLEAN | COUNTER)`, `Take_Semaphore(id, timeout)`, `Give_Semaphore(id)`, `Release_Semaphore(id)`
- **Event Groups:** `Create_EventGroup()`, `SetBits_EventGroup(id, bits)`, `WaitBits_EventGroup(id, bits, clear, wait_all, timeout)`, `Release_EventGroup(id)`

### User-Space SDK (`"asr_std.h"`)
- **Tasks:** `create_task()`, `execute_disk_program()`, `sleep(ms)`, `task_yield()`, `task_suspend(id)`, `task_resume(id)`, `kill_task(id)`, `get_task_ID()`
- **Sync:** `create_mutex()`, `lock_mutex()`, `unlock_mutex()`, `create_semaphore(BOOLEAN | COUNTING)`, `take_semaphore()`, `give_semaphore()`, `create_event_group()`, `set_bits_event_group()`, `wait_bits_event_group()`
- **I/O & Files:** `GPIO_set()`, `GPIO_digital_write()`, `GPIO_analog_read()`, `uart_printf()`, `uart_read_line()`, `open_file()`, `read_file()`, `write_file()`, `close_file()`
