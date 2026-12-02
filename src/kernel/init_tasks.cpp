/* 
init_tasks.cpp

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

#include "init_tasks.h"

void cpu_monitor_task(void){
    while(1){
        uint64_t cycles_snapshot[MAX_TASKS] ={0};
        uint64_t total = 0;
        double local_usage = 0.0;
        int active_count = 0;

        DISABLE_IRQ;
        active_count = task_count;
        for(int i = 0; i < active_count; i++){
            cycles_snapshot[i] = Tasks[i].cpu_cycles;
            Tasks[i].cpu_cycles = 0; 
            total += cycles_snapshot[i];
        }
        ENABLE_IRQ;

        if(total > 0){
            for(int i = 0; i < active_count; i++){
                double pct = ((double)cycles_snapshot[i] / (double)total) * 100.0;
                Tasks[i].cpu_usage_perc = pct;
                if(Tasks[i].task_id != 0){ local_usage += pct; }
            }
        }

        cpu_usage = local_usage;
        
        char msg[32];
        float cpu = local_usage; 
        int whole = (int)cpu;
        int frac  = (int)((cpu - whole) * 100);
        snprintf(msg, sizeof(msg), "CPU Load: %d.%02d%%", whole, frac); 
        os_SEND_EVENT(msg, os_get_task_id()); 

        os_delay(1000); //update once a second 
    }
}

void CheckHighWater(tcb_t &t){
    DISABLE_IRQ; 
    uint32_t stack_size_words = t.stack_size; 
    uint32_t total_bytes = stack_size_words * sizeof(uint32_t);
    uint32_t unused_words = 0;

    while(unused_words < stack_size_words && t.stack[unused_words] == STACK_FILL_PATTERN){ unused_words++; }

    uint32_t free_bytes = unused_words * sizeof(uint32_t);
    uint32_t highwater_used_bytes = total_bytes - free_bytes;
    uint32_t highwater_percent = (highwater_used_bytes * 100) / total_bytes; 
    uintptr_t stack_top = (uintptr_t)t.stack + total_bytes;
    uintptr_t current_sp = (uintptr_t)t.sp;
    uint32_t current_used_bytes = 0;

    if(current_sp >= (uintptr_t)t.stack && current_sp <= stack_top){
        current_used_bytes = (uint32_t)(stack_top - current_sp);
    }else{ 
        current_used_bytes = total_bytes; //Stack Overflow already occurred!
    }

    t.used_stack = current_used_bytes; 
    if(highwater_used_bytes > t.highwater && highwater_percent > 1){ 
        char msg_buffer[32];
        t.highwater = highwater_used_bytes; 
        snprintf(msg_buffer, sizeof(msg_buffer), "New HighWater: %u%%", (unsigned int)highwater_percent);
        os_SEND_EVENT(msg_buffer, t.task_id); 
    }

    if(highwater_percent >= 92 || current_sp < (uintptr_t)t.stack){
        os_SEND_EVENT("Stack Overflow!", t.task_id); 
        os_kill_task(t.task_id); 
    }
    ENABLE_IRQ; 
}

void HighWaterTask(void){ 
  while(1){ 
    for(int i=0; i<task_count; i++){ 
      CheckHighWater(Tasks[i]); 
    } 
    os_delay(1); 
  } 
}

void idle_task(void){
    while(1){ 
      #ifdef LOW_POWER_MODE
        asm volatile("wfi"); 
      #endif  
    }
}


void init_sys_tasks(){  
    os_create_task(idle_task, "idle_task", 256, MAX_PRIORITY); 
    os_create_task(cpu_monitor_task, "CPU_Mon", 512, DEFAULT_TASK_PRIORITY); 
    #ifdef ENABLE_STACK_CHECKING
      os_create_task(HighWaterTask, "Tsk_HiWtr", 512, DEFAULT_TASK_PRIORITY); 
    #endif
    Start_tasks(); 
} 