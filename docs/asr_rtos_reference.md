# ASR RTOS API Reference

Complete function and type reference for **ASR RTOS**, covering both the **Kernel / HAL API** (`ASR_RTOS.h`, `RTOS.h`, `OS_Functions.h`, `Serial.h`, `alloc.h`, `dynamic_tasks.h`, and port headers) and the **User-Space C SDK** (`sdk/asr_std.h`, `asr_os.h`, `asr_sync.h`, `asr_gpio.h`, `asr_uart.h`, `asr_string.h`, `asr_types.h`).

---

## Part I: Kernel & HAL API

### 1. Kernel Startup & System Control

#### `void os_start()`
Initializes `KERNEL_CONSOLE_PORT` and `DEBUG_VERBOSE_UART_PORT` at `115200` baud, prints the ASR RTOS startup banner, spawns system tasks (`idle_task`, `CPU_Mon`, `Tsk_HiWtr`), populates `hardware_info`, mounts the SD card (if `SD_CARD_ENABLE` is defined), and starts the scheduler.
- **Note:** This function never returns.

#### `void os_start_scheduler(void)`
Creates the internal `Mutex_UART`, sets up the RAM exception vector table (`setup_exception_vector()`), and triggers `SVC 11` to launch the first task. Called automatically by `os_start()`.

#### `void init_sys_tasks()`
Creates the built-in kernel tasks (`idle_task`, `cpu_monitor_task`, and `HighWaterTask` when `ENABLE_STACK_CHECKING` is enabled). Called automatically by `os_start()`.

#### `bool os_scheduler_started()`
Returns `true` if the RTOS scheduler has been started, or `false` during pre-scheduler setup.

#### `static inline bool in_isr()`
Reads the ARM `IPSR` register and returns `true` if the CPU is currently running inside an interrupt or exception handler.

#### `void controller_reset()`
Triggers a hardware system reset via the ARM Cortex-M `AIRCR` register (`0xE000ED0C`).

#### `void os_SEND_EVENT(const char* str, int id = -1)`
Logs a timestamped kernel or task event message (`HH:MM:SS.mmm : <task> : <str>`) to `KERNEL_CONSOLE_PORT` when `LOGGER_ENABLED` is defined in `Config.h`.

---

### 2. Task Management

#### `void os_create_task(void (*entry)(void), const char *name, int stack_size = DEFAULT_STACK_SIZE, int prio = DEFAULT_TASK_PRIORITY)`
Creates a new static task and adds it to the scheduler queue.
- **`entry`**: Function pointer (`void fn(void)`) for the task entry point.
- **`name`**: Task name string.
- **`stack_size`**: Stack size in **32-bit words** (e.g., `1024` = 4 KB). Must be between `MIN_STACK_SIZE` and `MAX_STACK_SIZE`.
- **`prio`**: Task priority (`MIN_PRIORITY` = `1` highest, `MAX_PRIORITY` = `32` lowest).

#### `void os_create_dynamic_task(const char* filename, int stack_size, int priority)`
Spawns a task that loads and runs an external `.elf` or `.bin` program from the SD card. Requires `EXECUTE_BINARY_ENABLE`.
- **`filename`**: Path to the `.elf` or `.bin` binary on the SD card.
- **`stack_size`**: Stack size in 32-bit words.
- **`priority`**: Task priority (`1`–`32`).

#### `void os_delay(long long ms)`
Places the calling task into the `SLEEPING` state for `ms` milliseconds and triggers a context switch (`PENDSV`).

#### `void os_yield()`
Voluntarily yields the CPU to the next eligible `READY` task by triggering `PENDSV`.

#### `void os_kill_task(int ProcessID)`
Marks the task matching `ProcessID` as `TERMINATED` and queues it for cleanup by `task_reaper()` (which frees its stack, dynamic program slot, task heap allocations, mutexes, and open file handles). Cannot kill PID `0` (`idle_task`).

#### `void task_exit(void)`
Default return address placed in `LR` for all tasks. Automatically terminates the calling task if its entry function returns.

#### `void os_suspend_task(int pid)`
Transitions the task with `pid` to the `SUSPENDED` state so the scheduler will not run it until resumed.

#### `void os_ready_task(int pid)`
Transitions a `SUSPENDED` (or non-terminated) task back to the `READY` state.

#### `int os_get_task_state(int pid)`
Returns the current `STATE` enum value (`RUNNING`, `READY`, `SLEEPING`, `BLOCKED`, `EMPTY`, `SUSPENDED`, `TERMINATED`) for `pid`, or `EMPTY` if not found.

#### `int os_get_task_id()` / `int os_get_task_id(const tcb_t& task)`
Returns the unique task ID (PID) of the currently running task, or of the specified `tcb_t`.

#### `int os_get_task_priority(int pid)`
Returns the priority level (`1`–`32`) of the task matching `pid`, or `-1` if not found.

#### `void os_change_task_priority(int new_priority)`
Updates the calling task's priority to `new_priority` and logs a kernel event.

#### `void os_task_set_priority(int new_priority)`
Updates the calling task's priority to `new_priority` and immediately triggers a context switch (`PENDSV`).

#### `tcb_t* find_task_by_pid(uint32_t pid)`
Searches `Tasks[]` and returns a pointer to the `tcb_t` with `task_id == pid`, or `nullptr` if not found.

#### `void CheckHighWater(tcb_t &t)`
Scans `t.stack` against `STACK_FILL_PATTERN` (`0xDEADBEEF`) to update `t.used_stack` and `t.highwater`. Automatically kills the task if stack usage reaches $\ge 92\%$.

---

### 3. Synchronization & IPC

#### Mutexes (Non-Recursive)

- **`int os_create_mutex()`**: Allocates a mutex from `MutexPool` and returns its index (`0` to `MAX_MUTEXES - 1`), or `-1` if none are available.
- **`void os_lock_mutex(int mutex_num)`**: Acquires `mutex_num`. If locked by another task, blocks the calling task (`BLOCKED`), appends it to the mutex wait queue (`MAX_WAITING_TASKS`), and triggers `PENDSV`. If already owned by the calling task, returns immediately without incrementing a lock count.
- **`void os_unlock_mutex(int mutex_num)`**: Releases `mutex_num` if owned by the calling task. If other tasks are waiting, hands ownership to the next queued task and marks it `READY`.
- **`void os_free_mutex(int mutex_num)`**: Resets and frees `mutex_num` back to `MutexPool`.
- **`void os_release_mutex(uint32_t pid)`**: Removes `pid` from all mutex wait queues and transfers ownership of any mutexes held by `pid`. Called automatically when a task is killed.

#### Semaphores (Multi-Waiter)

- **`uint32_t Create_Semaphore(SemaphoreTypes type)`**: Allocates a semaphore (`BOOLEAN` or `COUNTER`) and returns its unique non-zero ID, or `0` if `MAX_SEMAPHORES` is reached.
- **`bool Take_Semaphore(uint32_t ID, uint32_t delay_time)`**: Attempts to acquire semaphore `ID`. Up to `MAX_WAITERS_SEMAPHORE` tasks can wait concurrently on the same semaphore, each with its own independent timeout (`delay_time` in ms; `0` = non-blocking poll, `UINT32_MAX` = wait forever). Returns `true` if acquired, `false` on timeout or invalid ID.
- **`void Give_Semaphore(uint32_t ID)`**: Signals semaphore `ID` (sets `BOOL_SEMAPORE = true` for `BOOLEAN`, or increments `counter` for `COUNTER`) and wakes queued waiting tasks when the target condition is met.
- **`void Release_Semaphore(uint32_t ID)`**: Wakes all waiting tasks and frees semaphore `ID`.
- **`Semaphore_t* GetSemaphore(uint32_t ID)`**: Returns a pointer to the `Semaphore_t` matching `ID`, or `nullptr` if invalid.

#### Event Groups (Multi-Waiter)

- **`uint32_t Create_EventGroup()`**: Allocates a 32-bit event group and returns its unique non-zero ID, or `0` if `MAX_EVENT_GROUPS` is reached.
- **`void SetBits_EventGroup(uint32_t id, uint32_t set_bit)`**: Bitwise-ORs `set_bit` into `bit_group` and evaluates every task in the waiter list (`MAX_WAITERS_EVENT_GROUPS`), waking each task whose individual bitmask condition is satisfied.
- **`uint32_t WaitBits_EventGroup(uint32_t id, uint32_t reference, bool clear, bool wait_on_all, uint32_t wait_time)`**: Blocks until the specified bit pattern in `reference` is set. Supports multiple concurrent waiters with independent `reference` masks, `wait_on_all` flags (`true` = `AND`, `false` = `OR`), and timeouts (`0` = poll, `UINT32_MAX` = wait forever). If `clear` is `true`, clears the matched bits upon satisfaction. Returns the matched bitmask, or `0` on timeout/error.
- **`void Release_EventGroup(uint32_t id)`**: Wakes all waiting tasks and frees event group `id`.
- **`EventGroup_t* GetEventGroup(uint32_t id)`**: Returns a pointer to the `EventGroup_t` matching `id`, or `nullptr` if invalid.

---

### 4. Memory Management & SRAM Metrics

#### Task-Tracked Heap (`OS_Functions.h`)
- **`void* os_malloc(long mall_size)`**: Allocates `mall_size` bytes from the kernel page allocator and records the pointer in `current_task->heap_tracker[]` so it is automatically freed if the task exits or is killed.
- **`void os_free(void* ptr_to_free)`**: Verifies that `ptr_to_free` belongs to `current_task`, clears its tracking entry, and frees the memory.
- **`void os_free_task_heap(int pid)`**: Frees all heap allocations tracked under `pid`. Called automatically by `task_reaper()`.

#### Page-Based Kernel Allocator (`alloc.h`)
- **`void* my_malloc(size_t size)` / `void* malloc(size_t size)`**: Allocates `size` bytes rounded up to 128-byte pages (`page_size = 128`), prepends a `0xBEEFC0DE` canary word, and rejects allocations once heap usage reaches $\ge 95\%$.
- **`void my_free(void* ptr)` / `void free(void* ptr)`**: Validates the `0xBEEFC0DE` canary word and frees the underlying pages. Halts or reboots on canary corruption.
- **`void* calloc(size_t num, size_t size)`**: Allocates `num * size` bytes and zero-initializes the buffer.
- **`void* realloc(void* ptr, size_t new_size)`**: Resizes an existing allocation to `new_size` bytes, copying existing data up to the smaller of the old or new sizes.
- **`bool check_canary(void* ptr)`**: Returns `true` if the 32-bit canary immediately preceding `ptr` equals `0xBEEFC0DE`.
- **`void heap_audit(void)`**: Checks every active allocation in `allocation_table[]` and logs an error if any canary is corrupted.
- **`HeapStats_t get_heap_stats()`**: Returns a `HeapStats_t` struct containing `total_bytes`, `used_bytes`, `free_bytes`, page counts, active allocation count, and size-bucket breakdowns (`1`, `2`, `3..4`, and `>4` pages).

#### SRAM Inspection (`alloc.h`)

| Function | Return Description |
| :--- | :--- |
| `uint32_t get_total_sram()` | Total available SRAM in bytes (sum of ITCM, DTCM, and RAM2 on Teensy 4.x; full SRAM on RP2040/RP2350). |
| `uint32_t get_used_sram()` | Total SRAM currently in use (code + static `.bss`/`.data` + DMA static + heap). |
| `uint32_t get_code_used_sram()` | SRAM occupied by `.text` (ITCM on Teensy 4.x; `0` on XIP Flash MCUs). |
| `uint32_t get_static_used_sram()` | SRAM occupied by `.data` and `.bss` up to `end_bss`. |
| `uint32_t get_static_dma_used_sram()` | Static RAM2/DMA region usage prior to `start_heap_address` on Teensy 4.x (`0` on RP2040/RP2350). |
| `uint32_t get_heap_size_sram()` | Total managed heap capacity in bytes. |
| `uint32_t get_heap_used_sram()` | Currently allocated heap bytes. |
| `uint32_t get_heap_free_sram()` | Remaining free heap bytes. |

---

### 5. Dynamic Binary & ELF Loader (`dynamic_tasks.h`)

- **`void LoadDiskProgram(const char* filename, int* args)`**: Reads a `.elf` or `.bin` file from the SD card (up to `PROGRAM_MAX_SIZE` bytes) and calls `exec_elf()` or `exec()`.
- **`void exec_elf(uint8_t *elf_data, int* args, int free_bin_mem = 0)`**: Parses a 32-bit ARM ELF image (`Elf32_Ehdr`), calculates required allocation span across loadable sections, allocates a contiguous dynamic program slot, copies `.text`/`.rodata`/`.data`/`.got` sections, zeroes `.bss`, relocates `.got` entries, marks memory executable (`make_program_memory_executable()`), and jumps to `e_entry | 1` in Thumb mode.
- **`void exec(uint8_t *program_bin, size_t program_bin_len, int* args = nullptr, int free_bin_mem = 0)`**: Copies a raw position-independent binary image into a dynamic program slot, marks memory executable, and branches to the base address in Thumb mode.
- **`uint8_t* find_free_slot_dynamic(size_t program_bin_len, tcb_t* task)`**: Allocates a zeroed dynamic slot buffer (`program_bin_len + 128` bytes) and binds it to `task->dynamic_slot_number`.
- **`void free_slot_dynamic(int pid)`**: Frees the dynamic program memory slot owned by `pid`.
- **`void LauncherTask(void)`**: Task wrapper entry point used by `os_create_dynamic_task()` to call `LoadDiskProgram(current_task->name, nullptr)`.

---

### 6. Filesystem / SD Card (`OS_Functions.h`)

Requires `SD_CARD_ENABLE` in `Config.h`. Up to `32` concurrent file handles are tracked per task in `fs_handles[32]`.

| Function | Description |
| :--- | :--- |
| `void init_fs()` | Initializes the SD card interface using `CHIP_SELECT_PIN`. |
| `void fs_create_directory(const char* path)` | Creates directory `path` on the SD card. |
| `void fs_remove_directory(const char* path)` | Removes directory `path`. |
| `void fs_create_file(const char* path)` | Creates an empty file at `path` and closes it. |
| `void fs_remove_file(const char* path)` | Deletes file `path`. |
| `int fs_open_file(const char* path, uint8_t mode)` | Opens `path` (`FILE_READ` / `FILE_WRITE`) and returns a handle `ID`, or `-1` on error. |
| `void fs_close_file(int ID)` | Closes file handle `ID` and releases its slot. |
| `int fs_read_file(int ID)` | Reads and returns the next byte from handle `ID`, or `-1` at EOF/error. |
| `void fs_read_buf_file(int ID, char* buf, int size)` | Reads up to `size` bytes from handle `ID` into `buf`. |
| `void fs_write_file(const char *buffer, int size, int ID)` | Writes `size` bytes from `buffer` to handle `ID`. |
| `int fs_available(int ID)` | Returns remaining readable bytes in handle `ID`, or `-1` if invalid. |
| `int fs_file_size(int ID)` | Returns total size in bytes of handle `ID`, or `-1` if invalid. |
| `void fs_file_seek(int ID, int pos)` | Moves the file cursor of handle `ID` to byte offset `pos`. |
| `int fs_is_directory(int ID)` | Returns `1` if handle `ID` refers to a directory, `0` if a file, `-1` if invalid. |
| `int fs_open_next_file(int ID)` | Opens the next entry inside open directory handle `ID` and returns its new handle `ID`, or `-1`. |
| `const char* fs_file_name(int ID)` | Returns the filename string for handle `ID`, or `""` if invalid. |
| `void fs_rewind_directory(int ID)` | Rewinds directory iteration on handle `ID` back to the first entry. |
| `void os_release_file_handles(uint32_t pid)` | Closes all open file handles owned by `pid`. |

---

### 7. Serial & UART (`Serial.h` & Port HAL)

#### Formatted Printing (`Serial.h`)
Supports format specifiers `%d`, `%i`, `%u`, `%x`, `%X`, `%p`, `%b` (binary), `%f` (with optional `.N` precision), `%c`, `%s`, and width zero-padding (e.g., `%08x`).

- **`void printf(int port, const char *format, ...)`**: Thread-safe formatted print to `port`. Locks `Mutex_UART` when called from a task after the scheduler has started, and bypasses the mutex when called inside an ISR.
- **`void uart_printf_port(int port, const char *format, ...)`**: Unlocked formatted print directly to `port`.
- **`void v_uart_printf_port(int port, const char *format, va_list args)`**: `va_list` backend used by `printf()` and `uart_printf_port()`.
- **`void uart_print_float_port(double num, int precision, int port)`**: Formats and transmits a floating-point number with `precision` decimal places.
- **`void uart_print_int_port(unsigned long num, int port, int padding)`**: Formats and transmits an unsigned integer with optional zero-padding (`padding`).
- **`void uart_print_binary_port(unsigned long num, int port, int padding)`**: Formats and transmits `num` in binary (`padding` defaults to `8` bits, max `32`).

#### Low-Level Port UART Drivers (Port HAL)

| Function | Description |
| :--- | :--- |
| `void init_usb_uart_port(int port, int baud)` | Initializes `USB_UART0`, `USB_UART1`, or `USB_UART2` at `baud`. |
| `void init_hardware_uart_port(int port, int baud)` | Initializes `HARDWARE_UART1`–`HARDWARE_UART6` at `baud`. |
| `int uart_write_port(const char *buffer, uint32_t size, int port)` | Writes `size` bytes from `buffer` to `port`. |
| `void uart_putchar_port(unsigned char c, int port)` | Transmits a single byte `c` to `port`. |
| `void flush_serial(int port)` | Blocks until the TX buffer/shift register for `port` finishes transmitting. |
| `int uart_available(int port)` | Returns bytes available to read on USB UART `port` (`-1` if unsupported). |
| `int uart_read(int port)` | Reads one byte from USB UART `port` (`-1` if empty/unsupported). |
| `int uart_available_port(int port)` | *(Teensy 4.x only)* Returns unread RX ring-buffer bytes for `HARDWARE_UART1`–`6`. |
| `int uart_read_port(int port)` | *(Teensy 4.x only)* Pops and returns the next RX byte from `HARDWARE_UART1`–`6`. |

---

### 8. GPIO, ADC, & PWM (Port HAL)

| Function | Description |
| :--- | :--- |
| `void ADC_Init(void)` | Initializes and calibrates the on-chip ADC hardware. |
| `void GPIO_Init(uint32_t pin, uint32_t mode)` | Configures `pin` as `GPIO_INPUT`, `GPIO_OUTPUT`, `GPIO_INPUT_PULL_UP`, `GPIO_INPUT_PULL_DOWN`, or `GPIO_ANALOG`. |
| `uint32_t GPIO_ReadDigital(uint32_t pin)` | Reads digital logic state (`0` or `1`) from `pin`. |
| `void GPIO_Write(uint32_t pin, float val)` | Drives digital `pin` high (`val != 0`) or low (`val == 0`). |
| `uint16_t GPIO_ReadAnalog(uint32_t pin)` | Performs a 12-bit (`0`–`4095`) analog read on ADC-capable `pin`. |
| `void GPIO_WritePWM(uint32_t pin, uint16_t duty)` | Outputs a ~4 kHz PWM waveform on `pin` with an 8-bit `duty` cycle (`0`–`255`). |

---

### 9. Time & Hardware Inspection (`OS_Functions.h` & Port HAL)

- **`long long os_get_sys_tick()`**: Returns `time_ms`, the monotonic millisecond tick count since scheduler startup.
- **`TIME os_get_time()`**: Returns a `TIME` struct (`{ hour, minute, second, msecond }`) representing elapsed wall-clock uptime.
- **`void os_load_time_struct(TIME* user_time_ptr)`**: Copies the current `TIME` struct into `*user_time_ptr` (if non-null).
- **`void os_load_hardware_struct(HARDWARE* user_hdwr_ptr)`**: Copies `hardware_info` (`cpu_variant`, `cpu_revision`, `cpu_name`, `cpu_arch`, `cpu_speed`, `SoC_name`, `board_name`) into `*user_hdwr_ptr`.
- **`uint32_t get_flash_total()`**: *(RP2040 / RP2350)* Returns total onboard Flash size in kilobytes (`PICO_FLASH_SIZE_BYTES / 1024`).

---

### 10. Supervisor Call (`SVC`) Syscall Table (`syscalls.h`)

External `.elf` and `.bin` programs invoke kernel services using the ARM `SVC #<num>` instruction with arguments in `R0`–`R3` and return values placed in `R0`:

| SVC # | Category | Kernel Function / Action | Arguments (`R0`–`R3`) | Return (`R0`) |
| :--- | :--- | :--- | :--- | :--- |
| `1` | Task | `os_create_dynamic_task` | `R0`: `filename`, `R1`: `stackSize` | `void` |
| `2` | Task | `os_kill_task` | `R0`: `ID` | `void` |
| `3` | Task | `os_delay` | `R0`: `ms` | `void` |
| `4` | Task | `os_get_task_state` | `R0`: `ID` | `STATE` |
| `5` | Task | Get task name | `R0`: `ID` | `const char*` |
| `6` | Task | Get current task ID | — | `int` |
| `7` | Task | `os_yield` | — | `void` |
| `8` | Task | `os_suspend_task` | `R0`: `ID` | `void` |
| `9` | Task | `os_ready_task` | `R0`: `ID` | `void` |
| `10` | Task | `os_change_task_priority` | `R0`: `prio` | `void` |
| `11` | Scheduler | `Start_First_Task` | — | `void` |
| `12` | UART | `uart_available` | `R0`: `port` | `int` |
| `13` | UART | `uart_read` | `R0`: `port` | `int` |
| `14` | UART | Print string (`%s`) | `R0`: `str`, `R1`: `port` | `void` |
| `15` | UART | Print integer (`%d`) | `R0`: `num`, `R1`: `port` | `void` |
| `16` | UART | Print char (`%c`) | `R0`: `chr`, `R1`: `port` | `void` |
| `17` | UART | Print hex (`%x`) | `R0`: `num`, `R1`: `port` | `void` |
| `18` | UART | Print binary (`%b`) | `R0`: `num`, `R1`: `port` | `void` |
| `20` | Memory | `os_malloc` | `R0`: `size` | `void*` |
| `21` | Memory | `os_free` | `R0`: `ptr` | `void` |
| `22` | Memory | Get `HEAP` info | `R0`: `HEAP* out` | `void` |
| `23` | Memory | Get `STACK` info | `R0`: `STACK* out` | `void` |
| `24` | Memory | Get `TASK_INFO` | `R0`: `TASK_INFO* out` | `void` |
| `25` | Memory | Get `MEM_STAT` | `R0`: `MEM_STAT* out` | `void` |
| `30` | FS | `fs_create_directory` | `R0`: `dir` | `void` |
| `31` | FS | `fs_create_file` | `R0`: `filename` | `void` |
| `32` | FS | `fs_open_file` | `R0`: `filename`, `R1`: `mode` | `int` (handle) |
| `33` | FS | `fs_read_file` | `R0`: `id` | `int` |
| `34` | FS | `fs_write_file` | `R0`: `buf`, `R1`: `size`, `R2`: `id` | `void` |
| `35` | FS | `fs_close_file` | `R0`: `id` | `void` |
| `36` | FS | `fs_remove_directory` | `R0`: `dir` | `void` |
| `37` | FS | `fs_remove_file` | `R0`: `filename` | `void` |
| `38` | FS | `fs_is_directory` | `R0`: `id` | `int` |
| `39` | FS | `fs_file_size` | `R0`: `id` | `int` |
| `40` | FS | `fs_file_seek` | `R0`: `id`, `R1`: `pos` | `void` |
| `41` | FS | `fs_open_next_file` | `R0`: `id` | `int` (handle) |
| `42` | FS | `fs_file_name` | `R0`: `id` | `const char*` |
| `43` | FS | `fs_rewind_directory` | `R0`: `id` | `void` |
| `50` | GPIO | `GPIO_Init` | `R0`: `pin`, `R1`: `mode` | `void` |
| `51` | GPIO | `GPIO_ReadDigital` | `R0`: `pin` | `int` |
| `52` | GPIO | `GPIO_Write` | `R0`: `pin`, `R1`: `val` | `void` |
| `53` | GPIO | `GPIO_ReadAnalog` | `R0`: `pin` | `uint16_t` |
| `54` | GPIO | `GPIO_WritePWM` | `R0`: `pin`, `R1`: `val` | `void` |
| `55` | Hardware | `controller_reset` | — | `void` |
| `56` | Hardware | `os_load_hardware_struct` | `R0`: `HARDWARE* out` | `void` |
| `57` | Hardware | `os_get_sys_tick` | — | `int` |
| `58` | Hardware | `os_load_time_struct` | `R0`: `TIME* out` | `void` |
| `61` | IPC | `os_create_mutex` | — | `uint32_t` |
| `62` | IPC | `os_lock_mutex` | `R0`: `mutex_num` | `void` |
| `63` | IPC | `os_unlock_mutex` | `R0`: `mutex_num` | `void` |
| `64` | IPC | `os_free_mutex` | `R0`: `mutex_num` | `void` |
| `65` | IPC | `Create_Semaphore` | `R0`: `SemaphoreTypes` | `uint32_t` |
| `66` | IPC | `Give_Semaphore` | `R0`: `sem_id` | `void` |
| `67` | IPC | `Take_Semaphore` | `R0`: `sem_id`, `R1`: `timeout` | `uint32_t` |
| `68` | IPC | `Release_Semaphore` | `R0`: `sem_id` | `void` |
| `69` | IPC | `Create_EventGroup` | — | `uint32_t` |
| `70` | IPC | `SetBits_EventGroup` | `R0`: `eg_id`, `R1`: `bits` | `void` |
| `71` | IPC | `WaitBits_EventGroup` | `R0`: `eg_id`, `R1`: `bits`, `R2`: `wait_all`, `R3`: `timeout` | `uint32_t` |
| `72` | IPC | `Release_EventGroup` | `R0`: `eg_id` | `void` |
| `73` | Task | `os_create_task` | `R0`: `entry`, `R1`: `name`, `R2`: `stack_size`, `R3`: `prio` | `void` |
| `255` | Debug | Dump registers to `USB_UART1` | — | `void` |

---

## Part II: User-Space C SDK (`sdk/`)

Dynamic `.elf` and `.bin` applications include `#include "asr_std.h"` (which pulls in all six SDK modules below) to access kernel services without linking against standard C runtime libraries.

### 1. Core Types & Constants (`sdk/asr_types.h`)

- **Constants:** `WAIT_FOREVER` (`0xFFFFFFFFU`), `NO_WAIT` (`0U`), `DEFAULT_TASK_PRIORITY` (`5`), `USB_UART1` (`1`), `KERNEL_CONSOLE_PORT` (`USB_UART1`).
- **ABI Structs:** `TIME`, `HEAP`, `STACK`, `TASK_INFO`, `HARDWARE`, `MEM_STAT`.
- **Enums:** `DISK_ACTION` (`FILE_READ`, `FILE_WRITE`).

---

### 2. Task, Memory, Filesystem & System Calls (`sdk/asr_os.h`)

#### Tasks & Scheduling
| Function | SVC # | Description |
| :--- | :--- | :--- |
| `void execute_disk_program(const char *str, int stackSize)` | `1` | Spawns a dynamic task from an ELF/BIN file on the SD card. |
| `void kill_task(int ID)` | `2` | Terminates active task `ID` and triggers kernel resource cleanup. |
| `void sleep(int num)` | `3` | Sleeps the calling task for `num` milliseconds. |
| `int get_task_state(int ID)` | `4` | Returns the current scheduler state code of task `ID`. |
| `const char *get_task_name(int ID)` | `5` | Returns the registered name string of task `ID`. |
| `int get_task_ID(void)` | `6` | Returns the PID of the currently executing task. |
| `void task_yield(void)` | `7` | Voluntarily yields the CPU to the scheduler. |
| `void task_suspend(int ID)` | `8` | Suspends execution of task `ID` until resumed. |
| `void task_resume(int ID)` | `9` | Resumes a previously suspended task by `ID`. |
| `void set_task_priority(int prio)` | `10` | Updates the scheduling priority of the calling task. |
| `void create_task(void (*entry)(void), const char *name, int stack_size, int prio)` | `73` | Spawns a new thread/task inside the running program. |

#### Heap & Memory Telemetry
| Function | SVC # | Description |
| :--- | :--- | :--- |
| `void *malloc(int size)` | `20` | Allocates `size` bytes from the task-tracked page heap. |
| `void *calloc(size_t count, size_t size)` | `20` | Allocates zero-initialized memory for `count * size` bytes. |
| `void free(void *ptr)` | `21` | Frees a previously allocated heap block. |
| `HEAP get_heap_info(void)` | `22` | Queries total and used kernel heap bytes. |
| `STACK get_stack_info(void)` | `23` | Queries current task stack size, usage, and stack pointer. |
| `TASK_INFO get_task_info(void)` | `24` | Queries base load address and binary size of the calling task. |
| `MEM_STAT get_memory_stats(void)` | `25` | Queries full physical SRAM and region breakdown telemetry. |

#### SD Card Filesystem
| Function | SVC # | Description |
| :--- | :--- | :--- |
| `void create_dir(const char *dir)` | `30` | Creates a directory on the SD card. |
| `void create_file(const char *filename)` | `31` | Creates an empty file on the SD card. |
| `int open_file(const char *filename, int mode)` | `32` | Opens a file or directory (`FILE_READ` / `FILE_WRITE`) and returns its handle. |
| `int read_file(int id)` | `33` | Reads the next byte from open file handle `id`. |
| `void write_file(const char *data, int size, int id)` | `34` | Writes `size` bytes to open file handle `id`. |
| `void close_file(int id)` | `35` | Closes an open file or directory handle. |
| `void remove_dir(const char *dir)` | `36` | Removes a directory from the SD card. |
| `void remove_file(const char *filename)` | `37` | Deletes a file from the SD card. |
| `int is_dir(int id)` | `38` | Returns non-zero if handle `id` refers to a directory. |
| `int file_size(int id)` | `39` | Returns the size in bytes of open file handle `id`. |
| `void file_seek(int id, int pos)` | `40` | Moves the cursor of file handle `id` to byte offset `pos`. |
| `int open_next_file(int id)` | `41` | Opens the next entry inside directory handle `id`. |
| `const char *file_name(int id)` | `42` | Returns the entry name string for handle `id`. |
| `void rewind_dir(int id)` | `43` | Resets directory iteration back to the first entry. |
| `bool file_exists(const char *filename)` | Helper | Returns `true` if `filename` can be opened on the SD card. |

#### Hardware & Time
| Function | SVC # | Description |
| :--- | :--- | :--- |
| `void CPU_Reset(void)` | `55` | Triggers a hardware system reset. |
| `HARDWARE get_hardware_info(void)` | `56` | Queries target board, SoC, and CPU clock telemetry. |
| `long get_sys_ticks(void)` | `57` | Returns the monotonic kernel tick counter (`ms`). |
| `TIME get_sys_time(void)` | `58` | Returns formatted system uptime (`hour`, `minute`, `second`, `msecond`). |
| `uint32_t get_uptime_ms(void)` | Helper | Returns total system uptime converted to milliseconds. |

---

### 3. Synchronization Primitives (`sdk/asr_sync.h`)

- **Enums:** `SemaphoreTypes` (`BOOLEAN`, `COUNTING`).

| Function | SVC # | Description |
| :--- | :--- | :--- |
| `uint32_t create_mutex(void)` | `61` | Allocates a new kernel mutex and returns its handle. |
| `void lock_mutex(int mutex_num)` | `62` | Blocks until `mutex_num` is acquired by the calling task. |
| `void unlock_mutex(int mutex_num)` | `63` | Releases ownership of `mutex_num`. |
| `void free_mutex(int mutex_num)` | `64` | Destroys and frees a kernel mutex handle. |
| `uint32_t create_semaphore(enum SemaphoreTypes type)` | `65` | Creates a `BOOLEAN` or `COUNTING` semaphore. |
| `void give_semaphore(uint32_t sem_id)` | `66` | Increments or signals `sem_id`, waking waiting tasks. |
| `uint32_t take_semaphore(uint32_t sem_id, uint32_t timeout)` | `67` | Waits up to `timeout` ms (`NO_WAIT` / `WAIT_FOREVER`) to acquire `sem_id`. |
| `void release_semaphore(uint32_t sem_id)` | `68` | Destroys and frees a kernel semaphore handle. |
| `uint32_t create_event_group(void)` | `69` | Allocates a new 32-bit event flag group. |
| `void set_bits_event_group(uint32_t eg_id, uint32_t bits)` | `70` | Sets one or more event bits in `eg_id`. |
| `uint32_t wait_bits_event_group(uint32_t eg_id, uint32_t bits, bool wait_all, uint32_t timeout)` | `71` | Waits for event bits in `eg_id` (`clear_on_exit = true`). |
| `void release_event_group(uint32_t eg_id)` | `72` | Destroys and frees a kernel event group handle. |

---

### 4. GPIO, ADC & PWM (`sdk/asr_gpio.h`)

- **Enums:** `GPIO_MODE` (`GPIO_INPUT`, `GPIO_OUTPUT`, `GPIO_INPUT_PULL_UP`, `GPIO_INPUT_PULL_DOWN`, `GPIO_ANALOG`), `GPIO_SET` (`GPIO_LOW`, `GPIO_HIGH`).

| Function | SVC # | Description |
| :--- | :--- | :--- |
| `void GPIO_set(int pin, int mode)` | `50` | Configures a GPIO pin direction or peripheral mode. |
| `int GPIO_digital_read(int pin)` | `51` | Reads the logic state (`GPIO_LOW` / `GPIO_HIGH`) of a digital input pin. |
| `void GPIO_digital_write(int pin, int val)` | `52` | Sets a digital output pin to `GPIO_LOW` or `GPIO_HIGH`. |
| `uint16_t GPIO_analog_read(int pin)` | `53` | Samples an analog ADC input channel (`0`–`4095`). |
| `void GPIO_analog_write(int pin, uint16_t val)` | `54` | Writes an 8-bit PWM duty cycle (`0`–`255`) to a PWM-capable pin. |
| `void GPIO_toggle(int pin)` | Helper | Inverts the current logic state of a digital GPIO pin. |

---

### 5. Serial & Console I/O (`sdk/asr_uart.h`)

| Function | SVC # | Description |
| :--- | :--- | :--- |
| `int uart_available(int port)` | `12` | Returns the number of unread bytes in `port`'s RX buffer. |
| `int uart_read(int port)` | `13` | Reads and removes the next byte from `port`'s RX buffer. |
| `void uart_print_string(const char *str, int port)` | `14` | Transmits a null-terminated string over `port`. |
| `void uart_print_number(int num, int port)` | `15` | Transmits a signed base-10 integer over `port`. |
| `void uart_print_char(char chr, int port)` | `16` | Transmits a single character over `port`. |
| `void uart_print_hex(int num, int port)` | `17` | Transmits an integer formatted in hexadecimal over `port`. |
| `void uart_print_bin(int num, int port)` | `18` | Transmits an integer formatted in binary over `port`. |
| `void uart_println(const char *str, int port)` | Helper | Transmits a null-terminated string followed by `\r\n`. |
| `void uart_printf(int port, const char *fmt, ...)` | Helper | Formats and transmits a `printf`-style string over `port` (160-byte internal buffer). |
| `size_t uart_read_line(int port, char *buf, size_t max_len, bool echo)` | Helper | Blocks (yielding with `sleep(5)`) until CR/LF, reading a line with optional echo and backspace support. |

---

### 6. Freestanding String, Memory & Formatting (`sdk/asr_string.h`)

Self-contained replacements for standard C library routines so position-independent ELF binaries compile cleanly with `-ffreestanding -nostdlib`:

- **Memory:** `my_memset`, `my_memcpy`, `my_memcmp`
- **Strings & Parsing:** `my_strlen`, `my_strcmp`, `my_strncmp`, `my_strncpy`, `my_strncat`, `my_atoi`
- **CLI Tokenizers:** `read_first_token`, `read_second_token`
- **Formatting:** `mini_vsnprintf`, `mini_snprintf` (supports `%s`, `%c`, `%d`, `%u`, `%x`, `%X`, left-alignment `-`, zero-padding `0`, and field widths)
