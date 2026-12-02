/*
 * 4_usb_uart.c
 *
 * Example: Dynamic ELF USB Serial Console & Command Dispatch
 * Dynamic ELF payload for 04_usb_serial_io. Polls non-blocking USB CDC
 * serial input and dispatches single-character commands ('1' and '2') to
 * query live RTOS system uptime and target hardware board identification.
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

#define POLL_INTERVAL_MS 10


void program_entry(int *pSharedArray) { //Dynamic ELF entry point that displays a serial menu and processes incoming console commands
    (void)pSharedArray; //removes warnings

    uart_printf(USB_UART1, "\r\n=== ASR RTOS USB Serial Console ===\r\n");
    uart_printf(USB_UART1, "  [1] System Time\r\n");
    uart_printf(USB_UART1, "  [2] Board Info\r\n\r\n");

    while (1) {
        if (uart_available(USB_UART1) > 0) {
            int cmd = uart_read(USB_UART1);

            if (cmd == '1') {
                TIME time = get_sys_time();
                uart_printf(USB_UART1, "System Time: %02d:%02d:%02d.%03d\r\n",
                            time.hour, time.minute, time.second, time.msecond);
            } else if (cmd == '2') {
                HARDWARE hw = get_hardware_info();
                uart_printf(USB_UART1, "Board: %s - CPU: %s\r\n",
                            hw.board_name, hw.SoC_name);
            }
        }

        //Yield CPU to lower-priority tasks while waiting for user input
        sleep(POLL_INTERVAL_MS);
    }
}
