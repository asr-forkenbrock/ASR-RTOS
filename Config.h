/* 
Config.h

ASR RTOS - Custom RTOS with dynamic execution, task management,
mutexes, semaphores, and event groups.
Copyright (C) 2026 Noah Forkenbrock (@asr-forkenbrock) | ASR Computing

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#pragma once

//== Serial Selection ======================================================================================
#define UART0_BAUD_RATE 115200
#define UART1_BAUD_RATE 115200
#define UART2_BAUD_RATE 115200
#define KERNEL_CONSOLE_PORT USB_UART1 // Default UART port for system logs

//== System Logging ========================================================================================
//#define LOGGER_ENABLED
#define LOGGER_UART KERNEL_CONSOLE_PORT

//== Scheduler =============================================================================================
#define FIXED_PRIORITY_PREEMPTIVE  //select a scheduler: ROUND_ROBIN, FIXED_PRIORITY_PREEMPTIVE, COOPERATIVE
#define WATCHDOG_HOG_TIME  500 //when a task has taken this much time running then push it to next task
#define WATCHDOG_LAZY_TIME 500 //when a task has been sitting for this amount of ms it is started
#define MAX_TASKS DEFAULT_MAX_TASKS
#define WATCHDOG_ENABLED
#define TIME_SLICE_MS  10

#define SYSTEM_TICK_HZ 1000 // 1 ms tick time

//== Enable SD card ========================================================================================
#define SD_CARD_ENABLE
#define CHIP_SELECT_PIN Default_sdcard_chip_select 

//== Enable Disk Execution =================================================================================
#define EXECUTE_BINARY_ENABLE
#define BIN_PROGRAM_MEMORY 64 //KB

//== Tasks =================================================================================================
#define DEFAULT_STACK_SIZE 1024  //4 byte words so 1024 is 4kb 
#define MAX_TASK_ALLOCATIONS 128 //max active alloxationa per task
#define MIN_STACK_SIZE 128       // Minimum safe stack space
#define MAX_STACK_SIZE 16384     // Maximum allowed stack space per task
#define DEFAULT_TASK_PRIORITY 5  //Default task priority
#define MIN_PRIORITY   1         // Highest priority level
#define MAX_PRIORITY   32        // Lowest priority level
#define PROGRAM_MAX_SIZE PROGRAM_MAX_SIZE_DEFAULT
#define MAX_SEMAPHORES 16
#define MAX_WAITERS_SEMAPHORE 10 
#define MAX_EVENT_GROUPS 16
#define MAX_WAITERS_EVENT_GROUPS 10 

//== Debugging =============================================================================================
//#define DEBUG_HEAP_CALLS
//#define DEBUG_SVC
//#define EXEC_BIN_DEBUG 
#define HARDFAULT_DEBUG_VERBOSE 
#define DEBUG_VERBOSE_UART_PORT HARDWARE_UART1
#define PANIC_REBOOT_ENABLE

//== System ================================================================================================
#define STACK_FILL_PATTERN 0xDEADBEEF // Used for watermark checking
#define ENABLE_STACK_CHECKING
//#define LOW_POWER_MODE
#define KERNEL_HEAP_SIZE_KB 32
#define USER_HEAP_SIZE_KB   128

//== HAL Drivers ===========================================================================================
#define USE_ASR_ALLOC
#if defined(__IMXRT1062__)
  #include "src/ports/imxrt1062/imxrt1062_port.h"
#elif defined(PICO_RP2350) || defined(ARDUINO_ARCH_RP2350) 
  #include "src/ports/rp2350/rp2350_port.h"
#elif defined(PICO_RP2040) || defined(ARDUINO_ARCH_RP2040) 
  #include "src/ports/rp2040/rp2040_port.h" 
#endif

//== Configuration Checks ==================================================================================
#if (defined(FIXED_PRIORITY_PREEMPTIVE) + defined(ROUND_ROBIN) + defined(COOPERATIVE)) > 1
    #error "Select only ONE scheduler mode: FIXED_PRIORITY_PREEMPTIVE, ROUND_ROBIN, or COOPERATIVE"
#endif
#if !defined(FIXED_PRIORITY_PREEMPTIVE) && !defined(ROUND_ROBIN) && !defined(COOPERATIVE)
    //#print "No scheduler selected, defaulting to FIXED_PRIORITY_PREEMPTIVE"
    #define FIXED_PRIORITY_PREEMPTIVE
#endif
