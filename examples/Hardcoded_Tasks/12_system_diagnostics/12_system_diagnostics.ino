/*
 * 12_system_diagnostics.ino
 *
 * Example: Live System Diagnostics & Task Monitor
 * Demonstrates querying kernel telemetry across hardware identification,
 * page-table heap/SRAM utilization, and active task control blocks (TCBs).
 * Spawns background worker tasks alongside a periodic monitor task that
 * prints a formatted system dashboard over the kernel console.
 *
 * Hardware Setup:
 *   - USB Cable:    Connect target board to host PC (Serial Monitor @ 115200 baud)
 *   - LED_BUILTIN:  Onboard status LED (Pin 13 on Teensy 4.x, Pin 25 on Pico)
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

#include <ASR_RTOS.h>

constexpr uint32_t STATUS_LED_PIN        = LED_BUILTIN;
constexpr uint32_t REFRESH_INTERVAL_MS   = 2000;
constexpr uint32_t HEARTBEAT_INTERVAL_MS = 250;
constexpr uint32_t COMPUTE_INTERVAL_MS   = 50;


void Print_System_Overview(void) { //Prints hardware identification and live kernel uptime
    TIME now = os_get_time();

    printf(KERNEL_CONSOLE_PORT, "========================================================================\r\n");
    printf(KERNEL_CONSOLE_PORT, " ASR RTOS SYSTEM DIAGNOSTICS\r\n");
    printf(KERNEL_CONSOLE_PORT, "========================================================================\r\n");
    printf(KERNEL_CONSOLE_PORT, " Board   : %s (%s)\r\n", hardware_info.board_name, hardware_info.SoC_name);
    printf(KERNEL_CONSOLE_PORT, " CPU     : %s [%s] @ %d MHz (r%dv%d)\r\n", hardware_info.cpu_name, hardware_info.cpu_arch, hardware_info.cpu_speed, hardware_info.cpu_variant, hardware_info.cpu_revision);
    printf(KERNEL_CONSOLE_PORT, " Uptime  : %02d:%02d:%02d.%03d\r\n", now.hour, now.minute, now.second, now.msecond);
}


void Print_Memory_Stats(void) { //Prints page-table heap bucket statistics and physical SRAM breakdown
    HeapStats_t s        = get_heap_stats();
    uint32_t    used_pct = (s.total_bytes > 0) ? ((s.used_bytes * 100U) / s.total_bytes) : 0U;

    uint32_t total_sram_kb = get_total_sram() / 1024U;
    uint32_t used_sram_kb  = get_used_sram() / 1024U;
    uint32_t free_sram_kb  = (total_sram_kb >= used_sram_kb) ? (total_sram_kb - used_sram_kb) : 0U;

    printf(KERNEL_CONSOLE_PORT, "------------------------------------------------------------------------\r\n");
    printf(KERNEL_CONSOLE_PORT, " HEAP    : 0x%08lX - 0x%08lX (%lu KB total)\r\n",
           (unsigned long)start_heap_address, (unsigned long)end_heap_address, (unsigned long)(s.total_bytes / 1024U));
    printf(KERNEL_CONSOLE_PORT, " Usage   : %lu / %lu bytes (%lu%%) | Free: %lu bytes\r\n",
           (unsigned long)s.used_bytes, (unsigned long)s.total_bytes, (unsigned long)used_pct, (unsigned long)s.free_bytes);
    printf(KERNEL_CONSOLE_PORT, " Pages   : %lu used / %lu free (Total: %lu) | Allocs: %lu / %lu\r\n",
           (unsigned long)s.used_pages, (unsigned long)s.free_pages, (unsigned long)s.total_pages, (unsigned long)s.active_allocs, (unsigned long)max_allocations);
    printf(KERNEL_CONSOLE_PORT, " Buckets : 1-Pg(128B)=%lu | 2-Pg(256B)=%lu | 4-Pg(512B)=%lu | Large=%lu\r\n",
           (unsigned long)s.bucket_1_page, (unsigned long)s.bucket_2_page, (unsigned long)s.bucket_4_page, (unsigned long)s.bucket_large);
    printf(KERNEL_CONSOLE_PORT, "------------------------------------------------------------------------\r\n");
    printf(KERNEL_CONSOLE_PORT, " SRAM    : Total=%lu KB | Used=%lu KB | Free=%lu KB\r\n",
           (unsigned long)total_sram_kb, (unsigned long)used_sram_kb, (unsigned long)free_sram_kb);
    printf(KERNEL_CONSOLE_PORT, " Regions : Code=%lu KB | Static=%lu KB | DMA=%lu KB | Heap=%lu KB\r\n",
           (unsigned long)(get_code_used_sram() / 1024U), (unsigned long)(get_static_used_sram() / 1024U),
           (unsigned long)(get_static_dma_used_sram() / 1024U), (unsigned long)(get_heap_used_sram() / 1024U));
}


void Print_Task_Table(void) { //Iterates active Task Control Blocks (TCBs) and prints stack usage, high-water marks, and CPU load
    printf(KERNEL_CONSOLE_PORT, "------------------------------------------------------------------------\r\n");
    printf(KERNEL_CONSOLE_PORT, " %-4s | %-16s | %-8s | %-8s | %-10s | %-7s\r\n", "PID", "Task Name", "Stack(B)", "Used(B)", "HighWater", "CPU (%)");
    printf(KERNEL_CONSOLE_PORT, "------+------------------+----------+----------+------------+---------\r\n");

    for (int i = 1; i < task_count; i++) {
        uint32_t stack_bytes = Tasks[i].stack_size * 4U;
        uint32_t hw_pct      = (stack_bytes > 0) ? ((Tasks[i].highwater * 100U) / stack_bytes) : 0U;

        float cpu   = Tasks[i].cpu_usage_perc;
        int   whole = (int)cpu;
        int   frac  = (int)((cpu - whole) * 100.0f);
        if (frac < 0) frac = 0;

        printf(KERNEL_CONSOLE_PORT, " %04lu | %-16s | %-8lu | %-8lu | %4lu (%3lu%%) | %3d.%02d%%\r\n",
               (unsigned long)Tasks[i].task_id, Tasks[i].name, (unsigned long)stack_bytes,
               (unsigned long)Tasks[i].used_stack, (unsigned long)Tasks[i].highwater, (unsigned long)hw_pct, whole, frac);
    }

    printf(KERNEL_CONSOLE_PORT, "========================================================================\r\n\r\n");
}


void Heartbeat_Worker_Task(void) { //Background worker task that toggles the onboard status LED periodically
    GPIO_Init(STATUS_LED_PIN, GPIO_OUTPUT);
    bool led_state = false;

    while (1) {
        led_state = !led_state;
        GPIO_Write(STATUS_LED_PIN, led_state ? GPIO_HIGH : GPIO_LOW);
        os_delay(HEARTBEAT_INTERVAL_MS);
    }
}


void Compute_Worker_Task(void) { //Background compute task that performs periodic floating-point math for stack and CPU telemetry
    volatile float angle = 0.0f;

    while (1) {
        for (int i = 0; i < 64; i++) {
            angle += 0.01f;
            volatile float s = sinf(angle);
            (void)s;
        }
        os_delay(COMPUTE_INTERVAL_MS);
    }
}


void Diagnostics_Monitor_Task(void) { //System monitor task that refreshes the full hardware, memory, and task dashboard every 2 seconds
    os_delay(500); //Allow initial tasks and CPU counters to settle

    while (1) {
        Print_System_Overview();
        Print_Memory_Stats();
        Print_Task_Table();
        os_delay(REFRESH_INTERVAL_MS);
    }
}


void Start_tasks(void) { //function that you create all start-up tasks at
    os_create_task(Heartbeat_Worker_Task,    "Heartbeat",       1024); //create task before scheduler starts with a stack size of 1024
    os_create_task(Compute_Worker_Task,      "Compute_Worker",  1024); //create task before scheduler starts with a stack size of 1024
    os_create_task(Diagnostics_Monitor_Task, "Sys_Diagnostics", 2048); //create task before scheduler starts with a stack size of 2048
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}

