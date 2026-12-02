/*
 * 13_file_term.c
 *
 * Example: Dynamic ELF SD Card Filesystem & Interactive Serial Shell (Terminal Task)
 * Dynamic ELF payload for 13_sd_demo. Runs an interactive USB serial command
 * shell supporting directory listing (ls), directory navigation (cd / ad),
 * and file content inspection (cat) over the SD card filesystem.
 *
 * Hardware Setup:
 *   - SD Card:    Insert FAT32-formatted microSD card into onboard slot (or SPI SD)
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


static void print_directory(int dir_id) { //Iterates and prints all files and subdirectories inside dir_id
    if (dir_id < 0) {
        uart_printf(KERNEL_CONSOLE_PORT, "Directory not found!\r\n");
        return;
    }

    while (true) {
        int entry_id = open_next_file(dir_id);
        if (entry_id < 0) break;

        const char *name       = file_name(entry_id);
        const char *clean_name = (name && name[0] == '/') ? (name + 1) : name;

        if (clean_name && my_strcmp(clean_name, ".") != 0 && my_strcmp(clean_name, "..") != 0) {
            if (is_dir(entry_id) != 0) {
                uart_printf(KERNEL_CONSOLE_PORT, "  %-30s [DIR]\r\n", clean_name);
            } else {
                int      sz            = file_size(entry_id);
                uint32_t bytes         = (sz > 0) ? (uint32_t)sz : 0U;
                uint32_t kb_hundredths = (bytes * 100U) / 1024U;
                uart_printf(KERNEL_CONSOLE_PORT, "  %-30s [FILE - %u.%02u KB]\r\n",
                            clean_name, kb_hundredths / 100U, kb_hundredths % 100U);
            }
        }

        close_file(entry_id);
    }

    close_file(dir_id);
}


static void cat_function(const char *path) { //Reads and prints the contents of a file at path to the serial console
    int handle = open_file(path, FILE_READ);
    if (handle < 0) {
        uart_printf(KERNEL_CONSOLE_PORT, "File not found: %s\r\n", path);
        return;
    }

    int size = file_size(handle);
    for (int i = 0; i < size; i++) {
        int raw = read_file(handle);
        if (raw < 0) break;

        char c = (char)raw;
        if (c == '\r') {
            continue;
        } else if (c == '\n') {
            uart_printf(KERNEL_CONSOLE_PORT, "\r\n");
        } else {
            uart_printf(KERNEL_CONSOLE_PORT, "%c", c);
        }
    }
    uart_printf(KERNEL_CONSOLE_PORT, "\r\n");

    close_file(handle);
}


static void File_Terminal(void) { //Runs the interactive command loop for SD filesystem navigation
    char   command[256];
    char   current_directory[256];
    char   current_command[32];
    size_t cmd_len = 0;

    command[0]           = '\0';
    current_directory[0] = '/';
    current_directory[1] = '\0';
    current_command[0]   = '\0';

    uart_printf(KERNEL_CONSOLE_PORT, "\r\n############# File Terminal Commands #############\r\n");
    uart_printf(KERNEL_CONSOLE_PORT, "#  ls         - list files in current directory  #\r\n");
    uart_printf(KERNEL_CONSOLE_PORT, "#  cd <path>  - change directory                 #\r\n");
    uart_printf(KERNEL_CONSOLE_PORT, "#  ad <dir>   - append subdirectory to path      #\r\n");
    uart_printf(KERNEL_CONSOLE_PORT, "#  cat <file> - print file contents              #\r\n");
    uart_printf(KERNEL_CONSOLE_PORT, "##################################################\r\n");
    uart_printf(KERNEL_CONSOLE_PORT, "%s > ", current_directory);

    while (1) {
        if (uart_available(KERNEL_CONSOLE_PORT) > 0) {
            int raw = uart_read(KERNEL_CONSOLE_PORT);
            if (raw < 0) continue;
            char c = (char)raw;

            if (c == '\n') {
                //Ignore LF if terminal sends CRLF
            } else if (c == '\b' || c == 0x7F) {
                if (cmd_len > 0) {
                    command[--cmd_len] = '\0';
                    uart_printf(KERNEL_CONSOLE_PORT, "\r%s > %s \b", current_directory, command);
                }
            } else if (c != '\r') {
                if (cmd_len < sizeof(command) - 1) {
                    command[cmd_len++] = c;
                    command[cmd_len]   = '\0';
                    uart_printf(KERNEL_CONSOLE_PORT, "\r%s > %s", current_directory, command);
                }
            } else {
                uart_printf(KERNEL_CONSOLE_PORT, "\r\n");

                read_first_token(command, current_command, sizeof(current_command));
                if (current_command[0] != '\0') {
                    if (my_strcmp(current_command, "cd") == 0) {
                        char target_dir[256];
                        if (read_second_token(command, target_dir, sizeof(target_dir))) {
                            mini_snprintf(current_directory, sizeof(current_directory), "%s", target_dir);
                        } else {
                            mini_snprintf(current_directory, sizeof(current_directory), "/");
                        }

                    } else if (my_strcmp(current_command, "ad") == 0) {
                        char dir_add[256];
                        if (read_second_token(command, dir_add, sizeof(dir_add))) {
                            size_t cur_len = my_strlen(current_directory);
                            if (cur_len > 0 && current_directory[cur_len - 1] != '/') {
                                my_strncat(current_directory, "/", sizeof(current_directory) - cur_len - 1);
                            }
                            cur_len = my_strlen(current_directory);
                            if (cur_len + 1 < sizeof(current_directory)) {
                                my_strncat(current_directory, dir_add, sizeof(current_directory) - cur_len - 1);
                            }
                        }

                    } else if (my_strcmp(current_command, "ls") == 0) {
                        print_directory(open_file(current_directory, FILE_READ));

                    } else if (my_strcmp(current_command, "cat") == 0) {
                        char target_file[256];
                        char full_path[520];
                        if (read_second_token(command, target_file, sizeof(target_file))) {
                            size_t cur_len = my_strlen(current_directory);
                            if (cur_len > 0 && current_directory[cur_len - 1] != '/') {
                                mini_snprintf(full_path, sizeof(full_path), "%s/%s", current_directory, target_file);
                            } else {
                                mini_snprintf(full_path, sizeof(full_path), "%s%s", current_directory, target_file);
                            }
                            cat_function(full_path);
                        } else {
                            uart_printf(KERNEL_CONSOLE_PORT, "Usage: cat <filename>\r\n");
                        }

                    } else {
                        uart_printf(KERNEL_CONSOLE_PORT, "Command not found: %s\r\n", current_command);
                    }
                }

                cmd_len    = 0;
                command[0] = '\0';
                uart_printf(KERNEL_CONSOLE_PORT, "%s > ", current_directory);
            }
        }

        sleep(POLL_INTERVAL_MS);
    }
}


void program_entry(int *pSharedArray) { //Dynamic ELF entry point that launches the interactive SD card terminal
    (void)pSharedArray;
    File_Terminal();
}
