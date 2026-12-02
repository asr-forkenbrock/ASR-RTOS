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

#include "../../Config.h"
#include "../drivers/Serial.h"

long long os_get_sys_tick(); 

#define SCB_CFSR  (*(volatile uint32_t *)0xE000ED28) 
#define SCB_HFSR  (*(volatile uint32_t *)0xE000ED2C) 
#define SCB_MMFAR (*(volatile uint32_t *)0xE000ED34) 
#define SCB_BFAR  (*(volatile uint32_t *)0xE000ED38) 

void Exception_Output(const char* exception_name, uint32_t *hardfault_args);
extern "C" void UsageFault_Handler_C(uint32_t *hardfault_args);
extern "C" void MMUFault_Handler_C(uint32_t *hardfault_args);
extern "C" void HardwareFault_Handler_C(uint32_t *hardfault_args);
extern "C" void BusFault_Handler_C(uint32_t *hardfault_args);

