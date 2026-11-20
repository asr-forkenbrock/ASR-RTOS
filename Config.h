#pragma once

//== Serial Selection ======================================================================================
#define UART0_BAUD_RATE 115200
#define UART1_BAUD_RATE 115200
#define UART2_BAUD_RATE 115200
#define KERNEL_CONSOLE_PORT USB_UART1 // Default UART port for system logs

//== System Logging ========================================================================================
#define LOGGER_ENABLED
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
//#define SD_CARD_ENABLE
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

//== Board ================================================================================================= 
#if defined(__IMXRT1062__)
  #define BOARD_NAME "Teensy 4.1"
  #include "src/ports/imxrt1062/iMXRT1062_Config.h"
  #define SoC_NAME "NXP i.MX RT1062"

#elif defined(__IMXRT1052__)
  #define BOARD_NAME "???"
  #include "src/ports/imxrt1062/iMXRT1062_Config.h"
  #define SoC_NAME "NXP i.MX RT1052"

#elif defined(PICO_RP2350) || defined(ARDUINO_ARCH_RP2350) 
  #define BOARD_NAME "Raspberry Pi Pico 2"
  #include "src/ports/rp2350/RP2350_Config.h"
  #define SoC_NAME "rp2350"

#elif defined(PICO_RP2040) || defined(ARDUINO_ARCH_RP2040)
  #define BOARD_NAME "Raspberry Pi Pico"
  #include "src/ports/rp2040/RP2040_Config.h"
  #define SoC_NAME "rp2040"

#endif


//== Configuration Checks ==================================================================================
#if (defined(FIXED_PRIORITY_PREEMPTIVE) + defined(ROUND_ROBIN) + defined(COOPERATIVE)) > 1
    #error "Select only ONE scheduler mode: FIXED_PRIORITY_PREEMPTIVE, ROUND_ROBIN, or COOPERATIVE"
#endif
#if !defined(FIXED_PRIORITY_PREEMPTIVE) && !defined(ROUND_ROBIN) && !defined(COOPERATIVE)
    //#print "No scheduler selected, defaulting to FIXED_PRIORITY_PREEMPTIVE"
    #define FIXED_PRIORITY_PREEMPTIVE
#endif
