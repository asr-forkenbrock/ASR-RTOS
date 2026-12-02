/*
 * 15_sd_demo.ino
 *
 * Example: SD Card Filesystem & Interactive Serial Shell
 * Demonstrates querying directories and reading files from an SD card inside
 * an ASR RTOS task using the kernel filesystem API (fs_open_file,
 * fs_open_next_file, fs_read_file). Provides an interactive USB serial
 * terminal supporting ls, cd, ad, and cat commands while a background task
 * blinks the onboard status LED.
 *
 * Hardware Setup:
 *   - SD Card:      Insert FAT32-formatted microSD card into onboard slot (or SPI SD)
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

constexpr int      CONSOLE_PORT          = USB_UART1;
constexpr uint32_t POLL_INTERVAL_MS      = 10;
constexpr uint32_t HEARTBEAT_INTERVAL_MS = 100;


void print_directory(int dir_id) { //Iterates and prints all files and subdirectories inside an open directory handle
    if (dir_id < 0) {
        printf(KERNEL_CONSOLE_PORT, "Directory not found!\r\n");
        return;
    }

    while (true) {
        int entry_id = fs_open_next_file(dir_id);
        if (entry_id < 0) { break; }

        const char *name = fs_file_name(entry_id);
        //Strip leading '/' if the SD library includes it in file.name()
        const char *clean_name = (name && name[0] == '/') ? (name + 1) : name;

        if (clean_name && strcmp(clean_name, ".") != 0 && strcmp(clean_name, "..") != 0) {
            if (fs_is_directory(entry_id) != 0) {
                printf(KERNEL_CONSOLE_PORT, "  %-30s [DIR]\r\n", clean_name);
            } else {
                printf(KERNEL_CONSOLE_PORT, "  %-30s [FILE - %.02f KB]\r\n", clean_name, (float)fs_file_size(entry_id) / 1024.0);
            }
        }

        fs_close_file(entry_id);
    }

    fs_close_file(dir_id);
}


void cat_function(const char* path) { //Opens a file by path and streams its contents to the kernel console
    int handle = fs_open_file(path, 0);
    if (handle < 0) {
        printf(KERNEL_CONSOLE_PORT, "File not found: %s\r\n", path);
        return;
    }

    int size = fs_file_size(handle);
    for (int i = 0; i < size; i++) {
        char c = fs_read_file(handle);
        if (c == '\r') {
            continue;
        } else if (c == '\n') {
            printf(KERNEL_CONSOLE_PORT, "\r\n");
        } else {
            printf(KERNEL_CONSOLE_PORT, "%c", c);
        }
    }
    printf(KERNEL_CONSOLE_PORT, "\r\n");

    fs_close_file(handle);
}


void File_Terminal(void) { //Task that runs an interactive USB serial filesystem shell (ls, cd, ad, cat)
    char   command[256]           = {0};
    char   current_directory[256] = "/";
    char   current_command[32]    = {0};
    size_t cmd_len                = 0;

    printf(KERNEL_CONSOLE_PORT, "\r\n############# File Terminal Commands #############\r\n");
    printf(KERNEL_CONSOLE_PORT, "#  ls         - list files in current directory  #\r\n");
    printf(KERNEL_CONSOLE_PORT, "#  cd <path>  - change directory                 #\r\n");
    printf(KERNEL_CONSOLE_PORT, "#  ad <dir>   - append subdirectory to path      #\r\n");
    printf(KERNEL_CONSOLE_PORT, "#  cat <file> - print file contents              #\r\n");
    printf(KERNEL_CONSOLE_PORT, "##################################################\r\n");
    printf(KERNEL_CONSOLE_PORT, "%s > ", current_directory);

    while (1) {
        if (uart_available(CONSOLE_PORT) > 0) {
            char c = uart_read(CONSOLE_PORT);

            if (c == '\n') {
                //Ignore LF if terminal sends CRLF
            } else if (c == '\b' || c == 0x7F) {
                if (cmd_len > 0) {
                    command[--cmd_len] = '\0';
                    printf(KERNEL_CONSOLE_PORT, "\r%s > %s \b", current_directory, command);
                }
            } else if (c != '\r') {
                if (cmd_len < sizeof(command) - 1) {
                    command[cmd_len++] = c;
                    command[cmd_len]   = '\0';
                    printf(KERNEL_CONSOLE_PORT, "\r%s > %s", current_directory, command);
                }
            } else {
                printf(KERNEL_CONSOLE_PORT, "\r\n");

                if (sscanf(command, "%31s", current_command) == 1) {
                    if (strcmp(current_command, "cd") == 0) {
                        char target_dir[256] = {0};
                        if (sscanf(command, "cd %255s", target_dir) == 1) {
                            snprintf(current_directory, sizeof(current_directory), "%s", target_dir);
                        } else {
                            snprintf(current_directory, sizeof(current_directory), "/");
                        }

                    } else if (strcmp(current_command, "ad") == 0) {
                        char dir_add[256] = {0};
                        if (sscanf(command, "ad %255s", dir_add) == 1) {
                            size_t cur_len = strlen(current_directory);
                            if (cur_len > 0 && current_directory[cur_len - 1] != '/') {
                                strncat(current_directory, "/", sizeof(current_directory) - cur_len - 1);
                            }
                            strncat(current_directory, dir_add, sizeof(current_directory) - strlen(current_directory) - 1);
                        }

                    } else if (strcmp(current_command, "ls") == 0) {
                        print_directory(fs_open_file(current_directory, 0));

                    } else if (strcmp(current_command, "cat") == 0) {
                        char file_name[256] = {0};
                        char full_path[256] = {0};
                        if (sscanf(command, "cat %255s", file_name) == 1) {
                            size_t cur_len = strlen(current_directory);
                            if (cur_len > 0 && current_directory[cur_len - 1] != '/') {
                                snprintf(full_path, sizeof(full_path), "%s/%s", current_directory, file_name);
                            } else {
                                snprintf(full_path, sizeof(full_path), "%s%s", current_directory, file_name);
                            }
                            cat_function(full_path);
                        } else {
                            printf(KERNEL_CONSOLE_PORT, "Usage: cat <filename>\r\n");
                        }

                    } else {
                        printf(KERNEL_CONSOLE_PORT, "Command not found: %s\r\n", current_command);
                    }
                }

                cmd_len    = 0;
                command[0] = '\0';
                printf(KERNEL_CONSOLE_PORT, "%s > ", current_directory);
            }
        }

        os_delay(POLL_INTERVAL_MS);
    }
}


void Worker_Task(void) { //Background worker task that toggles the onboard status LED periodically
    GPIO_Init(LED_BUILTIN, GPIO_OUTPUT);
    bool led_state = false;

    while (1) {
        led_state = !led_state;
        GPIO_Write(LED_BUILTIN, led_state ? GPIO_HIGH : GPIO_LOW);
        os_delay(HEARTBEAT_INTERVAL_MS);
    }
}


void Start_tasks(void) { //function that you create all start-up tasks at
    //init in kernel for USB_UART1 -> init_usb_uart_port(USB_UART1, 115200);
    os_create_task(File_Terminal, "File_Terminal", 2048); //create task before scheduler starts with a stack size of 2048
    os_create_task(Worker_Task,   "Worker_Task",   512);  //create task before scheduler starts with a stack size of 512
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}