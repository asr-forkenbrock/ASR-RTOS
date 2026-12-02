/* 
syscall.h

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


========================================================== SVC TABLE =========================================================

= DEBUGGING ===========================================================================================================
      0  - (RESERVED)
= TASK & PROCESS ======================================================================================================
      1  - task create / exec ----------------------------------- void(const char* str, int stackSize)
      2  - task destroy ----------------------------------------- void(int ID)
      3  - task sleep ------------------------------------------- void(int num)
      4  - task get state --------------------------------------- int(int ID)
      5  - task get name ---------------------------------------- const char*(int ID)
      6  - task get ID ------------------------------------------ int()
      7  - task yield ------------------------------------------- void()
      8  - task suspend ----------------------------------------- void(int ID)
      9  - task resume / ready ---------------------------------- void(int ID)
      10 - task priority ---------------------------------------- void(int prio)
= SCHEDULER ===========================================================================================================
      11 - scheduler start first task --------------------------- void()
= UART ================================================================================================================
      12 - uart available --------------------------------------- int(int port)
      13 - uart read -------------------------------------------- int(int port)
      14 - uart print string ------------------------------------ void(const char* str, int port)
      15 - uart print number ------------------------------------ void(int num, int port)
      16 - uart print character --------------------------------- void(char chr, int port)
      17 - uart print hexadecimal ------------------------------- void(uint32_t num, int port)
      18 - uart print binary ------------------------------------ void(uint32_t num, int port)
      19 - (RESERVED)
= MEMORY ==============================================================================================================
      20 - malloc ----------------------------------------------- void*(int size)
      21 - free ------------------------------------------------- void(void* ptr)
      22 - heap information ------------------------------------- void(HEAP* out)
      23 - task stack information ------------------------------- void(STACK* out)
      24 - task information ------------------------------------- void(TASK_INFO* out)
      25 - memory statistics ------------------------------------ void(MEM_STAT* out)
      26 - memory share / Queues (UNIMPLEMENTED) ---------------- void()
      27 - (RESERVED)
      28 - (RESERVED)
      29 - (RESERVED)
= FILE SYSTEM =========================================================================================================
      30 - create directory ------------------------------------- void(const char* dir)
      31 - create file ------------------------------------------ void(const char* filename)
      32 - open file -------------------------------------------- int(const char* filename, int mode)
      33 - read file -------------------------------------------- int(int id)
      34 - write file ------------------------------------------- void(const char* buf, int size, int id)
      35 - close file ------------------------------------------- void(int id)
      36 - remove directory ------------------------------------- void(const char* dir)
      37 - remove file ------------------------------------------ void(const char* filename)
      38 - is directory ----------------------------------------- int(int id)
      39 - file size -------------------------------------------- int(int id)
      40 - seek ------------------------------------------------- void(int id, int pos)
      41 - open_next_file --------------------------------------- int(int id)
      42 - file_name -------------------------------------------- const char*(int id)
      43 - rewind directory ------------------------------------- void(int id)
      44 - set file attributes (UNIMPLEMENTED) ------------------ void()
      45 - modify date and time (UNIMPLEMENTED) ----------------- void()
      46 - (RESERVED)
      47 - (RESERVED)
      48 - (RESERVED)
      49 - (RESERVED)
= GPIO ================================================================================================================
      50 - GPIO_Init -------------------------------------------- void(int pin, int mode)
      51 - GPIO_ReadDigital ------------------------------------- int(int pin)
      52 - GPIO_Write ------------------------------------------- void(int pin, int val)
      53 - GPIO_ReadAnalog (returns uint16_t in R0) ------------- uint16_t(int pin)
      54 - GPIO_WritePWM ---------------------------------------- void(int pin, int val)
= HARDWARE ============================================================================================================
      55 - controller_reset ------------------------------------- void()
      56 - hardware information --------------------------------- void(HARDWARE* out)
      57 - get_sys_ticks ---------------------------------------- int()
      58 - get_sys_time ----------------------------------------- void(TIME* out)
      59 - (RESERVED)
      60 - (RESERVED)
= SYNC / IPC ==========================================================================================================
      61 - Create Mutex ----------------------------------------- uint32_t()
      62 - Lock Mutex ------------------------------------------- void(int mutex_num)
      63 - Unlock Mutex ----------------------------------------- void(int mutex_num)
      64 - Free Mutex ------------------------------------------- void(int mutex_num)
      65 - Create Semaphore ------------------------------------- uint32_t(SemaphoreTypes type)
      66 - Give Semaphore --------------------------------------- void(uint32_t sem_id)
      67 - Take Semaphore --------------------------------------- uint32_t(uint32_t sem_id, uint32_t timeout)
      68 - Release Semaphore ------------------------------------ void(uint32_t sem_id)
      69 - Create Event Group ----------------------------------- uint32_t()
      70 - Set Bits Event Group --------------------------------- void(uint32_t eg_id, uint32_t bits)
      71 - Wait Bits Event Group (clear_on_exit = true) --------- uint32_t(uint32_t eg_id, uint32_t bits, bool wait_all, uint32_t timeout)
      72 - Release Event Group ---------------------------------- void(uint32_t eg_id)
      73 - create_task ------------------------------------------ void(void (*entry)(void), const char *name, int stack_size, int prio)
=======================================================================================================================
*/


#pragma once
#include "../../Config.h"
#include "RTOS.h"
#include "OS_Functions.h"

void CheckHighWater(tcb_t &t); 


extern "C" void SVC_Dispatch(uint32_t *stack){
    uint32_t r0   = stack[0];
    uint32_t r1   = stack[1];
    uint32_t r2   = stack[2];
    uint32_t r3   = stack[3];
    uint32_t r12  = stack[4];
    uint32_t lr   = stack[5];
    uint32_t pc   = stack[6];
    uint32_t xpsr = stack[7]; 
    uint16_t svc_instruction = *((uint16_t *)pc - 1);
    uint8_t svc_number = (svc_instruction) & 0xFF;

    #ifdef DEBUG_SVC
    if(svc_number != 12){
      printf(KERNEL_CONSOLE_PORT, "SVC #%u\n\r", svc_number);
      printf(KERNEL_CONSOLE_PORT, "R0  = 0x%08lX\n\r", r0);
      printf(KERNEL_CONSOLE_PORT, "R1  = 0x%08lX\n\r", r1);
      printf(KERNEL_CONSOLE_PORT, "R2  = 0x%08lX\n\r", r2);
      printf(KERNEL_CONSOLE_PORT, "R3  = 0x%08lX\n\r", r3);
      printf(KERNEL_CONSOLE_PORT, "R12 = 0x%08lX\n\r", r12);
      printf(KERNEL_CONSOLE_PORT, "LR  = 0x%08lX\n\r", lr);
      printf(KERNEL_CONSOLE_PORT, "PC  = 0x%08lX\n\r", pc);
    }
    #endif

    switch(svc_number){ 
//TASK / PROCESS
      case 1:  os_create_dynamic_task((const char*)r0, r1, DEFAULT_TASK_PRIORITY); break; 
      case 2:  os_kill_task(r0); break; 
      case 3:  os_delay(r0); break; 
      case 4:  stack[0] = os_get_task_state(r0); break; 
      case 5:  { tcb_t* task = find_task_by_pid(r0); stack[0] = (task != nullptr && task->name != nullptr) ? (uint32_t)task->name : 0; break; }
      case 6:  stack[0] = current_task->task_id; break; 
      case 7:  os_yield(); break; 
      case 8:  os_suspend_task(r0); break; 
      case 9:  os_ready_task(r0); break; 
      case 10: os_change_task_priority(r0); break; 
//SCHEDULER
      case 11: if(started_scheduler == 0){ started_scheduler++; KICKOFF_SCHEDULER; Start_First_Task(); } break; 
//UART
      case 12: stack[0] = uart_available(r0); break; 
      case 13: stack[0] = uart_read(r0); break; 
      case 14: printf(r1, "%s", (const char*)r0); break;
      case 15: printf(r1, "%d", (int)r0); break; 
      case 16: printf(r1, "%c", (char)r0); break; 
      case 17: printf(r1, "%x", r0); break;  
      case 18: printf(r1, "%b", r0); break; 
      case 19: break; 
//MEMORY
      case 20: stack[0] = (uint32_t)os_malloc(r0); break; 
      case 21: os_free((void*)stack[0]); break; 
      case 22: { 
          HEAP *user_h_ptr = (HEAP *)stack[0]; 
          if(user_h_ptr != NULL){ *user_h_ptr = { (int)get_heap_size_sram(), (int)get_heap_used_sram() }; } 
          break;
      }
      case 23: { 
            CheckHighWater(Tasks[current_index]); 
            STACK *user_s_ptr = (STACK *)stack[0];
            if(user_s_ptr != NULL){ *user_s_ptr = {(int)current_task->stack_size*4, (int)current_task->used_stack, (int)current_task->sp}; } 
            break; 
      }
      case 24: { 
            TASK_INFO *user_t_ptr = (TASK_INFO *)stack[0];
            if(user_t_ptr != NULL){ *user_t_ptr = current_task->task_info; } 
            break; 
      }
      case 25: { 
           MEM_STAT *user_m_ptr = (MEM_STAT *)stack[0];
           if(user_m_ptr != NULL){ *user_m_ptr = {
            get_total_sram(),
            get_used_sram(), 
            get_heap_size_sram(),
            get_heap_used_sram(), 
            get_code_used_sram(), 
            get_static_used_sram(), 
            get_static_dma_used_sram()
           }; } 
           break; 
      }
      case 26: break; 
      case 27: break; 
      case 28: break; 
      case 29: break; 
//FILE SYSTEM
      case 30: fs_create_directory((const char*)r0); break; 
      case 31: fs_create_file((const char*)r0); break; 
      case 32: stack[0] = fs_open_file((const char*)r0, r1); break; 
      case 33: stack[0] = fs_read_file(r0); break; 
      case 34: fs_write_file((const char*)r0, r1, r2); break; 
      case 35: fs_close_file(r0); break; 
      case 36: fs_remove_directory((const char*)r0); break; 
      case 37: fs_remove_file((const char*)r0); break; 
      case 38: stack[0] = fs_is_directory(r0); break; 
      case 39: stack[0] = fs_file_size(r0); break; 
      case 40: fs_file_seek(r0, r1); break; 
      case 41: stack[0] = fs_open_next_file(r0); break;  
      case 42: stack[0] = (int)fs_file_name(r0); break; 
      case 43: fs_rewind_directory(r0); break; 
      case 44: break; 
      case 45: break; 
      case 46: break; 
      case 47: break; 
      case 48: break; 
      case 49: break; 
//GPIO
      case 50: GPIO_Init(r0, r1); break; 
      case 51: stack[0] = GPIO_ReadDigital(r0); break; 
      case 52: GPIO_Write(r0, r1); break; 
      case 53: { uint16_t val = GPIO_ReadAnalog(r0); memcpy(&stack[0], &val, sizeof(uint16_t)); break; }
      case 54: GPIO_WritePWM(r0, r1); break; 
//HARDWARE
      case 55: controller_reset(); break; 
      case 56: os_load_hardware_struct((HARDWARE *)stack[0]); break;
      case 57: stack[0] = (int)time_ms; break; 
      case 58: os_load_time_struct((TIME *)stack[0]); break;
      case 59: break; 
      case 60: break; 
//SYNC - IPC
      case 61: stack[0] = (uint32_t)os_create_mutex(); break; 
      case 62: os_lock_mutex(r0); break; 
      case 63: os_unlock_mutex(r0); break; 
      case 64: os_free_mutex(r0); break; 
      case 65: stack[0] = (uint32_t)Create_Semaphore((SemaphoreTypes)r0); break; 
      case 66: Give_Semaphore(r0); break; 
      case 67: stack[0] = (uint32_t)Take_Semaphore(r0, r1); break; 
      case 68: Release_Semaphore(r0); break; 
      case 69: stack[0] = (uint32_t)Create_EventGroup(); break; 
      case 70: SetBits_EventGroup(r0, r1); break; 
      case 71: stack[0] = (uint32_t)WaitBits_EventGroup(r0, r1, true, (bool)r2, r3); break; 
      case 72: Release_EventGroup(r0); break; 
      case 73: os_create_task((void (*)(void))r0, (const char*)(r1), (int)r2, (int)r3); break; 

      case 255: printf(USB_UART1, "Quick Debug:   PC:0x%x  XPSR:0x%x  LR:0x%x  R0:0x%x  R1:0x%x  R2:0x%x  R3:0x%x  R12:0x%x\r\n", pc, xpsr, lr, r0, r1, r2, r3, r12); 
    }
}

