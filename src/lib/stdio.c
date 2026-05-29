// src/lib/stdio.c
#include "../include/lib/stdio.h"
#include "../include/drivers/vga.h"
#include <stdarg.h>

// Compute the length of a null-terminated string.
size_t ft_strlen(const char* str) {
    size_t len = 0;
    while (str[len]) len++;
    return len;
}

/*
Minimal kernel printf implementation. (printk)

Supported formats:
- %d -> signed integer
- %s -> string
- %c -> character
- %% -> literal %

This implementation writes directly to the VGA terminal.
*/
void printf(const char* format, ...) {
	// Variable argument list management.
    va_list args;
    va_start(args, format);
	// Parse format string character by character.
    for (size_t i = 0; format[i] != '\0'; i++) {
		// Detect format specifier.
        if (format[i] == '%') {
            i++;
            switch (format[i]) {
                case 'd': {
                    int value = va_arg(args, int);
                    char buf[32];
                    int j = 0;
                    if (value < 0) {
                        terminal_putchar('-');
                        value = -value;
                    }
                    do {
                        buf[j++] = '0' + (value % 10);
                        value /= 10;
                    } while (value);
                    for (int k = j - 1; k >= 0; k--)
                        terminal_putchar(buf[k]);
                } break;
                case 's':
                    terminal_writestring(va_arg(args, char*));
                    break;
                case 'c':
                    terminal_putchar((char)va_arg(args, int));
                    break;
                case '%':
                    terminal_putchar('%');
                    break;
                default:
                    terminal_putchar(format[i]);
            }
        } else {
            terminal_putchar(format[i]);
        }
    }
    va_end(args);
}