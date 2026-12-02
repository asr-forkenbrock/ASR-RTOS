/*
 * 12_Sys_Diagnostics.c
 *
 * Example: Dynamic ELF Live System Diagnostics & Task Monitor (Diagnostics Monitor)
 * Dynamic ELF payload for 12_system_diagnostics. Periodically queries kernel
 * hardware telemetry, page-table heap/SRAM utilization, and active Task
 * Control Blocks (TCBs), printing a formatted dashboard over USB serial.
 *
 * Hardware Setup:
 *   - USB Cable:  Connect target board to host PC (Serial Monitor @ 115200 baud)
 *
 * ASR RTOS - Custom RTOS with dynamic execution, task management,
 * mutexes, semaphores, and event groups.
 * Copyright (C) 2026 Noah Forkenbrock (@asr-forkenbrock) | ASR Computing
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <asr_std.h>

#define MAX_SCAN_TASK_ID      6
#define DIAG_PRINT_INTERVAL_MS 2000


static const char *task_state_to_str(int state) { //Maps kernel task state codes to readable labels
    switch (state) {
        case 1:  return "READY";
        case 2:  return "RUNNING";
        case 3:  return "BLOCKED";
        case 4:  return "SUSPENDED";
        default: return "ACTIVE";
    }
}


static void Print_System_Overview(void) { //Prints board, CPU, and system uptime telemetry
    TIME     now = get_sys_time();
    HARDWARE hw  = get_hardware_info();

    uart_printf(KERNEL_CONSOLE_PORT, "========================================================================\r\n");
    uart_printf(KERNEL_CONSOLE_PORT, " ASR RTOS SYSTEM DIAGNOSTICS\r\n");
    uart_printf(KERNEL_CONSOLE_PORT, "========================================================================\r\n");
    uart_printf(KERNEL_CONSOLE_PORT, " Board   : %s (%s)\r\n",
                hw.board_name ? hw.board_name : "Unknown",
                hw.SoC_name   ? hw.SoC_name   : "Unknown");
    uart_printf(KERNEL_CONSOLE_PORT, " CPU     : %s [%s] @ %d MHz (r%dv%d)\r\n",
                hw.cpu_name ? hw.cpu_name : "Unknown",
                hw.cpu_arch ? hw.cpu_arch : "ARM",
                hw.cpu_speed,
                hw.cpu_variant,
                hw.cpu_revision);
    uart_printf(KERNEL_CONSOLE_PORT, " Uptime  : %02d:%02d:%02d.%03d\r\n",
                now.hour, now.minute, now.second, now.msecond);
}


static void Print_Memory_Stats(void) { //Prints kernel heap utilization and physical SRAM region breakdown
    MEM_STAT m         = get_memory_stats();
    uint32_t free_heap = (m.total_heap >= m.used_heap) ? (uint32_t)(m.total_heap - m.used_heap) : 0U;
    uint32_t used_pct  = (m.total_heap > 0 && m.used_heap >= 0)
                             ? (((uint32_t)m.used_heap * 100U) / (uint32_t)m.total_heap)
                             : 0U;

    uint32_t total_sram_kb = (m.total_sram > 0) ? ((uint32_t)m.total_sram / 1024U) : 0U;
    uint32_t used_sram_kb  = (m.used_sram > 0)  ? ((uint32_t)m.used_sram / 1024U)  : 0U;
    uint32_t free_sram_kb  = (total_sram_kb >= used_sram_kb) ? (total_sram_kb - used_sram_kb) : 0U;

    uart_printf(KERNEL_CONSOLE_PORT, "------------------------------------------------------------------------\r\n");
    uart_printf(KERNEL_CONSOLE_PORT, " HEAP    : %lu KB total\r\n",
                (unsigned long)(m.total_heap / 1024));
    uart_printf(KERNEL_CONSOLE_PORT, " Usage   : %d / %d bytes (%lu%%) | Free: %lu bytes\r\n",
                m.used_heap,
                m.total_heap,
                (unsigned long)used_pct,
                (unsigned long)free_heap);
    uart_printf(KERNEL_CONSOLE_PORT, "------------------------------------------------------------------------\r\n");
    uart_printf(KERNEL_CONSOLE_PORT, " SRAM    : Total=%lu KB | Used=%lu KB | Free=%lu KB\r\n",
                (unsigned long)total_sram_kb,
                (unsigned long)used_sram_kb,
                (unsigned long)free_sram_kb);
    uart_printf(KERNEL_CONSOLE_PORT, " Regions : Code=%d KB | Static=%d KB | DMA=%d KB | Heap=%d KB\r\n",
                m.used_code / 1024,
                m.used_static / 1024,
                m.used_dma_static / 1024,
                m.used_heap / 1024);
}


static void Print_Task_Table(void) { //Lists active tasks alongside stack and binary image metrics
    int       self_id    = get_task_ID();
    STACK     self_stack = get_stack_info();
    TASK_INFO self_bin   = get_task_info();

    uart_printf(KERNEL_CONSOLE_PORT, "------------------------------------------------------------------------\r\n");
    uart_printf(KERNEL_CONSOLE_PORT, " %-4s | %-16s | %-12s\r\n", "PID", "Task Name", "State");
    uart_printf(KERNEL_CONSOLE_PORT, "------+------------------+----------------------------------------------\r\n");

    for (int id = 1; id <= MAX_SCAN_TASK_ID; id++) {
        int         state = get_task_state(id);
        const char *name  = get_task_name(id);
        if (state <= 0 || name == NULL) {
            continue;
        }

        uart_printf(KERNEL_CONSOLE_PORT, " %04d | %-16s | %s%s\r\n",
                    id,
                    name,
                    task_state_to_str(state),
                    (id == self_id) ? " (self)" : "");
    }

    uart_printf(KERNEL_CONSOLE_PORT, "------------------------------------------------------------------------\r\n");
    uart_printf(KERNEL_CONSOLE_PORT, " Self Stack : %d / %d bytes | SP: 0x%08X\r\n",
                self_stack.used,
                self_stack.size,
                (unsigned int)self_stack.stack_pointer);
    uart_printf(KERNEL_CONSOLE_PORT, " Self Image : Base=0x%08X | Size=%d bytes\r\n",
                (unsigned int)self_bin.base_address,
                self_bin.program_size);
    uart_printf(KERNEL_CONSOLE_PORT, "========================================================================\r\n\r\n");
}


void program_entry(int *pSharedArray) { //Dynamic ELF entry point that prints live system diagnostics every 2000 ms
    (void)pSharedArray;
    sleep(500); //Allow initial tasks and CPU counters to settle

    while (1) {
        Print_System_Overview();
        Print_Memory_Stats();
        Print_Task_Table();
        sleep(DIAG_PRINT_INTERVAL_MS);
    }
}
