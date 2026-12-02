/* 
ASR_RTOS.h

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
#include "kernel/RTOS.h"
#include "kernel/syscalls.h"
#include "kernel/OS_Functions.h"
#include "kernel/init_tasks.h"

void os_start(){
    init_usb_uart_port(KERNEL_CONSOLE_PORT, 115200); //uart for logging and soft faults
    init_hardware_uart_port(DEBUG_VERBOSE_UART_PORT, 115200); //debugging uart - exception and hard fault messages

    delay(3000); //delay for slower systems 

    printf(KERNEL_CONSOLE_PORT, "                                                    \r\n"); 
    printf(KERNEL_CONSOLE_PORT, "              $$$      -$$$$$$$$$$$$$$$$$$$$        \r\n"); 
    printf(KERNEL_CONSOLE_PORT, "             $$$$$   -$$$$-  -$$$-        -$$$      \r\n"); 
    printf(KERNEL_CONSOLE_PORT, "            $$$-$$$  $$$                    $$-     \r\n"); 
    printf(KERNEL_CONSOLE_PORT, "           $$$- -$$$  $$$$--              -$$$-     \r\n"); 
    printf(KERNEL_CONSOLE_PORT, "          $$$    -$$$  -$$$$$$$  -$$$$$$$$$$ -      \r\n"); 
    printf(KERNEL_CONSOLE_PORT, "         $$$      -$$$      -$$$$$$$    $$$         \r\n"); 
    printf(KERNEL_CONSOLE_PORT, "        $$$   -$$$$$$$         -$$$$     $$$        \r\n"); 
    printf(KERNEL_CONSOLE_PORT, "       $$$        -$$$$$$-    -$$$$$      -$$$      \r\n"); 
    printf(KERNEL_CONSOLE_PORT, "      $$$             -$$$$$$$$- -$$        $$$-    \r\n"); 
    printf(KERNEL_CONSOLE_PORT, "                                                    \r\n"); 
    printf(KERNEL_CONSOLE_PORT, "ASR RTOS v0.1.0  -  ASR_Computing  -  Noah Forkenbrock!\r\n\r\n"); 
    
    init_sys_tasks();  

    hardware_info = fill_hardware_info((*(const uint32_t *)0xE000ED00), BOARD_NAME, SoC_NAME); 
    #ifdef SD_CARD_ENABLE
        init_fs(); 
    #endif
    
    os_start_scheduler();
}