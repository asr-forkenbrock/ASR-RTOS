/* 
dynamic_tasks.cpp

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

#include "dynamic_tasks.h"

void free_slot_dynamic(int pid){
  tcb_t* task = find_task_by_pid(pid); 
  if(task == nullptr) return;
  
  int slot = task->dynamic_slot_number; 
  if(slot < 0 || slot >= MAX_TASKS) return;

  task->dynamic_slot_number = -1; 
  dynamic_program_slots_avali[slot] = false; 
  if(dynamic_program_slots[slot] != nullptr){
    free(dynamic_program_slots[slot]); 
    dynamic_program_slots[slot] = nullptr; 
  }
}


uint8_t* find_free_slot_dynamic(size_t program_bin_len, tcb_t* task){
  int index = -1; 
  
  for(int i=0; i<MAX_TASKS; i++){
    if(!dynamic_program_slots_avali[i]){
      index = i; 
      break; 
    }
  }

  if(index == -1){
    printf(KERNEL_CONSOLE_PORT, "No free dynamic program slots available!\r\n");
    return nullptr;
  }

  dynamic_program_slots[index] = (uint8_t*)calloc(program_bin_len + 128, 1); 

  if(dynamic_program_slots[index] == nullptr){
    Serial.println("Failed to allocate program memory! - Task was not created"); 
    return nullptr; 
  }

  task->dynamic_slot_number = index; 
  dynamic_program_slots_avali[index] = true; 
  return dynamic_program_slots[index]; 
}



void exec_elf(uint8_t *elf_data, int* args, int free_bin_mem){ //free_bin_mem=1 if disk loaded
  #ifdef EXECUTE_BINARY_ENABLE

    Elf32_Ehdr *ehdr = (Elf32_Ehdr *)elf_data;
    
    if(ehdr->e_ident[0] != 0x7F || ehdr->e_ident[1] != 'E' || ehdr->e_ident[2] != 'L' || ehdr->e_ident[3] != 'F'){
        printf(KERNEL_CONSOLE_PORT, "Not a valid ELF binary!\r\n"); return; 
    }

    if(ehdr->e_shstrndx >= ehdr->e_shnum) return;

    Elf32_Shdr *shdr_array = (Elf32_Shdr *)(elf_data + ehdr->e_shoff);
    Elf32_Ehdr_t = *ehdr; 

    const char *shstrtab = (const char *)(elf_data + shdr_array[ehdr->e_shstrndx].sh_offset);
    //PASS 0 
    #ifdef EXEC_BIN_DEBUG
      printf(KERNEL_CONSOLE_PORT, "================= Collecting Sizes for Allocation =================\r\n", ehdr->e_shnum);
      printf(KERNEL_CONSOLE_PORT, "= Name \t\t     Offset \t\t Address \t Size (B) = \r\n"); 
      printf(KERNEL_CONSOLE_PORT, "=-----------------------------------------------------------------=\r\n");
    #endif

    uint32_t max_end = 0;
    int total_program_allocation = 0; 
    for(int i = 1; i < ehdr->e_shnum; i++){
      Elf32_Shdr *section = &shdr_array[i];
      const char *section_name = shstrtab + section->sh_name;
      if((strcmp(section_name, ".bss") == 0 || strcmp(section_name, ".data") == 0 || 
          strcmp(section_name, ".got") == 0 || strcmp(section_name, ".rodata") == 0 || 
          strcmp(section_name, ".rel.dyn") == 0 || strcmp(section_name, ".init_array") == 0 || 
          strcmp(section_name, ".got.plt") == 0 || strcmp(section_name, ".text") == 0) && section->sh_size > 0){
          uint32_t sec_end = section->sh_addr + section->sh_size;
          if(sec_end > max_end) max_end = sec_end;
      }
      #ifdef EXEC_BIN_DEBUG
          printf(KERNEL_CONSOLE_PORT, "= %-18s 0x%-8X \t 0x%-8X \t %-5d    =\r\n", section_name, section->sh_offset, section->sh_addr, section->sh_size);
      #endif
    }

    total_program_allocation = max_end; 

    // if((uint32_t)total_program_allocation != shdr_array->sh_size){
    //   printf(KERNEL_CONSOLE_PORT, "ELF sizing doesn't match! \r\nExpected: %d Bytes\r\nReal: %d Bytes", shdr_array->sh_size, total_program_allocation);
    //   if(free_bin_mem == 1) free(elf_data);
    //   os_kill_task(current_task->task_id);
    //   return; 
    // }

    #ifdef EXEC_BIN_DEBUG
      int text_section = 0; 
      int data_section = 0; 
      int bss_section = 0; 
      for(int i = 1; i < ehdr->e_shnum; i++){
          Elf32_Shdr *section = &shdr_array[i];
          const char *section_name = shstrtab + section->sh_name;
          if(strcmp(section_name, ".bss") == 0 && section->sh_size > 0){
              bss_section += section->sh_size; 
          }else if((strcmp(section_name, ".data") == 0 || strcmp(section_name, ".got") == 0 || strcmp(section_name, ".rodata") == 0 || strcmp(section_name, ".got.plt") == 0) && section->sh_size > 0){
              data_section += section->sh_size; 
          }else if(strcmp(section_name, ".text") == 0 && section->sh_size > 0){
              text_section += section->sh_size; 
          }
      }

      printf(KERNEL_CONSOLE_PORT, "===================================================================\r\n");
      printf(KERNEL_CONSOLE_PORT, "= text      data      bss       dec       hex \t \t          = \r\n"); 
      printf(KERNEL_CONSOLE_PORT, "= %-8d  %-8d  %-8d  %-8d  0x%-8x \t \t  =\r\n", text_section, data_section, bss_section, total_program_allocation, total_program_allocation); 
      printf(KERNEL_CONSOLE_PORT, "===================================================================\r\n");
      printf(KERNEL_CONSOLE_PORT, "= Action       Section       Size (B)       Address               =\r\n");
    #endif
 
    uint8_t *load_address = find_free_slot_dynamic(total_program_allocation, current_task);
    if(load_address == nullptr){
      if(free_bin_mem == 1) free(elf_data);
      os_kill_task(current_task->task_id);
      return;
    }
 
    current_task->task_info.base_address = (int)load_address; 

    for(int i = 1; i < ehdr->e_shnum; i++){
        Elf32_Shdr *section = &shdr_array[i];
        const char *section_name = shstrtab + section->sh_name;

        if((strcmp(section_name, ".data") == 0 || strcmp(section_name, ".rodata") == 0 || strcmp(section_name, ".text") == 0 || strcmp(section_name, ".got") == 0 || strcmp(section_name, ".got.plt") == 0) && section->sh_size > 0){
            uint8_t *dest = load_address + section->sh_addr;
            uint8_t *src  = elf_data + section->sh_offset;
            memcpy(dest, src, section->sh_size);
            #ifdef EXEC_BIN_DEBUG
              printf(KERNEL_CONSOLE_PORT, "= Copied       %-13s %-14d 0x%-20X=\r\n", section_name, section->sh_size, dest);
            #endif
        }

        if (strcmp(section_name, ".bss") == 0 && section->sh_size > 0){
            uint8_t *dest = load_address + section->sh_addr;
            memset(dest, 0, section->sh_size);
            #ifdef EXEC_BIN_DEBUG
              printf(KERNEL_CONSOLE_PORT, "= Zeroed       %-13s %-14d 0x%-20X=\r\n", section_name, section->sh_size, dest);
            #endif
        }
    }

    #ifdef EXEC_BIN_DEBUG
      printf(KERNEL_CONSOLE_PORT, "=-----------------------------------------------------------------=\r\n");
    #endif

    for(int i = 1; i<ehdr->e_shnum; i++){
        Elf32_Shdr *section = &shdr_array[i];
        const char *section_name = shstrtab + section->sh_name;

        if(strcmp(section_name, ".got") == 0 && section->sh_size > 0){
            uint32_t *got_entries = (uint32_t *)(load_address + section->sh_addr);
            int num_entries = section->sh_size / 4;
            
            for(int g = 0; g<num_entries; g++){
                if(got_entries[g] != 0){
                    got_entries[g] += (uintptr_t)load_address;
                    #ifdef EXEC_BIN_DEBUG
                      printf(KERNEL_CONSOLE_PORT, "= Patch        %-13s %-14d 0x%-20X=\r\n", ".got", 0, got_entries[g]);
                    #endif
                }
            }
        }
    }
    #ifdef EXEC_BIN_DEBUG
      printf(KERNEL_CONSOLE_PORT, "===================================================================\r\n");
    #endif
    
    make_program_memory_executable(load_address, total_program_allocation);
    current_task->dynamic = true; 
    current_task->task_info.base_address = (int)load_address; 
    current_task->task_info.program_size = total_program_allocation; 

    if(free_bin_mem == 1) free(elf_data); 

    #ifdef EXEC_BIN_DEBUG
      printf(KERNEL_CONSOLE_PORT, "Executing Address: 0x%x \r\n", load_address);
    #endif
    
    uint32_t entry_offset = ehdr->e_entry; 
    uintptr_t entry_point = (uintptr_t)(load_address + entry_offset);
    program_entry_t entry = (program_entry_t)(entry_point | 1); 
    entry((int *)args);
  #endif
}


void exec(uint8_t *program_bin, size_t program_bin_len, int* args, int free_bin_mem){ //free_bin_mem=1 if disk loaded
  #ifdef EXECUTE_BINARY_ENABLE
    uint8_t *load_address = find_free_slot_dynamic(program_bin_len, current_task);
    if(load_address == nullptr){
      if(free_bin_mem == 1) free(program_bin);
      os_kill_task(current_task->task_id);
      return;
    }

    current_task->task_info.base_address = (int)load_address; 
    current_task->task_info.program_size = program_bin_len; 
    #ifdef EXEC_BIN_DEBUG
      printf(KERNEL_CONSOLE_PORT, "Executing Address: 0x%x \r\n", load_address);
    #endif
    memcpy(load_address, program_bin, program_bin_len);
    if(free_bin_mem == 1) free(program_bin); 
    make_program_memory_executable(load_address, program_bin_len);
    
    current_task->dynamic = true; 
    
    uintptr_t address = (uintptr_t)load_address;
    typedef void (*program_entry_t)(int*);
    program_entry_t entry = (program_entry_t)(address | 1);
    entry((int *)args);
  #else
    printf(KERNEL_CONSOLE_PORT, "Dynamic Execution not enabled! \r\n");
  #endif
}

void LoadDiskProgram(const char* filename, int* args){
    #ifdef EXECUTE_BINARY_ENABLE
      int file = fs_open_file(filename, 0); 
      if(file == -1){ printf(KERNEL_CONSOLE_PORT, "File not found: '%s'\r\n", filename); return; }
      int size = fs_file_size(file); 
      if(size > PROGRAM_MAX_SIZE){ 
        printf(KERNEL_CONSOLE_PORT, "Program to large! - Exceeds limits\r\n"); 
        fs_close_file(file); 
        return; 
      }
      char* prog_buf = (char*)malloc(size); 
      fs_read_buf_file(file, prog_buf, size); 
      fs_close_file(file);  

      if(strstr(filename, ".elf") != nullptr){
        printf(KERNEL_CONSOLE_PORT, ".elf found! \r\n");
        exec_elf((uint8_t*)prog_buf, args, 1);
      }else if(strstr(filename, ".bin") != nullptr){
        printf(KERNEL_CONSOLE_PORT, ".bin found! \r\n");
        exec((uint8_t*)prog_buf, size, args, 1);
      }else{
        printf(KERNEL_CONSOLE_PORT, "File extension not supported!\r\n"); 
        free(prog_buf); 
      }
    #endif
}

void LauncherTask(void){ 
  #ifdef EXECUTE_BINARY_ENABLE
    LoadDiskProgram(current_task->name, nullptr); 
  #endif 
}




