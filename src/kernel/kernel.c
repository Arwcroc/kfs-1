// src/kernel/kernel.c
#include "../include/kernel/kernel.h"
#include "../include/drivers/vga.h"
#include "../include/kernel/keyboard.h"

void kernel_main(void) {
    terminal_initialize();
    init_screens();
    terminal_writestring("42\n");
    while (1) {
        uint8_t status = inb(0x64);
        if (status & 1) {
            uint8_t scancode = inb(0x60);
            handle_key(scancode);
        }
    }
}