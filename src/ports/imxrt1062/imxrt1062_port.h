/* 
imxrt1062_port.h  -  Configuration for Teensy 4.0 and Teensy 4.1 using the NXP iMXRT1062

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

#if defined(__IMXRT1062__)

#pragma once
#define BOARD_NAME "Teensy 4.1"
#define SoC_NAME "NXP i.MX RT1062"

///////////////////////////////////////////////////////////////////////////////////////////////////
// Libraries & Drivers ////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
#include <reent.h>
#include <SD.h>
#include "imxrt.h"
#include <malloc.h> 
#include <cstdlib>

void os_SEND_EVENT(const char* str, int index); 
///////////////////////////////////////////////////////////////////////////////////////////////////
// Libraries & Drivers ////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// Sync ///////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
#define MAX_MUTEXES 16 
#define MAX_WAITING_TASKS 32

static inline uint32_t irq_save(void){
    uint32_t p;
    asm volatile("mrs %0, primask \n cpsid i" : "=r"(p) :: "memory");
    return p;
}
static inline void irq_restore(uint32_t p){
    asm volatile("msr primask, %0" :: "r"(p) : "memory");
}

#define DISABLE_IRQ  uint32_t _irq_state = irq_save()
#define ENABLE_IRQ   irq_restore(_irq_state)
///////////////////////////////////////////////////////////////////////////////////////////////////
// Sync ///////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// Scheduling /////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
#define KICKOFF_SCHEDULER  *(volatile uint32_t *)0xE000ED20 |= (0xFFFFUL << 16)
void mySysTick(void); 
__attribute__((naked)) void Start_First_Task(void); 
///////////////////////////////////////////////////////////////////////////////////////////////////
// Scheduling /////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// Context Switch /////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
#define barriers  __asm volatile ("dsb"); __asm volatile ("isb"); 
#define PENDSV  *(volatile uint32_t *)0xE000ED04 = (1UL << 28); barriers; 
__attribute__((naked)) void myPendSV(void); 
///////////////////////////////////////////////////////////////////////////////////////////////////
// Context Switch /////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// SVC ////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
extern "C" __attribute__((naked)) void SVC_Handler(void); 
///////////////////////////////////////////////////////////////////////////////////////////////////
// SVC ////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// Dynamic Execution //////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
#define SCB_CACHE_DCCMVAC	(*(volatile uint32_t *)0xE000EF68) 
#define SCB_CACHE_ICIALLU	(*(volatile uint32_t *)0xE000EF50)

void ClearCache(uint8_t* program_memory, size_t program_bin_len);
void make_program_memory_executable(uint8_t* program_memory, size_t program_bin_len);
uint32_t *setup_stack(uint32_t entry, uint32_t task_exit, uint32_t *sp); 
///////////////////////////////////////////////////////////////////////////////////////////////////
// Dynamic Execution //////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// Fault Handling /////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
extern "C" __attribute__((naked)) void UsageFault_Handler(void);
extern "C" __attribute__((naked)) void MMUFault_Handler(void);
extern "C" __attribute__((naked)) void HardwareFault_Handler(void);
extern "C" __attribute__((naked)) void BusFault_Handler(void);
///////////////////////////////////////////////////////////////////////////////////////////////////
// Fault Handling /////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// System /////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
#define HAS_FPU
#define HAS_MPU
#define HAS_SD
#define Default_sdcard_chip_select BUILTIN_SDCARD
#define DEFAULT_MAX_TASKS 64
#define start_heap_address ((uintptr_t)&_heap_start)
#define end_heap_address   ((uintptr_t)&_heap_end)
#define PROGRAM_MAX_SIZE_DEFAULT 256 * 1024

void controller_reset();
extern "C" void (* volatile _VectorsRam[])(void);
void setup_exception_vector();
///////////////////////////////////////////////////////////////////////////////////////////////////
// System /////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// Hardware Info //////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
extern "C" {
    extern unsigned long _heap_start; 
    extern unsigned long _heap_end; 
    extern unsigned long _estack; 
    void *_sbrk(int incr); 
    extern unsigned long _stext; 
    extern unsigned long _etext; 
    extern unsigned long _ebss;   
}

inline uintptr_t end_stack  = (uintptr_t)&_estack;
inline uintptr_t start_text = (uintptr_t)&_stext;
inline uintptr_t end_text   = (uintptr_t)&_etext;
inline uintptr_t end_bss    = (uintptr_t)&_ebss;

uint32_t get_flash_total(); 

#define CPU_SPEED F_CPU_ACTUAL
#define BUS_SPEED F_BUS_ACTUAL 

typedef struct {
        int cpu_variant; 
        int cpu_revision; 
        const char* cpu_name; 
        const char* cpu_arch; 
        int cpu_speed;
        const char* SoC_name; 
        const char* board_name;  
} HARDWARE; 

HARDWARE fill_hardware_info(uint32_t cpuid, const char* BOARD_NAME_str, const char* SoC_NAME_str); 
///////////////////////////////////////////////////////////////////////////////////////////////////
// Hardware Info //////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// Serial UART ////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
#define USB_UART0 0
#define USB_UART1 1
#define USB_UART2 2
#define HARDWARE_UART1 3  //Pins: RX=0, TX=1
#define HARDWARE_UART2 4  //Pins: RX=7, TX=8
#define HARDWARE_UART3 5  //Pins: RX=15, TX=14
#define HARDWARE_UART4 6  //Pins: RX=17, TX=16 
#define HARDWARE_UART5 7  //Pins: RX=21, TX=20
#define HARDWARE_UART6 8  //Pins: RX=25, TX=24


void flush_serial(int port); 
int uart_available(int port); 
int uart_read(int port);
void init_usb_uart_port(int port, int baud);

#define LPUART_CLOCK_HZ 24000000UL //24 MHz

struct hardware_uart_t {
    const int RX_SIZE = 256; 
    IMXRT_LPUART_t *port = nullptr; 
    uint8_t  buf[256];
    uint16_t head = 0;
    uint16_t tail = 0;
    int baud = 115200; //default 
}; 

void lpuart_isr(hardware_uart_t *META);
void lpuart_putc(hardware_uart_t *META, uint8_t c);
uint8_t get_next_rx_char_uart(hardware_uart_t* META);

inline hardware_uart_t HARDWARE_UART1_META; 
inline hardware_uart_t HARDWARE_UART2_META; 
inline hardware_uart_t HARDWARE_UART3_META; 
inline hardware_uart_t HARDWARE_UART4_META; 
inline hardware_uart_t HARDWARE_UART5_META; 
inline hardware_uart_t HARDWARE_UART6_META; 

void lpuart6_isr(void);
void lpuart4_isr(void);
void lpuart2_isr(void);
void lpuart3_isr(void);
void lpuart8_isr(void);
void lpuart1_isr(void);

uint32_t lpuart_baud_reg(uint32_t baud);
void init_hardware_uart_port(int port, int baud);
int uart_write_port(const char *buffer, uint32_t size, int port);
void uart_putchar_port(uint8_t c, int port);
int uart_available_port(int port);
int uart_read_port(int port);
///////////////////////////////////////////////////////////////////////////////////////////////////
// Serial UART ////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////



///////////////////////////////////////////////////////////////////////////////////////////////////
// GPIO ///////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////

//No pin interupts current - coming in future versions 

typedef struct {
    IMXRT_GPIO_t *port;
    uint8_t bit;
    volatile uint32_t *mux_reg;
    volatile uint32_t *pad_reg;
    uint8_t adc_num; 
    uint8_t adc_channel; 
    //FlexPWM
    uint8_t pwm_mux; 
    IMXRT_FLEXPWM_t *pwm_mod; 
    uint8_t pwm_submod; 
    uint8_t pwm_channel;
    //QuadTimer
    IMXRT_TMR_t *tmr_mod; 
    uint8_t tmr_channel; 
} pin_map_t;

inline const pin_map_t teensy4_pins[] = {
    // { port, bit, mux_reg, pad_reg, adc_num, adc_ch, pwm_mux, pwm_mod, pwm_submod, pwm_ch, tmr_mod, tmr_ch }
    { &IMXRT_GPIO6,  3, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B0_03, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B0_03, 0,  0, 1, &IMXRT_FLEXPWM1, 0, 2, nullptr,     0 }, //Pin 0  (PWM1_B0)
    { &IMXRT_GPIO6,  2, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B0_02, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B0_02, 0,  0, 1, &IMXRT_FLEXPWM1, 0, 1, nullptr,     0 }, //Pin 1  (PWM1_A0)
    { &IMXRT_GPIO9,  4, &IOMUXC_SW_MUX_CTL_PAD_GPIO_EMC_04,   &IOMUXC_SW_PAD_CTL_PAD_GPIO_EMC_04,   0,  0, 1, &IMXRT_FLEXPWM4, 2, 1, nullptr,     0 }, //Pin 2  (PWM4_A2)
    { &IMXRT_GPIO9,  5, &IOMUXC_SW_MUX_CTL_PAD_GPIO_EMC_05,   &IOMUXC_SW_PAD_CTL_PAD_GPIO_EMC_05,   0,  0, 1, &IMXRT_FLEXPWM4, 2, 2, nullptr,     0 }, //Pin 3  (PWM4_B2)
    { &IMXRT_GPIO9,  6, &IOMUXC_SW_MUX_CTL_PAD_GPIO_EMC_06,   &IOMUXC_SW_PAD_CTL_PAD_GPIO_EMC_06,   0,  0, 1, &IMXRT_FLEXPWM2, 0, 1, nullptr,     0 }, //Pin 4  (PWM2_A0)
    { &IMXRT_GPIO9,  8, &IOMUXC_SW_MUX_CTL_PAD_GPIO_EMC_08,   &IOMUXC_SW_PAD_CTL_PAD_GPIO_EMC_08,   0,  0, 1, &IMXRT_FLEXPWM2, 1, 1, nullptr,     0 }, //Pin 5  (PWM2_A1)
    { &IMXRT_GPIO7, 10, &IOMUXC_SW_MUX_CTL_PAD_GPIO_B0_10,    &IOMUXC_SW_PAD_CTL_PAD_GPIO_B0_10,    0,  0, 2, &IMXRT_FLEXPWM2, 2, 1, nullptr,     0 }, //Pin 6  (PWM2_A2)
    { &IMXRT_GPIO7, 17, &IOMUXC_SW_MUX_CTL_PAD_GPIO_B1_01,    &IOMUXC_SW_PAD_CTL_PAD_GPIO_B1_01,    0,  0, 6, &IMXRT_FLEXPWM1, 3, 2, nullptr,     0 }, //Pin 7  (PWM1_B3)
    { &IMXRT_GPIO7, 16, &IOMUXC_SW_MUX_CTL_PAD_GPIO_B1_00,    &IOMUXC_SW_PAD_CTL_PAD_GPIO_B1_00,    0,  0, 6, &IMXRT_FLEXPWM1, 3, 1, nullptr,     0 }, //Pin 8  (PWM1_A3)
    { &IMXRT_GPIO7, 11, &IOMUXC_SW_MUX_CTL_PAD_GPIO_B0_11,    &IOMUXC_SW_PAD_CTL_PAD_GPIO_B0_11,    0,  0, 2, &IMXRT_FLEXPWM2, 2, 2, nullptr,     0 }, //Pin 9  (PWM2_B2)
    { &IMXRT_GPIO7,  0, &IOMUXC_SW_MUX_CTL_PAD_GPIO_B0_00,    &IOMUXC_SW_PAD_CTL_PAD_GPIO_B0_00,    0,  0, 1, nullptr,         0, 0, &IMXRT_TMR1, 0 }, //Pin 10 (TMR1_0)
    { &IMXRT_GPIO7,  2, &IOMUXC_SW_MUX_CTL_PAD_GPIO_B0_02,    &IOMUXC_SW_PAD_CTL_PAD_GPIO_B0_02,    0,  0, 1, nullptr,         0, 0, &IMXRT_TMR1, 2 }, //Pin 11 (TMR1_2)
    { &IMXRT_GPIO7,  1, &IOMUXC_SW_MUX_CTL_PAD_GPIO_B0_01,    &IOMUXC_SW_PAD_CTL_PAD_GPIO_B0_01,    0,  0, 1, nullptr,         0, 0, &IMXRT_TMR1, 1 }, //Pin 12 (TMR1_1)
    { &IMXRT_GPIO7,  3, &IOMUXC_SW_MUX_CTL_PAD_GPIO_B0_03,    &IOMUXC_SW_PAD_CTL_PAD_GPIO_B0_03,    0,  0, 1, nullptr,         0, 0, &IMXRT_TMR2, 0 }, //Pin 13 (LED / TMR2_0)
    { &IMXRT_GPIO6, 18, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_02, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_02, 1,  7, 1, nullptr,         0, 0, &IMXRT_TMR3, 2 }, //Pin 14 (A0 / TMR3_2)
    { &IMXRT_GPIO6, 19, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_03, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_03, 1,  8, 1, nullptr,         0, 0, &IMXRT_TMR3, 3 }, //Pin 15 (A1 / TMR3_3)
    { &IMXRT_GPIO6, 23, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_07, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_07, 1, 12, 0, nullptr,         0, 0, nullptr,     0 }, //Pin 16 (A2)
    { &IMXRT_GPIO6, 22, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_06, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_06, 1, 11, 0, nullptr,         0, 0, nullptr,     0 }, //Pin 17 (A3)
    { &IMXRT_GPIO6, 17, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_01, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_01, 1,  6, 1, nullptr,         0, 0, &IMXRT_TMR3, 1 }, //Pin 18 (A4 / TMR3_1)
    { &IMXRT_GPIO6, 16, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_00, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_00, 1,  5, 1, nullptr,         0, 0, &IMXRT_TMR3, 0 }, //Pin 19 (A5 / TMR3_0)
    { &IMXRT_GPIO6, 26, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_10, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_10, 1, 15, 0, nullptr,         0, 0, nullptr,     0 }, //Pin 20 (A6)
    { &IMXRT_GPIO6, 27, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_11, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_11, 1,  0, 0, nullptr,         0, 0, nullptr,     0 }, //Pin 21 (A7)
    { &IMXRT_GPIO6, 24, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_08, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_08, 1, 13, 1, &IMXRT_FLEXPWM4, 0, 1, nullptr,     0 }, //Pin 22 (A8 / PWM4_A0)
    { &IMXRT_GPIO6, 25, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_09, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_09, 1, 14, 1, &IMXRT_FLEXPWM4, 1, 1, nullptr,     0 }, //Pin 23 (A9 / PWM4_A1)
    { &IMXRT_GPIO6, 12, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B0_12, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B0_12, 1,  1, 4, &IMXRT_FLEXPWM1, 2, 3, nullptr,     0 }, //Pin 24 (A10 / PWM1_X2)
    { &IMXRT_GPIO6, 13, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B0_13, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B0_13, 1,  2, 4, &IMXRT_FLEXPWM1, 3, 3, nullptr,     0 }, //Pin 25 (A11 / PWM1_X3)
    { &IMXRT_GPIO6, 30, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_14, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_14, 2,  3, 0, nullptr,         0, 0, nullptr,     0 }, //Pin 26 (A12)
    { &IMXRT_GPIO6, 31, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_15, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_15, 2,  4, 0, nullptr,         0, 0, nullptr,     0 }, //Pin 27 (A13)
    { &IMXRT_GPIO8, 18, &IOMUXC_SW_MUX_CTL_PAD_GPIO_EMC_32,   &IOMUXC_SW_PAD_CTL_PAD_GPIO_EMC_32,   0,  0, 1, &IMXRT_FLEXPWM3, 1, 2, nullptr,     0 }, //Pin 28 (PWM3_B1)
    { &IMXRT_GPIO9, 31, &IOMUXC_SW_MUX_CTL_PAD_GPIO_EMC_31,   &IOMUXC_SW_PAD_CTL_PAD_GPIO_EMC_31,   0,  0, 1, &IMXRT_FLEXPWM3, 1, 1, nullptr,     0 }, //Pin 29 (PWM3_A1)
    { &IMXRT_GPIO8, 23, &IOMUXC_SW_MUX_CTL_PAD_GPIO_EMC_37,   &IOMUXC_SW_PAD_CTL_PAD_GPIO_EMC_37,   0,  0, 0, nullptr,         0, 0, nullptr,     0 }, //Pin 30
    { &IMXRT_GPIO8, 22, &IOMUXC_SW_MUX_CTL_PAD_GPIO_EMC_36,   &IOMUXC_SW_PAD_CTL_PAD_GPIO_EMC_36,   0,  0, 0, nullptr,         0, 0, nullptr,     0 }, //Pin 31
    { &IMXRT_GPIO7, 12, &IOMUXC_SW_MUX_CTL_PAD_GPIO_B0_12,    &IOMUXC_SW_PAD_CTL_PAD_GPIO_B0_12,    0,  0, 2, &IMXRT_FLEXPWM1, 1, 1, nullptr,     0 }, //Pin 32 (PWM1_A1)
    { &IMXRT_GPIO9,  7, &IOMUXC_SW_MUX_CTL_PAD_GPIO_EMC_07,   &IOMUXC_SW_PAD_CTL_PAD_GPIO_EMC_07,   0,  0, 1, &IMXRT_FLEXPWM2, 0, 2, nullptr,     0 }, //Pin 33 (PWM2_B0)
    { &IMXRT_GPIO7, 29, &IOMUXC_SW_MUX_CTL_PAD_GPIO_B1_13,    &IOMUXC_SW_PAD_CTL_PAD_GPIO_B1_13,    0,  0, 6, &IMXRT_FLEXPWM1, 3, 2, nullptr,     0 }, //Pin 34 (PWM1_B3)
    { &IMXRT_GPIO7, 28, &IOMUXC_SW_MUX_CTL_PAD_GPIO_B1_12,    &IOMUXC_SW_PAD_CTL_PAD_GPIO_B1_12,    0,  0, 6, &IMXRT_FLEXPWM1, 3, 1, nullptr,     0 }, //Pin 35 (PWM1_A3)
    { &IMXRT_GPIO7, 18, &IOMUXC_SW_MUX_CTL_PAD_GPIO_B1_02,    &IOMUXC_SW_PAD_CTL_PAD_GPIO_B1_02,    0,  0, 6, &IMXRT_FLEXPWM2, 3, 1, nullptr,     0 }, //Pin 36 (PWM2_A3)
    { &IMXRT_GPIO7, 19, &IOMUXC_SW_MUX_CTL_PAD_GPIO_B1_03,    &IOMUXC_SW_PAD_CTL_PAD_GPIO_B1_03,    0,  0, 6, &IMXRT_FLEXPWM2, 3, 2, nullptr,     0 }, //Pin 37 (PWM2_B3)
    { &IMXRT_GPIO6, 28, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_12, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_12, 2,  1, 0, nullptr,         0, 0, nullptr,     0 }, //Pin 38 (A14)
    { &IMXRT_GPIO6, 29, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_13, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_13, 2,  2, 0, nullptr,         0, 0, nullptr,     0 }, //Pin 39 (A15)
    { &IMXRT_GPIO6, 20, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_04, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_04, 2,  9, 0, nullptr,         0, 0, nullptr,     0 }, //Pin 40 (A16)
    { &IMXRT_GPIO6, 21, &IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_05, &IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_05, 2, 10, 0, nullptr,         0, 0, nullptr,     0 }, //Pin 41 (A17)
};

inline IMXRT_GPIO_t* const s_gpioBases[] = {
    nullptr,
    &IMXRT_GPIO1,
    &IMXRT_GPIO2,
    &IMXRT_GPIO3,
    &IMXRT_GPIO4,
    &IMXRT_GPIO5,
    &IMXRT_GPIO6,
    &IMXRT_GPIO7,
    &IMXRT_GPIO8,
    &IMXRT_GPIO9
};

enum GPIO_MODE {
    GPIO_INPUT, 
    GPIO_OUTPUT, 
    GPIO_INPUT_PULL_UP, 
    GPIO_INPUT_PULL_DOWN, 
    GPIO_ANALOG
}; 

enum GPIO_SET {
    GPIO_LOW, 
    GPIO_HIGH
};

typedef struct {
    bool direction; //0-input   1-output
    uint8_t outputLogic;
    uint8_t interruptMode; //0-none   1-low_level   2-high_level   3-rising_edge    4-falling_edge    5-rising_or_falling_edge
    GPIO_MODE Mode;  
    volatile uint32_t *padCtl;
} gpio_pin_config_t; 

void ADC_Init(void);
void GPIO_PinWrite(IMXRT_GPIO_t *base, uint32_t pin, uint8_t output);
void GPIO_PinInit(IMXRT_GPIO_t *base, uint32_t pin, const gpio_pin_config_t *Config);
uint32_t GPIO_GetInstance(IMXRT_GPIO_t *base);
uint32_t GPIO_ReadPinDigital(IMXRT_GPIO_t *base, uint32_t pin);
uint16_t GPIO_ReadAnalog(uint32_t pin);
uint32_t GPIO_ReadDigital(uint32_t pin);
void GPIO_Write(uint32_t pin, uint32_t val);
void GPIO_WritePWM(uint32_t pin, uint16_t duty);
void GPIO_Init(uint32_t pin, uint32_t mode);
///////////////////////////////////////////////////////////////////////////////////////////////////
// GPIO ///////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////

#endif