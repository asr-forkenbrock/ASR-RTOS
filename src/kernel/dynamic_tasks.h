/* 
dynamic_tasks.h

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
#include <stdint.h>
#include "RTOS.h"

/////////////////////////////////////////////////////////////////////////////////////////////////////////
// ELF Definitions //////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////
struct Elf32_Shdr {
    uint32_t sh_name;
    uint32_t sh_type;
    uint32_t sh_flags;
    uint32_t sh_addr;
    uint32_t sh_offset;
    uint32_t sh_size;
    uint32_t sh_link;
    uint32_t sh_info;
    uint32_t sh_addralign;
    uint32_t sh_entsize;
}; 

struct Elf32_Ehdr {
    unsigned char e_ident[16];
    uint16_t      e_type;
    uint16_t      e_machine;
    uint32_t      e_version;
    uint32_t      e_entry;
    uint32_t      e_phoff;
    uint32_t      e_shoff;
    uint32_t      e_flags;
    uint16_t      e_ehsize;
    uint16_t      e_phentsize;
    uint16_t      e_phnum;
    uint16_t      e_shentsize;
    uint16_t      e_shnum;
    uint16_t      e_shstrndx;
};


struct ELF_INFO {
    int text = 0; 
    int data = 0; 
    int bss = 0; 
    int total = 0; 
}; 
/////////////////////////////////////////////////////////////////////////////////////////////////////////
// ELF Definitions //////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////

typedef void (*program_entry_t)(int *);

inline uint8_t* dynamic_program_slots[MAX_TASKS] = {nullptr};
inline bool dynamic_program_slots_avali[MAX_TASKS] = {false}; 
inline int dynamic_slot_counter = 0; 
int fs_open_file(const char* path, uint8_t mode); 
void fs_close_file(int ID); 
int fs_file_size(int ID); 
void fs_read_buf_file(int ID, char* buf, int size); 
inline Elf32_Ehdr Elf32_Ehdr_t;  
void free_slot_dynamic(int pid);
uint8_t* find_free_slot_dynamic(size_t program_bin_len, tcb_t* task);
void exec_elf(uint8_t *elf_data, int* args, int free_bin_mem=0);
void exec(uint8_t *program_bin, size_t program_bin_len, int* args=nullptr, int free_bin_mem=0);
void LoadDiskProgram(const char* filename, int* args);
void LauncherTask(void);




