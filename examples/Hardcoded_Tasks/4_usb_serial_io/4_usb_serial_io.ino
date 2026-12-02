/*
 * 04_usb_serial_io.ino
 *
 * Example: USB Serial Console & Command Dispatch
 * Demonstrates non-blocking USB CDC serial input polling and formatted
 * console output inside an ASR RTOS task. Listens for single-character
 * commands over USB serial to query live RTOS system uptime and hardware
 * board identification.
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

#include <ASR_RTOS.h>

constexpr int      CONSOLE_PORT     = USB_UART1;
constexpr uint32_t POLL_INTERVAL_MS = 10;


void USB_Serial_Task(void) { //Task that displays an interactive command menu and processes incoming USB serial characters
    printf(KERNEL_CONSOLE_PORT, "\r\n=== ASR RTOS USB Serial Console ===\r\n");
    printf(KERNEL_CONSOLE_PORT, "  [1] System Time\r\n");
    printf(KERNEL_CONSOLE_PORT, "  [2] Board Info\r\n\r\n");

    while (1) {
        if (uart_available(CONSOLE_PORT) > 0) {
            int cmd = uart_read(CONSOLE_PORT);

            if (cmd == '1') {
                TIME time = os_get_time();
                printf(KERNEL_CONSOLE_PORT, "System Time: %02d:%02d:%02d.%03d\r\n", time.hour, time.minute, time.second, time.msecond);
            } else if (cmd == '2') {
                printf(KERNEL_CONSOLE_PORT, "Board: %s - %s\r\n", BOARD_NAME, SoC_NAME);
            }
        }

        os_delay(POLL_INTERVAL_MS);
    }
}


void Start_tasks(void) { //function that you create all start-up tasks at
    //init in kernel for USB_UART1 -> init_usb_uart_port(USB_UART1, 115200);
    os_create_task(USB_Serial_Task, "USB_Serial", 1024); //create task before scheduler starts with a stack size of 1024
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}
