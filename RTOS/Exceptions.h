/* 
Exceptions.h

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
#include "Config.h"
#include "Serial.h"
long long os_get_sys_tick(); 

#define SCB_CFSR  (*(volatile uint32_t *)0xE000ED28) //Configurable Fault Status Register
#define SCB_HFSR  (*(volatile uint32_t *)0xE000ED2C)
#define SCB_MMFAR (*(volatile uint32_t *)0xE000ED34)
#define SCB_BFAR  (*(volatile uint32_t *)0xE000ED38)

void Exception_Output(const char* exception_name, uint32_t *hardfault_args){
    uint32_t stacked_r0  = hardfault_args[0];
    uint32_t stacked_r1  = hardfault_args[1];
    uint32_t stacked_r2  = hardfault_args[2];
    uint32_t stacked_r3  = hardfault_args[3];
    uint32_t stacked_r12 = hardfault_args[4];
    uint32_t stacked_lr  = hardfault_args[5]; 
    uint32_t stacked_pc  = hardfault_args[6]; 
    uint32_t stacked_psr = hardfault_args[7];
    uint32_t cfsr = SCB_CFSR;
    uint32_t hfsr = SCB_HFSR;

    printf(DEBUG_VERBOSE_UART_PORT, "$######################################################\r\n"); 
    printf(DEBUG_VERBOSE_UART_PORT, "#  %-30s                             # \r\n", exception_name); 
    if(cfsr != 0){        printf(DEBUG_VERBOSE_UART_PORT, "#-----------------------------------------------------#\r\n"); }
    if(cfsr & (1 << 7)){  printf(DEBUG_VERBOSE_UART_PORT, "#  Faulting MMFAR Address: 0x%08x                 #\r\n", SCB_MMFAR); }
    if(cfsr & (1 << 15)){ printf(DEBUG_VERBOSE_UART_PORT, "#  Faulting BFAR Address:  0x%08x                 #\r\n", SCB_BFAR); }
    if(cfsr & (1 << 16)){ printf(DEBUG_VERBOSE_UART_PORT, "#  Undefined Insruction                               #\r\n"); }
    if(cfsr & (1 << 1)){  printf(DEBUG_VERBOSE_UART_PORT, "#  Data Access Violation                              #\r\n"); }
    printf(DEBUG_VERBOSE_UART_PORT, "#######################################################\r\n"); 
    printf(DEBUG_VERBOSE_UART_PORT, "#       R0:  0x%08x         R1:  0x%08x       #\r\n", stacked_r0, stacked_r1); 
    printf(DEBUG_VERBOSE_UART_PORT, "#       R2:  0x%08x         R3:  0x%08x       #\r\n", stacked_r2, stacked_r3); 
    printf(DEBUG_VERBOSE_UART_PORT, "#       R12: 0x%08x         PSR: 0x%08x       #\r\n", stacked_r12, stacked_psr); 
    printf(DEBUG_VERBOSE_UART_PORT, "#       PC:  0x%08x         LR:  0x%08x       #\r\n", stacked_pc, stacked_lr); 
    printf(DEBUG_VERBOSE_UART_PORT, "#      CFSR: 0x%08x        HFSR: 0x%08x       #\r\n", cfsr, hfsr);
    printf(DEBUG_VERBOSE_UART_PORT, "#######################################################\r\n"); 

    #ifdef PANIC_REBOOT_ENABLE
        printf(DEBUG_VERBOSE_UART_PORT, "Rebooting Board...\r\n");
        flush_serial(DEBUG_VERBOSE_UART_PORT); 
        controller_reset(); 
    #else
        printf(DEBUG_VERBOSE_UART_PORT, "Reset Board to Exit...\r\n"); 
    #endif

    while(1) ;; //spin
}

extern "C" void UsageFault_Handler_C(uint32_t *hardfault_args){    Exception_Output("Usage Fault", hardfault_args); }
extern "C" void MMUFault_Handler_C(uint32_t *hardfault_args){      Exception_Output("Memory Managment Fault", hardfault_args); }
extern "C" void HardwareFault_Handler_C(uint32_t *hardfault_args){ Exception_Output("Hardware Fault", hardfault_args); }
extern "C" void BusFault_Handler_C(uint32_t *hardfault_args){      Exception_Output("Bus Fault", hardfault_args); }

