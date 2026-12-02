# Frequently Asked Questions & Troubleshooting

---

## Serial & USB Configuration

### Q: Why do I get `'SerialUSB1' was not declared in this scope` or `'SerialUSB2' was not declared in this scope` when compiling for Teensy?
**A:** By default, `Config.h` sets `KERNEL_CONSOLE_PORT` to `USB_UART1`, and `imxrt1062_port.cpp` compiles support for `USB_UART0` (`Serial`), `USB_UART1` (`SerialUSB1`), and `USB_UART2` (`SerialUSB2`).

To fix this in the Arduino IDE:
1. Go to **Tools → USB Type**.
2. Select **Triple Serial** (recommended so all three `USB_UARTx` ports work).

If you only want a single USB serial port, switch `KERNEL_CONSOLE_PORT` in `Config.h` to `USB_UART0` and comment out the `SerialUSB1` / `SerialUSB2` cases in `src/ports/imxrt1062/imxrt1062_port.cpp`.

---

### Q: I don't see the ASR RTOS startup banner or `printf()` output in my Serial Monitor. Why?
**A:** Check which port your Serial Monitor is connected to:
- On **Teensy 4.x** with **Triple Serial** enabled, `KERNEL_CONSOLE_PORT` defaults to `USB_UART1` (`SerialUSB1`), which appears as the **second** COM/ttyACM port enumerated by your OS—not the primary programming port (`Serial`).
- On **Raspberry Pi Pico / Pico 2**, `USB_UART0`, `USB_UART1`, and `USB_UART2` all route to `Serial` (the primary USB CDC port).
- In kernel sketches, make sure you call `printf(KERNEL_CONSOLE_PORT, ...)` (with the port as the first argument). In user-space SDK programs (`sdk/`), use `uart_printf(KERNEL_CONSOLE_PORT, ...)` or `uart_println(..., KERNEL_CONSOLE_PORT)`.

---

### Q: Where do HardFault / crash messages go?
**A:** Fault dumps are sent over `DEBUG_VERBOSE_UART_PORT` (default `HARDWARE_UART1` at `115200` baud) so they can still be transmitted even if USB interrupts are disabled during a fault. Connect a USB-to-TTL serial adapter to your board's `HARDWARE_UART1` TX pin (`Pin 1` on Teensy 4.x, `GP0` on Pico/Pico 2) to view crash dumps.

---

## Compilation & Board Selection

### Q: Why did compiling for Raspberry Pi Pico 2 fail with `multiple definition of myPendSV() / SVC_Handler`?
**A:** Earle Philhower's Arduino Pico core defines `-DARDUINO_ARCH_RP2040` for **both** RP2040 and RP2350 boards. Any preprocessor check for RP2040 must explicitly exclude RP2350:
```cpp
#if (defined(PICO_RP2040) || defined(ARDUINO_ARCH_RP2040)) && !defined(PICO_RP2350) && !defined(ARDUINO_ARCH_RP2350)
```
And `Config.h` must check `PICO_RP2350` **before** `PICO_RP2040`.

---

### Q: Why do I see `warning: 'BOARD_NAME' redefined` when compiling for Pico or Pico 2?
**A:** The Arduino Pico core passes `-DBOARD_NAME="..."` on the compiler command line. Placing `#undef BOARD_NAME` right before `#define BOARD_NAME ...` in `rp2040_port.h` and `rp2350_port.h` clears this warning.

---

## Tasks, Synchronization & SD Card

### Q: My board hangs or resets right after boot when no SD card is inserted. How do I disable SD support?
**A:** Comment out `#define SD_CARD_ENABLE` in `Config.h`:
```cpp
//#define SD_CARD_ENABLE
```
When `SD_CARD_ENABLE` is disabled, `os_start()` skips `init_fs()` during boot.

---

### Q: My task suddenly gets killed with `"Stack Overflow!"` in the event log. What happened?
**A:** When `ENABLE_STACK_CHECKING` is active in `Config.h`, `HighWaterTask` fills every task stack with `0xDEADBEEF` (`STACK_FILL_PATTERN`) and monitors unused stack space. If stack usage reaches **92% or higher**, the kernel kills the task to prevent memory corruption.
- **Fix:** Increase the `stack_size` parameter (measured in 32-bit words, e.g., `512` = 2 KB, `1024` = 4 KB) when calling `os_create_task()` or `os_create_dynamic_task()`.

---

### Q: Can multiple tasks wait on the same semaphore or event group?
**A:** Yes. Both semaphores and event groups support multiple concurrent waiting tasks (configured via `MAX_WAITERS_SEMAPHORE` and `MAX_WAITERS_EVENT_GROUPS` in `Config.h`, default `16`). Each waiting task tracks its own timeout (and its own bitmask / `wait_all` condition for event groups).

---

### Q: Can a task lock the same mutex twice (recursive locking)?
**A:** No. Mutexes in ASR RTOS are strictly **non-recursive**. If a task calls `os_lock_mutex()` on a mutex it already owns, the call returns immediately without incrementing a lock counter, and the first `os_unlock_mutex()` call releases the mutex. Additionally, ASR RTOS does not implement priority inheritance, so keep mutex-protected critical sections short and never call `os_delay()` while holding a mutex.

---

## Dynamic `.elf` / `.bin` Programs & SDK (`sdk/`)

### Q: How do I build a `.elf` or `.bin` program using the SDK?
**A:** Copy `examples/Dynamic_programs/Dynamic_Template/`, write your application in `program.c` with `#include "asr_std.h"`, configure `core=` (`m7`, `m0plus`, or `m33`) in `build/board.config`, and run `make` inside `build/`.
- Copy `program.elf` onto your SD card and run it with:
  ```cpp
  os_create_dynamic_task("program.elf", 2048, DEFAULT_TASK_PRIORITY);
  ```
- Or include the generated `program_bin.cpp` in your sketch and run it directly from RAM/Flash without an SD card:
  ```cpp
  exec_elf(program_bin, nullptr, 0);
  ```

---

### Q: Why do I get undefined reference errors for `memcpy`, `memset`, `strlen`, or `snprintf` when building a dynamic `.elf`?
**A:** Dynamic ELF binaries are compiled with `-ffreestanding -nostdlib` so they don't pull in bloated C runtime startup code. Use the freestanding helpers provided in `sdk/asr_string.h` (included automatically via `asr_std.h`), such as `my_memcpy()`, `my_memset()`, `my_strlen()`, `my_strcmp()`, `my_atoi()`, and `mini_snprintf()`.

---

### Q: Why does `Take_Semaphore` vs `take_semaphore` (or `COUNTING` vs `COUNTER`) look slightly different between kernel code and dynamic `.elf` apps?
**A:** Kernel sketches compiled directly with `<ASR_RTOS.h>` call C++ kernel functions directly (`Take_Semaphore()`, `Create_Semaphore(COUNTER)`), whereas standalone C programs in `sdk/` use snake_case SVC wrappers (`take_semaphore()`, `create_semaphore(COUNTING)`) defined in `sdk/asr_sync.h` so they trap cleanly into the kernel via `SVC` instructions without symbol collisions.
