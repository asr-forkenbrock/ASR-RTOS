/*
 * 05_hardware_uart.ino
 *
 * Example: Hardware UART (LPUART) & USB-to-Serial Bridge Console
 * Demonstrates initializing a bare-metal LPUART peripheral (HARDWARE_UART2)
 * alongside USB CDC input polling inside an ASR RTOS task. Reads commands
 * from the USB serial port and transmits formatted system uptime and hardware
 * identification over the physical TX/RX UART pins.
 *
 * Hardware Setup:
 *   - Pin 8 (TX2):  Connect to external USB-to-TTL adapter RX (or loopback)
 *   - Pin 7 (RX2):  Connect to external USB-to-TTL adapter TX
 *   - GND:          Common ground between target board and external UART device
 *   - USB Cable:    Connect target board to host PC for command input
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

constexpr int      USB_INPUT_PORT   = USB_UART1;
constexpr int      HW_OUTPUT_PORT   = HARDWARE_UART2; //Pins: RX=7, TX=8
constexpr uint32_t UART_BAUD_RATE   = 115200;
constexpr uint32_t POLL_INTERVAL_MS = 10;


void Hardware_UART_Task(void) { //Task that displays a menu on HARDWARE_UART2 and dispatches incoming USB serial commands
    printf(HW_OUTPUT_PORT, "\r\n=== ASR RTOS Hardware UART Console ===\r\n");
    printf(HW_OUTPUT_PORT, "  [1] System Time\r\n");
    printf(HW_OUTPUT_PORT, "  [2] Board Info\r\n\r\n");

    while (1) {
        if (uart_available(USB_INPUT_PORT) > 0) {
            int cmd = uart_read(USB_INPUT_PORT);

            if (cmd == '1') {
                TIME time = os_get_time();
                printf(HW_OUTPUT_PORT, "System Time: %02d:%02d:%02d.%03d\r\n", time.hour, time.minute, time.second, time.msecond);
            } else if (cmd == '2') {
                printf(HW_OUTPUT_PORT, "Board: %s - %s\r\n", BOARD_NAME, SoC_NAME);
            }
        }

        os_delay(POLL_INTERVAL_MS);
    }
}


void Start_tasks(void) { //function that you create all start-up tasks at
    init_hardware_uart_port(HW_OUTPUT_PORT, UART_BAUD_RATE);
    os_create_task(Hardware_UART_Task, "Hardware_UART", 1024); //create task before scheduler starts with a stack size of 1024
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}
