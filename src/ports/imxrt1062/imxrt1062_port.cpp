/* 
imxrt1062_port.cpp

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

#include "imxrt1062_port.h"

///////////////////////////////////////////////////////////////////////////////////////////////////
// Scheduling /////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
__attribute__((naked)) void Start_First_Task(void){
    __asm volatile (
        ".syntax unified \n"
        "ldr    r3, =current_task \n"
        "ldr    r2, [r3] \n"
        "ldr    r0, [r2] \n"
        "ldmia  r0!, {r4-r11, lr} \n"
        "msr    psp, r0 \n"
        "isb \n"
        "movs   r0, #2 \n"
        "msr    control, r0 \n"
        "isb \n"
        "bx     lr \n"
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
        "isb                                \n"
        "ldr    r3, =current_task           \n"
        "ldr    r2, [r3]                    \n"
        "cbz    r2, 1f                      \n"
        "tst    lr, #0x10                   \n"   
        "it     eq                          \n"
        "vstmdbeq r0!, {s16-s31}            \n" 
        "stmdb  r0!, {r4-r11, lr}           \n" 
        "str    r0, [r2]                    \n"
        "1:                                 \n"
        "push   {r3, lr}                    \n"
        "bl     scheduler_select_next       \n"
        "pop    {r3, lr}                    \n"
        "ldr    r2, [r3]                    \n"
        "ldr    r0, [r2]                    \n"
        "ldmia  r0!, {r4-r11, lr}           \n" 
        "tst    lr, #0x10                   \n"
        "it     eq                          \n"
        "vldmiaeq r0!, {s16-s31}            \n"
        "msr    psp, r0                     \n"
        "isb                                \n"
        "bx     lr                          \n" 
    );
}
///////////////////////////////////////////////////////////////////////////////////////////////////
// Context Switch /////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// SVC ////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
extern "C" __attribute__((naked)) void SVC_Handler(void){
    asm volatile(
        "tst lr, #4 \n"
        "ite eq \n"
        "mrseq r0, msp \n"
        "mrsne r0, psp \n"
        "b SVC_Dispatch \n"
    );
}
///////////////////////////////////////////////////////////////////////////////////////////////////
// SVC ////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// Dynamic Execution //////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
void ClearCache(uint8_t* program_memory, size_t program_bin_len){ 
    uint32_t location = (uint32_t)program_memory & 0xFFFFFFE0;
    uint32_t end_addr = (uint32_t)program_memory + program_bin_len; 
    do { SCB_CACHE_DCCMVAC = location; location += 32; } while (location < end_addr); //Clear DCache
    asm volatile("dsb"); asm volatile("isb");
    SCB_CACHE_ICIALLU = 0UL; //Clear ICache
    asm volatile("dsb"); asm volatile("isb");
    #ifdef EXEC_BIN_DEBUG
      os_SEND_EVENT("CPU cache cleared!",999); 
    #endif
}

void make_program_memory_executable(uint8_t* program_memory, size_t program_bin_len){ 
    ClearCache(program_memory, program_bin_len); 
    SCB_MPU_RBAR = 0x20200000 | SCB_MPU_RBAR_REGION(6) | SCB_MPU_RBAR_VALID;
    SCB_MPU_RASR = SCB_MPU_RASR_TEX(1) | SCB_MPU_RASR_C | SCB_MPU_RASR_B | SCB_MPU_RASR_AP(3) | SCB_MPU_RASR_SIZE(18) | SCB_MPU_RASR_ENABLE;
    asm volatile("dsb"); asm volatile("isb");
    #ifdef EXEC_BIN_DEBUG
      os_SEND_EVENT("Program memory marked executable!",999); 
    #endif
}

uint32_t *setup_stack(uint32_t entry, uint32_t task_exit, uint32_t *sp){
        sp = (uint32_t *)((uintptr_t)sp & ~0x7UL);
        *(--sp) = 0x01000000; //xPSR Thumb bit must be set
        *(--sp) = (uint32_t)entry; //PC
        *(--sp) = (uint32_t)task_exit; //LR
        *(--sp) = 0; //R12
        *(--sp) = 0; //R3
        *(--sp) = 0; //R2
        *(--sp) = 0; //R1
        *(--sp) = 0; //R0 
        *(--sp) = 0xFFFFFFFD;
        for(int i=0; i<8; i++){ *(--sp) = 0; }//R11-R4
        return sp; 
}
///////////////////////////////////////////////////////////////////////////////////////////////////
// Dynamic Execution //////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////////////////
// Fault Handling /////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
extern "C" __attribute__((naked)) void UsageFault_Handler(void){
    asm volatile(
        "tst lr, #4          \n" //Check bit 2 of Link Register (0 = MSP, 1 = PSP)
        "ite eq              \n"
        "mrseq r0, msp       \n" 
        "mrsne r0, psp       \n"  
        "b UsageFault_Handler_C \n"
    );
}

extern "C" __attribute__((naked)) void MMUFault_Handler(void){
    asm volatile(
        "tst lr, #4          \n" 
        "ite eq              \n"
        "mrseq r0, msp       \n" 
        "mrsne r0, psp       \n" 
        "b MMUFault_Handler_C \n"
    );
}

extern "C" __attribute__((naked)) void HardwareFault_Handler(void){
    asm volatile(
        "tst lr, #4          \n" 
        "ite eq              \n"
        "mrseq r0, msp       \n" 
        "mrsne r0, psp       \n" 
        "b HardwareFault_Handler_C \n"
    );
}

extern "C" __attribute__((naked)) void BusFault_Handler(void){
    asm volatile(
        "tst lr, #4          \n" 
        "ite eq              \n"
        "mrseq r0, msp       \n" 
        "mrsne r0, psp       \n" 
        "b BusFault_Handler_C \n"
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
    _VectorsRam[3] = HardwareFault_Handler; 
    _VectorsRam[4] = MMUFault_Handler; 
    _VectorsRam[5] = BusFault_Handler; 
    _VectorsRam[6] = UsageFault_Handler; 
    _VectorsRam[11] = SVC_Handler; 
    _VectorsRam[14] = myPendSV;
    _VectorsRam[15] = mySysTick; 

    volatile uint32_t *shcsr = (volatile uint32_t *)0xE000ED24;
    *shcsr |= (1 << 16) | (1 << 17) | (1 << 18); //MemManage, BusFault, UsageFault Enable
}
///////////////////////////////////////////////////////////////////////////////////////////////////
// System /////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////



///////////////////////////////////////////////////////////////////////////////////////////////////
// Hardware Info //////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
uint32_t get_flash_total(){
    return 0;//Update will contain flash sizing for imxrt10xx chips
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
        case USB_UART1: return SerialUSB1.flush(); break; //if these fail to compile - arduino is not set to Triple or double serial
        case USB_UART2: return SerialUSB2.flush(); break; //if these fail to compile - arduino is not set to Triple or double serial
        case HARDWARE_UART1: while(!(LPUART6_STAT & LPUART_STAT_TC)); break;
        case HARDWARE_UART2: while(!(LPUART4_STAT & LPUART_STAT_TC)); break;
        case HARDWARE_UART3: while(!(LPUART2_STAT & LPUART_STAT_TC)); break;
        case HARDWARE_UART4: while(!(LPUART3_STAT & LPUART_STAT_TC)); break;
        case HARDWARE_UART5: while(!(LPUART8_STAT & LPUART_STAT_TC)); break;
        case HARDWARE_UART6: while(!(LPUART1_STAT & LPUART_STAT_TC)); break;
    }
}


int uart_available(int port){
    switch(port){
        case USB_UART0: return Serial.available(); 
        case USB_UART1: return SerialUSB1.available(); //if these fail to compile - arduino is not set to Triple or double serial
        case USB_UART2: return SerialUSB2.available(); //if these fail to compile - arduino is not set to Triple or double serial
    }
    return -1; 
}


int uart_read(int port){
    switch(port){
        case USB_UART0: return Serial.read(); 
        case USB_UART1: return SerialUSB1.read(); //if these fail to compile - arduino is not set to Triple or double serial
        case USB_UART2: return SerialUSB2.read(); //if these fail to compile - arduino is not set to Triple or double serial
    }
    return -1; 
}


void init_usb_uart_port(int port, int baud){
    switch(port){
        case USB_UART0: Serial.begin(baud); break;
        case USB_UART1: SerialUSB1.begin(baud); break; //if these fail to compile - arduino is not set to Triple or double serial
        case USB_UART2: SerialUSB2.begin(baud); break; //if these fail to compile - arduino is not set to Triple or double serial
    }
}

void lpuart_isr(hardware_uart_t *META){
    IMXRT_LPUART_t *port = META->port;
    while(port->STAT & LPUART_STAT_RDRF){
        uint8_t c = (uint8_t)port->DATA; //reading DATA clears RDRF
        uint16_t next = (META->head + 1) & (META->RX_SIZE - 1);
        if(next != META->tail){ META->buf[META->head] = c; META->head = next; }
    }
    uint32_t err = port->STAT & (LPUART_STAT_OR | LPUART_STAT_FE | LPUART_STAT_NF | LPUART_STAT_PF);
    if(err) port->STAT = err; 
}

void lpuart_putc(hardware_uart_t *META, uint8_t c){
    while(!(META->port->STAT & LPUART_STAT_TDRE)){
        ;;
    }
    META->port->DATA = c;
}

uint8_t get_next_rx_char_uart(hardware_uart_t* META){
    if(META->head == META->tail) return -1;
    uint8_t c = META->buf[META->tail];
    META->tail = (META->tail + 1) & (META->RX_SIZE - 1);
    return c;
}

void lpuart6_isr(void){ lpuart_isr(&HARDWARE_UART1_META); }
void lpuart4_isr(void){ lpuart_isr(&HARDWARE_UART2_META); }
void lpuart2_isr(void){ lpuart_isr(&HARDWARE_UART3_META); }
void lpuart3_isr(void){ lpuart_isr(&HARDWARE_UART4_META); }
void lpuart8_isr(void){ lpuart_isr(&HARDWARE_UART5_META); }
void lpuart1_isr(void){ lpuart_isr(&HARDWARE_UART6_META); }

uint32_t lpuart_baud_reg(uint32_t baud){
    if(baud == 0) baud = 115200;

    const float base = (float)LPUART_CLOCK_HZ / (float)baud;
    float best_err = 1e20f;
    int best_div = 1;
    int best_osr = 4;

    for(int osr=4; osr <= 32; osr++){
        float div  = base / (float)osr;
        int divint = (int)(div + 0.5f);
        if(divint < 1) divint = 1;
        if(divint > 8191) divint = 8191;

        float err = ((float)divint - div) / div;
        if (err < 0.0f) err = -err;

        if(err <= best_err){ 
            best_err = err;
            best_div = divint;
            best_osr = osr;
        }
    }

    return LPUART_BAUD_OSR(best_osr - 1) | LPUART_BAUD_SBR(best_div) | (best_osr <= 8 ? LPUART_BAUD_BOTHEDGE : 0); // required for OSR 4..8
}


void init_hardware_uart_port(int port, int baud){ 
    switch(port){
        case HARDWARE_UART1: { //lpuart6
            HARDWARE_UART1_META.baud = baud; 
            HARDWARE_UART1_META.port = &IMXRT_LPUART6; 
            CCM_CCGR3 |= CCM_CCGR3_LPUART6(CCM_CCGR_ON);
            IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B0_02 = 2;     // pin 1 TX -> LPUART6_TX
            IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B0_03 = 2;     // pin 0 RX -> LPUART6_TX
            IOMUXC_LPUART6_RX_SELECT_INPUT = 1;
            IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B0_03 = IOMUXC_PAD_DSE(7) | IOMUXC_PAD_PKE | IOMUXC_PAD_PUE | IOMUXC_PAD_PUS(3) | IOMUXC_PAD_HYS;

            LPUART6_CTRL = 0;
            LPUART6_BAUD = lpuart_baud_reg(baud); 
            LPUART6_CTRL = LPUART_CTRL_TE | LPUART_CTRL_RE | LPUART_CTRL_RIE;

            _VectorsRam[IRQ_LPUART6 + 16] = lpuart6_isr;
            NVIC_ISER0 = (1 << (IRQ_LPUART6 & 0x1F)); 
            *((volatile uint8_t *)0xE000E400 + IRQ_LPUART6) = 128;
        } break; 

        case HARDWARE_UART2: { //lpuart4
            HARDWARE_UART2_META.baud = baud; 
            HARDWARE_UART2_META.port = &IMXRT_LPUART4; 
            CCM_CCGR1 |= CCM_CCGR1_LPUART4(CCM_CCGR_ON);

            IOMUXC_SW_MUX_CTL_PAD_GPIO_B1_00 = 2;   // pin 8 TX -> LPUART4_TX
            IOMUXC_SW_MUX_CTL_PAD_GPIO_B1_01 = 2;   // pin 7 RX -> LPUART4_RX
            IOMUXC_LPUART4_RX_SELECT_INPUT = 2; 
            IOMUXC_SW_PAD_CTL_PAD_GPIO_B1_01 = IOMUXC_PAD_DSE(7) | IOMUXC_PAD_PKE | IOMUXC_PAD_PUE | IOMUXC_PAD_PUS(3) | IOMUXC_PAD_HYS;

            LPUART4_CTRL = 0;
            LPUART4_BAUD = lpuart_baud_reg(baud); 
            LPUART4_CTRL = LPUART_CTRL_TE | LPUART_CTRL_RE | LPUART_CTRL_RIE;

            _VectorsRam[IRQ_LPUART4 + 16] = lpuart4_isr;
            NVIC_ISER0 = (1 << (IRQ_LPUART4 & 0x1F)); 
            *((volatile uint8_t *)0xE000E400 + IRQ_LPUART4) = 128;
        } break; 

        case HARDWARE_UART3: { //lpuart2
            HARDWARE_UART3_META.baud = baud; 
            HARDWARE_UART3_META.port = &IMXRT_LPUART2; 
            CCM_CCGR0 |= CCM_CCGR0_LPUART2(CCM_CCGR_ON);

            IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_02 = 2;   // pin 14 TX -> LPUART2_TX
            IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_03 = 2;   // pin 15 RX -> LPUART2_RX
            IOMUXC_LPUART2_RX_SELECT_INPUT = 1; 
            IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_03 = IOMUXC_PAD_DSE(7) | IOMUXC_PAD_PKE | IOMUXC_PAD_PUE | IOMUXC_PAD_PUS(3) | IOMUXC_PAD_HYS;

            LPUART2_CTRL = 0;
            LPUART2_BAUD = lpuart_baud_reg(baud); 
            LPUART2_CTRL = LPUART_CTRL_TE | LPUART_CTRL_RE | LPUART_CTRL_RIE;

            _VectorsRam[IRQ_LPUART2 + 16] = lpuart2_isr;
            NVIC_ISER0 = (1 << (IRQ_LPUART2 & 0x1F)); 
            *((volatile uint8_t *)0xE000E400 + IRQ_LPUART2) = 128;
        } break; 

        case HARDWARE_UART4: { //lpuart3 
            HARDWARE_UART4_META.baud = baud; 
            HARDWARE_UART4_META.port = &IMXRT_LPUART3; 
            CCM_CCGR0 |= CCM_CCGR0_LPUART3(CCM_CCGR_ON);

            IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_06 = 2;   // pin 20 TX -> LPUART8_TX
            IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_07 = 2;   // pin 21 RX -> LPUART8_RX
            
            IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_07	= IOMUXC_PAD_DSE(7) | IOMUXC_PAD_PKE | IOMUXC_PAD_PUE | IOMUXC_PAD_PUS(3) | IOMUXC_PAD_HYS;

            LPUART3_CTRL = 0;
            LPUART3_BAUD = lpuart_baud_reg(baud); 
            LPUART3_CTRL = LPUART_CTRL_TE | LPUART_CTRL_RE | LPUART_CTRL_RIE;

            _VectorsRam[IRQ_LPUART3 + 16] = lpuart3_isr;
            NVIC_ISER0 = (1 << (IRQ_LPUART3 & 0x1F)); 
            *((volatile uint8_t *)0xE000E400 + IRQ_LPUART3) = 128;
        } break; 

        case HARDWARE_UART5: { //lpuart8 
            HARDWARE_UART5_META.baud = baud; 
            HARDWARE_UART5_META.port = &IMXRT_LPUART8; 
            CCM_CCGR6 |= CCM_CCGR6_LPUART8(CCM_CCGR_ON);

            IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_10 = 2;   // pin 20 TX -> LPUART8_TX
            IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B1_11 = 2;   // pin 21 RX -> LPUART8_RX
            IOMUXC_LPUART8_RX_SELECT_INPUT = 1; 
            IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B1_11 = IOMUXC_PAD_DSE(7) | IOMUXC_PAD_PKE | IOMUXC_PAD_PUE | IOMUXC_PAD_PUS(3) | IOMUXC_PAD_HYS;

            LPUART8_CTRL = 0;
            LPUART8_BAUD = lpuart_baud_reg(baud); 
            LPUART8_CTRL = LPUART_CTRL_TE | LPUART_CTRL_RE | LPUART_CTRL_RIE;

            _VectorsRam[IRQ_LPUART8 + 16] = lpuart8_isr;
            NVIC_ISER0 = (1 << (IRQ_LPUART8 & 0x1F)); 
            *((volatile uint8_t *)0xE000E400 + IRQ_LPUART8) = 128;
        } break; 

        case HARDWARE_UART6: { //lpuart1 
            HARDWARE_UART6_META.baud = baud; 
            HARDWARE_UART6_META.port = &IMXRT_LPUART1; 
            CCM_CCGR5 |= CCM_CCGR5_LPUART1(CCM_CCGR_ON);

            IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B0_12 = 2;   // pin 20 TX -> LPUART8_TX
            IOMUXC_SW_MUX_CTL_PAD_GPIO_AD_B0_13 = 2;   // pin 21 RX -> LPUART8_RX
            //IOMUXC_LPUART1_RX_SELECT_INPUT = 1;     // Compilation error: 'IOMUXC_LPUART1_RX_SELECT_INPUT' was not declared in this scope; did you mean 'IOMUXC_LPUART2_RX_SELECT_INPUT'?
            IOMUXC_SW_PAD_CTL_PAD_GPIO_AD_B0_13	= IOMUXC_PAD_DSE(7) | IOMUXC_PAD_PKE | IOMUXC_PAD_PUE | IOMUXC_PAD_PUS(3) | IOMUXC_PAD_HYS;

            LPUART1_CTRL = 0;
            LPUART1_BAUD = lpuart_baud_reg(baud); 
            LPUART1_CTRL = LPUART_CTRL_TE | LPUART_CTRL_RE | LPUART_CTRL_RIE;

            _VectorsRam[IRQ_LPUART1 + 16] = lpuart1_isr;
            NVIC_ISER0 = (1 << (IRQ_LPUART1 & 0x1F)); 
            *((volatile uint8_t *)0xE000E400 + IRQ_LPUART1) = 128;
        } break; 
    }
}

int uart_write_port(const char *buffer, uint32_t size, int port){
    int counter = 0; 
    switch(port){
        case USB_UART0: return usb_serial_write(buffer, size); break; 
        case USB_UART1: return usb_serial2_write(buffer, size); break; //if these fail to compile - arduino is not set to Triple or double serial
        case USB_UART2: return usb_serial3_write(buffer, size); break; //if these fail to compile - arduino is not set to Triple or double serial
        case HARDWARE_UART1: { for(uint32_t i=0; i<size; i++){ lpuart_putc(&HARDWARE_UART1_META, buffer[i]); counter++; } } break; 
        case HARDWARE_UART2: { for(uint32_t i=0; i<size; i++){ lpuart_putc(&HARDWARE_UART2_META, buffer[i]); counter++; } } break; 
        case HARDWARE_UART3: { for(uint32_t i=0; i<size; i++){ lpuart_putc(&HARDWARE_UART3_META, buffer[i]); counter++; } } break; 
        case HARDWARE_UART4: { for(uint32_t i=0; i<size; i++){ lpuart_putc(&HARDWARE_UART4_META, buffer[i]); counter++; } } break; 
        case HARDWARE_UART5: { for(uint32_t i=0; i<size; i++){ lpuart_putc(&HARDWARE_UART5_META, buffer[i]); counter++; } } break; 
        case HARDWARE_UART6: { for(uint32_t i=0; i<size; i++){ lpuart_putc(&HARDWARE_UART6_META, buffer[i]); counter++; } } break; 
    }
    return counter; 
}

void uart_putchar_port(uint8_t c, int port){
    switch(port){
        case USB_UART0: uart_write_port((const char *)&c, 1, port); break; 
        case USB_UART1: uart_write_port((const char *)&c, 1, port); break; 
        case USB_UART2: uart_write_port((const char *)&c, 1, port); break; 
        case HARDWARE_UART1: { lpuart_putc(&HARDWARE_UART1_META, c); } break; 
        case HARDWARE_UART2: { lpuart_putc(&HARDWARE_UART2_META, c); } break; 
        case HARDWARE_UART3: { lpuart_putc(&HARDWARE_UART3_META, c); } break; 
        case HARDWARE_UART4: { lpuart_putc(&HARDWARE_UART4_META, c); } break; 
        case HARDWARE_UART5: { lpuart_putc(&HARDWARE_UART5_META, c); } break; 
        case HARDWARE_UART6: { lpuart_putc(&HARDWARE_UART6_META, c); } break; 
    }
}

int uart_available_port(int port){
    switch(port){
        case HARDWARE_UART1: { return (HARDWARE_UART1_META.head - HARDWARE_UART1_META.tail) & (HARDWARE_UART1_META.RX_SIZE - 1); }
        case HARDWARE_UART2: { return (HARDWARE_UART2_META.head - HARDWARE_UART2_META.tail) & (HARDWARE_UART2_META.RX_SIZE - 1); }
        case HARDWARE_UART3: { return (HARDWARE_UART3_META.head - HARDWARE_UART3_META.tail) & (HARDWARE_UART3_META.RX_SIZE - 1); }
        case HARDWARE_UART4: { return (HARDWARE_UART4_META.head - HARDWARE_UART4_META.tail) & (HARDWARE_UART4_META.RX_SIZE - 1); }
        case HARDWARE_UART5: { return (HARDWARE_UART5_META.head - HARDWARE_UART5_META.tail) & (HARDWARE_UART5_META.RX_SIZE - 1); }
        case HARDWARE_UART6: { return (HARDWARE_UART6_META.head - HARDWARE_UART6_META.tail) & (HARDWARE_UART6_META.RX_SIZE - 1); }
    }
    return -1; 
}

int uart_read_port(int port){
    switch(port){
        case HARDWARE_UART1: return get_next_rx_char_uart(&HARDWARE_UART1_META);
        case HARDWARE_UART2: return get_next_rx_char_uart(&HARDWARE_UART2_META);
        case HARDWARE_UART3: return get_next_rx_char_uart(&HARDWARE_UART3_META);
        case HARDWARE_UART4: return get_next_rx_char_uart(&HARDWARE_UART4_META);
        case HARDWARE_UART5: return get_next_rx_char_uart(&HARDWARE_UART5_META);
        case HARDWARE_UART6: return get_next_rx_char_uart(&HARDWARE_UART6_META);
    }
    return -1; 
}
///////////////////////////////////////////////////////////////////////////////////////////////////
// Serial UART ////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////



///////////////////////////////////////////////////////////////////////////////////////////////////
// GPIO ///////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
void ADC_Init(void){ 
    CCM_CCGR1 |= CCM_CCGR1_ADC1(CCM_CCGR_ON) | CCM_CCGR1_ADC2(CCM_CCGR_ON); 
    uint32_t cfg = ADC_CFG_MODE(2) | ADC_CFG_ADIV(1) | ADC_CFG_ADLSMP | ADC_CFG_ADSTS(3);
    ADC1_CFG = ADC2_CFG = cfg; 
    ADC1_GC = ADC2_GC = 0;
    ADC1_GC |= ADC_GC_CAL; while (ADC1_GC & ADC_GC_CAL);
    ADC2_GC |= ADC_GC_CAL; while (ADC2_GC & ADC_GC_CAL);
}

void GPIO_PinWrite(IMXRT_GPIO_t *base, uint32_t pin, uint8_t output){
    if(output == 0U){
        base->DR &= ~(1UL << pin); //0
    }else{
        base->DR |= (1UL << pin);  //1
    }
}

void GPIO_PinInit(IMXRT_GPIO_t *base, uint32_t pin, const gpio_pin_config_t *Config){
    base->IMR &= ~(1UL << pin);

    if(Config->padCtl != nullptr){
        uint32_t pad = *(Config->padCtl) & ~(IOMUXC_PAD_PKE | IOMUXC_PAD_PUE | IOMUXC_PAD_PUS(3));
        if(Config->Mode == GPIO_INPUT_PULL_UP){
            pad |= IOMUXC_PAD_PKE | IOMUXC_PAD_PUE | IOMUXC_PAD_PUS(2); //100K Pull-Up
        }else if(Config->Mode == GPIO_INPUT_PULL_DOWN){
            pad |= IOMUXC_PAD_PKE | IOMUXC_PAD_PUE | IOMUXC_PAD_PUS(0); //100K Pull-Down
        }
        *(Config->padCtl) = pad;
    }

    if(Config->direction == 0){
        base->GDIR &= ~(1UL << pin);
    }else{
        GPIO_PinWrite(base, pin, Config->outputLogic);
        base->GDIR |= (1UL << pin);
    }
}

uint32_t GPIO_GetInstance(IMXRT_GPIO_t *base){
    for(uint32_t instance=0; instance < sizeof(s_gpioBases); instance++){
        if(s_gpioBases[instance] == base) return instance; 
    }
   return 0; 
}


uint32_t GPIO_ReadPinDigital(IMXRT_GPIO_t *base, uint32_t pin){
    return (((base->DR) >> pin) & 0x1U); 
}

uint16_t GPIO_ReadAnalog(uint32_t pin){
    uint8_t adc = teensy4_pins[pin].adc_num;
    uint8_t ch  = teensy4_pins[pin].adc_channel;
    if(adc == 1){
        ADC1_HC0 = (ch & 0x1F); while(!(ADC1_HS & 0x01));  return (uint16_t)(ADC1_R0 & 0x0FFF);
    }else if (adc == 2){
        ADC2_HC0 = (ch & 0x1F); while (!(ADC2_HS & 0x01)); return (uint16_t)(ADC2_R0 & 0x0FFF);
    }
    return 0; //Pin does not support analog
}

uint32_t GPIO_ReadDigital(uint32_t pin){
    return GPIO_ReadPinDigital(teensy4_pins[pin].port, teensy4_pins[pin].bit); 
}


void GPIO_Write(uint32_t pin, uint32_t val){
    GPIO_PinWrite(teensy4_pins[pin].port, teensy4_pins[pin].bit, val); 
}

void GPIO_WritePWM(uint32_t pin, uint16_t duty){
    if (pin >= (sizeof(teensy4_pins) / sizeof(teensy4_pins[0]))) return;
    const pin_map_t &p = teensy4_pins[pin];
    if (p.pwm_mux == 0) return;
    if (duty > 255) duty = 255; 
    *(p.mux_reg) = p.pwm_mux; 
    if (p.pwm_mod != nullptr){
        CCM_CCGR4 |= CCM_CCGR4_PWM1(CCM_CCGR_ON) | CCM_CCGR4_PWM2(CCM_CCGR_ON) |
                     CCM_CCGR4_PWM3(CCM_CCGR_ON) | CCM_CCGR4_PWM4(CCM_CCGR_ON);

        IMXRT_FLEXPWM_t *pwm = p.pwm_mod;
        uint8_t sm = p.pwm_submod;
        uint16_t mod_ticks = 37500; // ~4 kHz at 150 MHz IPG clock
        uint16_t val = (uint32_t(duty) * mod_ticks) / 255;

        pwm->MCTRL |= FLEXPWM_MCTRL_CLDOK(1 << sm);
        pwm->SM[sm].INIT = 0;
        pwm->SM[sm].VAL1 = mod_ticks;

        if (p.pwm_channel == 1){ //Channel A
            pwm->SM[sm].VAL2 = 0;
            pwm->SM[sm].VAL3 = val;
            if (duty == 0) pwm->OUTEN &= ~FLEXPWM_OUTEN_PWMA_EN(1 << sm);
            else pwm->OUTEN |=  FLEXPWM_OUTEN_PWMA_EN(1 << sm);
        } else if (p.pwm_channel == 2){ //Channel B
            pwm->SM[sm].VAL4 = 0;
            pwm->SM[sm].VAL5 = val;
            if (duty == 0) pwm->OUTEN &= ~FLEXPWM_OUTEN_PWMB_EN(1 << sm);
            else pwm->OUTEN |=  FLEXPWM_OUTEN_PWMB_EN(1 << sm);
        } else if (p.pwm_channel == 3){ //Channel X
            pwm->SM[sm].VAL0 = val;
            if (duty == 0) pwm->OUTEN &= ~FLEXPWM_OUTEN_PWMX_EN(1 << sm);
            else pwm->OUTEN |=  FLEXPWM_OUTEN_PWMX_EN(1 << sm);
        }

        pwm->MCTRL |= FLEXPWM_MCTRL_LDOK(1 << sm);
        pwm->MCTRL |= FLEXPWM_MCTRL_RUN(1 << sm);
    }else if (p.tmr_mod != nullptr){
        CCM_CCGR6 |= CCM_CCGR6_QTIMER1(CCM_CCGR_ON) | CCM_CCGR6_QTIMER2(CCM_CCGR_ON) |
                     CCM_CCGR6_QTIMER3(CCM_CCGR_ON) | CCM_CCGR6_QTIMER4(CCM_CCGR_ON);

        IMXRT_TMR_t *tmr = p.tmr_mod;
        uint8_t ch = p.tmr_channel;
        uint16_t period = 37500; //~4 kHz at 150 MHz IPG clock

        tmr->ENBL &= ~(1 << ch);
        if (duty == 0){
            tmr->CH[ch].CTRL  = 0;
            tmr->CH[ch].SCTRL = TMR_SCTRL_OEN; //Force output low
            return;
        }

        uint16_t high_ticks = (uint32_t(duty) * period) / 255;
        uint16_t low_ticks  = period - high_ticks;
        if (low_ticks == 0) low_ticks = 1;

        tmr->CH[ch].COMP1  = low_ticks;
        tmr->CH[ch].COMP2  = high_ticks;
        tmr->CH[ch].CMPLD1 = low_ticks;
        tmr->CH[ch].CMPLD2 = high_ticks;
        tmr->CH[ch].LOAD   = 0;
        tmr->CH[ch].CNTR   = 0;
        tmr->CH[ch].CSCTRL = TMR_CSCTRL_CL1(2) | TMR_CSCTRL_CL2(1);
        tmr->CH[ch].SCTRL  = TMR_SCTRL_OEN | TMR_SCTRL_OPS;
        tmr->CH[ch].CTRL   = TMR_CTRL_CM(1) | TMR_CTRL_PCS(8) | TMR_CTRL_LENGTH | TMR_CTRL_OUTMODE(4);
        tmr->ENBL |= (1 << ch);
    }
}

void GPIO_Init(uint32_t pin, uint32_t mode){
    if(teensy4_pins[pin].mux_reg != nullptr){
        *(teensy4_pins[pin].mux_reg) = 5;
    }

    gpio_pin_config_t Config;
    Config.direction   = (mode == GPIO_OUTPUT) ? 1 : 0;
    Config.outputLogic = 0;
    Config.Mode        = (GPIO_MODE)mode;
    Config.padCtl      = teensy4_pins[pin].pad_reg;

    GPIO_PinInit(teensy4_pins[pin].port, teensy4_pins[pin].bit, &Config);
}
///////////////////////////////////////////////////////////////////////////////////////////////////
// GPIO ///////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////

#endif