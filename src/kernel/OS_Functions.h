/* 
OS_Functions.h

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
#include "RTOS.h"
#include "dynamic_tasks.h"

void os_create_dynamic_task(const char* filename, int stack_size, int priority); 
TIME os_get_time(); 
void os_load_time_struct(TIME* user_time_ptr); 
void os_load_hardware_struct(HARDWARE* user_hdwr_ptr); 
void Start_tasks(); 
void init_sys_tasks();  
void real_time_clock(); 
void os_delay(long long ms); 
int os_get_task_id(); 
int os_get_task_id(const tcb_t& task); 
long long os_get_sys_tick(); 
void os_SEND_EVENT(const char* str, int id = -1); 
void DEBUG_BREAKPOINT(uint32_t *stack); //used by debug probes

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// Memory /////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////////////
void os_change_task_priority(int new_priority);
int os_get_task_state(int pid);
void os_suspend_task(int pid);
void os_ready_task(int pid);
int os_get_task_priority(int pid);
void* os_malloc(long mall_size);
void os_free(void* ptr_to_free);
void os_free_task_heap(int pid);
bool os_scheduler_started();

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// File System Functions //////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////////////
void init_fs();
void fs_create_directory(const char* path);
void fs_create_file(const char* path); 
int fs_get_valid_index(uint32_t ID); 
int fs_open_file(const char* path, uint8_t mode); 
int fs_read_file(int ID);
void fs_read_buf_file(int ID, char* buf, int size);
void fs_write_file(const char *buffer, int size, int ID);
void fs_close_file(int ID);
void fs_remove_directory(const char* path);
void fs_remove_file(const char* path);
int fs_available(int ID);
int fs_is_directory(int ID);
int fs_file_size(int ID);
int fs_open_next_file(int ID);
const char* fs_file_name(int ID);
void fs_rewind_directory(int ID);
void fs_file_seek(int ID, int pos);















