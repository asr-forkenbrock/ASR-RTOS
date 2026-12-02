/* 
rp2040_port.cpp  -  Configuration for Raspberry Pi Pico - m0+ cpu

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

#if (defined(PICO_RP2040) || defined(ARDUINO_ARCH_RP2040)) && !defined(PICO_RP2350) && !defined(ARDUINO_ARCH_RP2350)

#include "rp2040_port.h"

///////////////////////////////////////////////////////////////////////////////////////////////////
// Scheduling /////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
extern "C" __attribute__((naked)) void Start_First_Task(void){
    __asm volatile (
        ".syntax unified                \n"
        "ldr    r3, =current_task       \n"
        "ldr    r2, [r3]                \n"
        "ldr    r0, [r2]                \n"
        "adds   r0, r0, #16             \n"
        "ldmia  r0!, {r1-r5}            \n"
        "mov    r8,  r1                 \n"
        "mov    r9,  r2                 \n"
        "mov    r10, r3                 \n"
        "mov    r11, r4                 \n"
        "mov    lr,  r5                 \n"
        "subs   r0, r0, #36             \n"
        "ldmia  r0!, {r4-r7}            \n"
        "adds   r0, r0, #20             \n" 
        "msr    psp, r0                 \n"
        "isb                            \n" 
        "ldr    r1, =0xE000E018         \n"
        "movs   r2, #0                  \n"
        "str    r2, [r1]                \n"
        "ldr    r1, =0xE000E010         \n"
        "movs   r2, #7                  \n"
        "str    r2, [r1]                \n"
        "bx     lr                      \n"
        ".align 2                       \n"
        ".ltorg                         \n"
    );
}
///////////////////////////////////////////////////////////////////////////////////////////////////
// Scheduling /////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// Context Switch /////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
__attribute__((naked)) void myPendSV(void){    
    __asm volatile (
        ".syntax unified                    \n"
        "mrs    r0, psp                     \n"
        "ldr    r3, =current_task           \n"
        "ldr    r2, [r3]                    \n"
        "cmp    r2, #0                      \n"
        "beq    1f                          \n" 
        "subs   r0, r0, #36                 \n"
        "stmia  r0!, {r4-r7}                \n"
        "mov    r4, r8                      \n"
        "mov    r5, r9                      \n"
        "mov    r6, r10                     \n"
        "mov    r7, r11                     \n"
        "stmia  r0!, {r4-r7}                \n"
        "mov    r4, lr                      \n"
        "stmia  r0!, {r4}                   \n"
        "subs   r0, r0, #36                 \n"
        "str    r0, [r2]                    \n"
        "1:                                 \n"
        "bl     scheduler_select_next       \n"
        "ldr    r3, =current_task           \n"
        "ldr    r2, [r3]                    \n"
        "ldr    r0, [r2]                    \n"
        "adds   r0, r0, #16                 \n"
        "ldmia  r0!, {r1-r5}                \n"
        "mov    r8,  r1                     \n"
        "mov    r9,  r2                     \n"
        "mov    r10, r3                     \n"
        "mov    r11, r4                     \n"
        "mov    lr,  r5                     \n"
        "subs   r0, r0, #36                 \n"
        "ldmia  r0!, {r4-r7}                \n"
        "adds   r0, r0, #20                 \n"
        "msr    psp, r0                     \n"
        "isb                                \n"
        "bx     lr                          \n"
        ".align 2                           \n"
        ".ltorg                             \n"
    );
}
///////////////////////////////////////////////////////////////////////////////////////////////////
// Context Switch /////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// SVC ////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
extern "C" __attribute__((naked)) void SVC_Handler(void){
    __asm volatile (
        ".syntax unified                \n"
        "mov    r0, lr                  \n"
        "movs   r1, #4                  \n"
        "tst    r0, r1                  \n"
        "bne    1f                      \n"
        "mrs    r0, msp                 \n"
        "b      2f                      \n"
        "1:                             \n"
        "mrs    r0, psp                 \n"
        "2:                             \n"
        "ldr    r1, =SVC_Dispatch       \n"
        "bx     r1                      \n"
        ".align 2                       \n"
        ".ltorg                         \n"
    );
}
///////////////////////////////////////////////////////////////////////////////////////////////////
// SVC ////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// Dynamic Execution //////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
void ClearCache(uint8_t* program_memory, size_t program_bin_len){
    ;;
}

void make_program_memory_executable(uint8_t* program_memory, size_t program_bin_len){
    ;;
} 

uint32_t *setup_stack(uint32_t entry, uint32_t task_exit, uint32_t *sp){
        sp = (uint32_t *)((uintptr_t)sp & ~0x7UL);
        *(--sp) = 0x01000000; //xPSR Thumb bit must be set
        *(--sp) = (uint32_t)entry;
        *(--sp) = (uint32_t)task_exit; 
        *(--sp) = 0; 
        *(--sp) = 0; 
        *(--sp) = 0; 
        *(--sp) = 0; 
        *(--sp) = 0; 
        *(--sp) = 0xFFFFFFFD;
        for(int i=0; i<8; i++){ *(--sp) = 0; }
        return sp; 
}
///////////////////////////////////////////////////////////////////////////////////////////////////
// Dynamic Execution //////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// Fault Handling /////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
extern "C" __attribute__((naked)) void UsageFault_Handler(void){
__asm volatile (
        ".syntax unified            \n"
        "movs   r0, #4              \n"
        "mov    r1, lr              \n"
        "tst    r1, r0              \n"
        "beq    1f                  \n"
        "mrs    r0, psp             \n"
        "b      2f                  \n"
        "1:                         \n"
        "mrs    r0, msp             \n"
        "2:                         \n"
        "ldr    r1, =UsageFault_Handler_C \n"
        "bx     r1                  \n"
        ".align 2                   \n"
        ".ltorg                     \n"
    );
}

extern "C" __attribute__((naked)) void MMUFault_Handler(void){
__asm volatile (
        ".syntax unified            \n"
        "movs   r0, #4              \n"
        "mov    r1, lr              \n"
        "tst    r1, r0              \n"
        "beq    1f                  \n"
        "mrs    r0, psp             \n"
        "b      2f                  \n"
        "1:                         \n"
        "mrs    r0, msp             \n"
        "2:                         \n"
        "ldr    r1, =MMUFault_Handler_C \n"
        "bx     r1                  \n"
        ".align 2                   \n"
        ".ltorg                     \n"
    );
}

extern "C" __attribute__((naked)) void HardwareFault_Handler(void){
__asm volatile (
        ".syntax unified            \n"
        "movs   r0, #4              \n"
        "mov    r1, lr              \n"
        "tst    r1, r0              \n"
        "beq    1f                  \n"
        "mrs    r0, psp             \n"
        "b      2f                  \n"
        "1:                         \n"
        "mrs    r0, msp             \n"
        "2:                         \n"
        "ldr    r1, =HardwareFault_Handler_C \n" 
        "bx     r1                  \n"
        ".align 2                   \n"
        ".ltorg                     \n"
    );
}

extern "C" __attribute__((naked)) void BusFault_Handler(void){
__asm volatile (
        ".syntax unified            \n"
        "movs   r0, #4              \n"
        "mov    r1, lr              \n"
        "tst    r1, r0              \n" 
        "beq    1f                  \n" 
        "mrs    r0, psp             \n" 
        "b      2f                  \n"
        "1:                         \n"
        "mrs    r0, msp             \n"  
        "2:                         \n"
        "ldr    r1, =BusFault_Handler_C \n" 
        "bx     r1                  \n"
        ".align 2                   \n"
        ".ltorg                     \n"
    );
}
///////////////////////////////////////////////////////////////////////////////////////////////////
// Fault Handling /////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// System /////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
void controller_reset(){ 
    (*(volatile uint32_t *)0xE000ED0C) = 0x05FA0004; 
    while(1){ ;; }
}

void setup_exception_vector(){
    *(volatile uint32_t *)0xE000E014 = (CPU_SPEED / 1000) - 1; //1ms tick rate @ 133 MHz clock frequency
    uint32_t *current_vtor = (uint32_t *)(*(volatile uint32_t *)0xE000ED08);
    for(int i = 0; i < 48; i++){ ram_vector_table[i] = (void (*)(void))current_vtor[i]; }
    ram_vector_table[15] = mySysTick; 
    ram_vector_table[14] = myPendSV;  
    ram_vector_table[11] = SVC_Handler;  
    ram_vector_table[3] = HardwareFault_Handler;  
    *(volatile uint32_t *)0xE000ED08 = (uint32_t)ram_vector_table; 
    *(volatile uint32_t*)0xE000ED24 |= (1<<16)|(1<<17)|(1<<18); 
}
///////////////////////////////////////////////////////////////////////////////////////////////////
// System /////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// Hardware Info //////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
uint32_t get_flash_total(){
    return PICO_FLASH_SIZE_BYTES / 1024; 
} 

HARDWARE fill_hardware_info(uint32_t cpuid, const char* BOARD_NAME_str, const char* SoC_NAME_str){
    uint32_t implementer = (cpuid >> 24) & 0xFF;
    uint32_t variant     = (cpuid >> 20) & 0x0F;
    uint32_t part        = (cpuid >> 4)  & 0xFFF;
    uint32_t revision    = cpuid & 0xF; 

    const char *vendor = (implementer == 0x41) ? "ARM" : "Unknown";
    const char *core   = ((part == 0xC27) ? "Cortex-M7" : ((part == 0xC24) ? "Cortex-M4" : ((part == 0xC23) ? "Cortex-M3" : ((part == 0xC20) ? "Cortex-M0" : ((part == 0xC60) ? "Cortex-M0+" : ((part == 0xD21) ? "Cortex-M33" : "Unknown"))))));
    const char *arch   = ((part == 0xC27) ? "ARMv7E-M" : ((part == 0xC24) ? "ARMv7E-M" : ((part == 0xC23) ? "ARMv7-M" : ((part == 0xC20) ? "ARMv7-M" : ((part == 0xC60) ? "ARMv6-M" : ((part == 0xD21) ? "ARMv8-M" : "Unknown"))))));      
    static char cpuName[64]; sprintf(cpuName, "%s %s", vendor, core);

    HARDWARE hardware_info = {
        (int)variant, 
        (int)revision, 
        cpuName, 
        arch, 
        (int)(CPU_SPEED / 1000000), 
        SoC_NAME_str,  
        BOARD_NAME_str 
    }; 
    return hardware_info; 
}
///////////////////////////////////////////////////////////////////////////////////////////////////
// Hardware Info //////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// Serial UART ////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
void flush_serial(int port){
    switch(port){
        case USB_UART0: return Serial.flush(); break;
        case USB_UART1: return Serial.flush(); break;
        case USB_UART2: return Serial.flush(); break;
    }
}


int uart_available(int port){
    switch(port){
        case USB_UART0: return Serial.available(); break;
        case USB_UART1: return Serial.available(); break;
        case USB_UART2: return Serial.available(); break;
    }
    return -1; 
}


int uart_read(int port){
    switch(port){
        case USB_UART0: return Serial.read(); break;
        case USB_UART1: return Serial.read(); break;
        case USB_UART2: return Serial.read(); break;
    }
    return -1; 
}


void init_usb_uart_port(int port, int baud){
    switch(port){
        case USB_UART0: Serial.begin(baud); break;
        //case USB_UART1: SerialUSB1.begin(baud); break;
        //case USB_UART2: SerialUSB2.begin(baud); break;
    }
}

void init_hardware_uart_port(int port, int baud){
// Map HARDWARE_UART1 or HARDWARE_UART3 to Arduino Serial1
    Serial1.begin(baud); 
}

int uart_write_port(const char *buffer, uint32_t size, int port){
    int counter = 0; 
    switch(port){
        case USB_UART0: return Serial.print(buffer); break; 
        case USB_UART1: return Serial.print(buffer); break; 
        case USB_UART2: return Serial.print(buffer); break; 
        //case USB_UART1: return usb_serial2_write(buffer, size); break; 
        //case USB_UART2: return usb_serial3_write(buffer, size); break; 
        // case HARDWARE_UART1: { for(int i=0; i<size; i++){ while(!(LPUART1_STAT & LPUART_STAT_TDRE)); LPUART1_DATA = (char)buffer[i]; counter++; } } break; 
        // case HARDWARE_UART2: { for(int i=0; i<size; i++){ while(!(LPUART2_STAT & LPUART_STAT_TDRE)); LPUART2_DATA = (char)buffer[i]; counter++; } } break; 
        case HARDWARE_UART3: Serial1.print(buffer); break; 
        // case HARDWARE_UART4: { for(int i=0; i<size; i++){ while(!(LPUART4_STAT & LPUART_STAT_TDRE)); LPUART4_DATA = (char)buffer[i]; counter++; } } break; 
        // case HARDWARE_UART5: { for(int i=0; i<size; i++){ while(!(LPUART5_STAT & LPUART_STAT_TDRE)); LPUART5_DATA = (char)buffer[i]; counter++; } } break; 
    } 
    return counter; 
}

void uart_putchar_port(uint8_t c, int port){
    switch(port){
        case USB_UART0: Serial.print((char)c); break; 
        case USB_UART1: Serial.print((char)c); break; 
        case USB_UART2: Serial.print((char)c); break; 
        //case USB_UART1: uart_write_port(&c, 1, port); break; 
        //case USB_UART2: uart_write_port(&c, 1, port); break; 
        // case HARDWARE_UART1: { while(!(LPUART1_STAT & LPUART_STAT_TDRE)); LPUART1_DATA = c; } break; 
        // case HARDWARE_UART2: { while(!(LPUART2_STAT & LPUART_STAT_TDRE)); LPUART2_DATA = c; } break; 
        case HARDWARE_UART3: Serial1.print((char)c); break; 
        // case HARDWARE_UART4: { while(!(LPUART4_STAT & LPUART_STAT_TDRE)); LPUART4_DATA = c; } break; 
        // case HARDWARE_UART5: { while(!(LPUART5_STAT & LPUART_STAT_TDRE)); LPUART5_DATA = c; } break; 
    }
}
///////////////////////////////////////////////////////////////////////////////////////////////////
// Serial UART ////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// GPIO ///////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
void ADC_Init(void){
    adc_init();
    for(uint8_t ch = 0; ch < 4; ++ch){
        uint32_t gpio = 26u + ch;
        if(rp2040_pin_valid(gpio)) adc_gpio_init(gpio); 
    }
    adc_select_input(0);
}

void GPIO_Init(uint32_t pin, uint32_t mode){
    if(!rp2040_pin_valid(pin)) return;

    gpio_init(pin);
    gpio_set_pulls(pin, false, false);

    switch(static_cast<GPIO_MODE>(mode)){
        case GPIO_INPUT: gpio_set_dir(pin, GPIO_IN); break;
        case GPIO_OUTPUT: gpio_set_dir(pin, GPIO_OUT); gpio_put(pin, false); break;
        case GPIO_INPUT_PULL_UP: gpio_set_dir(pin, GPIO_IN); gpio_pull_up(pin); break;
        case GPIO_INPUT_PULL_DOWN: gpio_set_dir(pin, GPIO_IN); gpio_pull_down(pin); break;
        case GPIO_ANALOG:
            gpio_set_dir(pin, GPIO_IN); gpio_set_input_enabled(pin, false); 
            if(pin >= 26u && pin <= 29u){ adc_gpio_init(pin); } break;
        default: break;
    }
}

uint32_t GPIO_ReadDigital(uint32_t pin){
    if(!rp2040_pin_valid(pin)) return 0u;
    return gpio_get(pin) ? 1u : 0u;
}

void GPIO_Write(uint32_t pin, uint32_t val){
    if(!rp2040_pin_valid(pin)) return;
    gpio_put(pin, val != 0.0f);
}

uint16_t GPIO_ReadAnalog(uint32_t pin){
    if(!rp2040_pin_valid(pin)) return 0u;
    int8_t ch = rp2040_gpio_to_adc_ch(pin);
    if(ch < 0) return 0u;
    adc_select_input(static_cast<uint8_t>(ch));
    return adc_read(); 
}

void GPIO_WritePWM(uint32_t pin, uint16_t duty){
    if(!rp2040_pin_valid(pin)) return;
    if(duty > 255u) duty = 255u;
    unsigned int slice = pwm_gpio_to_slice_num(pin);
    unsigned int chan  = pwm_gpio_to_channel(pin);
    gpio_set_function(pin, GPIO_FUNC_PWM);
    pwm_set_wrap(slice, RP2040_PWM_WRAP);
    uint16_t level = (duty == 0u) ? 0u : static_cast<uint16_t>((static_cast<uint32_t>(duty) * (RP2040_PWM_WRAP + 1u)) / 255u);
    pwm_set_chan_level(slice, chan, level);
    pwm_set_enabled(slice, true);
}

///////////////////////////////////////////////////////////////////////////////////////////////////
// GPIO ///////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////





#endif 