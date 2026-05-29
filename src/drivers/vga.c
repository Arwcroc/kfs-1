// src/drivers/vga.c
#include "../include/lib/stdio.h"
#include "../include/drivers/vga.h"

// Current cursor position in the terminal.
size_t terminal_row;
size_t terminal_column;
// Current cursor position in the terminal.
uint8_t terminal_color;
/*
Pointer to VGA text memory.

volatile is important:
the compiler must NOT optimize memory accesses because
this memory directly controls hardware display output.
*/
volatile uint16_t* terminal_buffer = (volatile uint16_t*)VGA_MEMORY;

/*
Virtual screen buffers.

Each screen stores:
- its full VGA character buffer
- its cursor row
- its cursor column
*/
uint16_t screen_buffers[NUMBER_SCREENS][VGA_SIZE];
size_t screen_rows[NUMBER_SCREENS];
size_t screen_cols[NUMBER_SCREENS];

// Currently displayed virtual screen.
int current_screen = 0;

//Write one byte to an I/O port. Used to communicate directly with hardware devices.
static inline void outb(uint16_t port, uint8_t val) {
    asm volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

// Read one byte from an I/O port.
inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "dN"(port));
    return ret;
}

// Initialize the terminal. resets cursor position, sets default colors, clears the screen, updates the hardware cursor
void terminal_initialize(void) {
    terminal_row = 0;
    terminal_column = 0;
	// Light grey text on black background.
    terminal_color = vga_entry_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
	// Clear entire VGA screen.
    for (size_t y = 0; y < VGA_HEIGHT; y++)
        for (size_t x = 0; x < VGA_WIDTH; x++)
            terminal_buffer[y * VGA_WIDTH + x] = vga_entry(' ', terminal_color);
    // Synchronize hardware cursor.
    terminal_update_cursor(terminal_column, terminal_row);
}

// Print one character to the terminal.
void terminal_putchar(char c) {
    if (c == '\n') {
		// Write character at current cursor position.
        terminal_column = 0;
        if (++terminal_row >= VGA_HEIGHT)
            terminal_scroll();
    } else {
        terminal_putentryat(c, terminal_color, terminal_column, terminal_row);
		// Advance cursor.
        if (++terminal_column >= VGA_WIDTH) {
            terminal_column = 0;
			// Scroll if bottom reached.
            if (++terminal_row >= VGA_HEIGHT)
                terminal_scroll();
        }
    }
    terminal_update_cursor(terminal_column, terminal_row);
}

// Move the VGA hardware cursor.
void terminal_update_cursor(size_t x, size_t y)
{
	uint16_t pos = y * VGA_WIDTH + x;
	// Send low byte of cursor position.
	outb(0x3D4, 0x0F);
	outb(0x3D5, (uint8_t) (pos & 0xFF));
	// Send high byte of cursor position.
	outb(0x3D4, 0x0E);
	outb(0x3D5, (uint8_t) ((pos >> 8) & 0xFF));
}

// Write a raw buffer to the terminal.
void terminal_write(const char* data, size_t size) 
{
	for (size_t i = 0; i < size; i++)
		terminal_putchar(data[i]);
}

// Write a null-terminated string.
void terminal_writestring(const char* data) 
{
	terminal_write(data, ft_strlen(data));
}

// Scroll the terminal one line upward.
void terminal_scroll()
{
	// Move each row upward.
    for (int i = 0; i < VGA_HEIGHT - 1; i++)
        for (int m = 0; m < VGA_WIDTH; m++)
            terminal_buffer[i * VGA_WIDTH + m] = terminal_buffer[(i + 1) * VGA_WIDTH + m];
	// Clear last line.
    terminal_clear_row(VGA_HEIGHT - 1);
	// Keep cursor on last visible row.
	terminal_row = VGA_HEIGHT - 1;
}

// Change current text color.
void terminal_setcolor(uint8_t color) 
{
	terminal_color = color;
}

// Write one character directly at (x, y).
void terminal_putentryat(char c, uint8_t color, size_t x, size_t y) 
{
	const size_t index = y * VGA_WIDTH + x;
	terminal_buffer[index] = vga_entry(c, color);
}

// Clear one terminal row.
void terminal_clear_row(size_t row)
{
	const size_t start = row * VGA_WIDTH;
	for (size_t x = 0; x < VGA_WIDTH; x++)
	{
		terminal_buffer[start + x] = vga_entry(' ', terminal_color);
	}
}

// Initialize all virtual screens.
void init_screens(void)
{
    const char *prompt = "avocaDOS> ";

    for (int s = 0; s < NUMBER_SCREENS; s++)
    {
		// Clear screen buffer.
        for (size_t i = 0; i < VGA_SIZE; i++)
            screen_buffers[s][i] = vga_entry(' ', terminal_color);

        // Write prompt into screen buffer
        for (size_t i = 0; prompt[i]; i++)
            screen_buffers[s][i] = vga_entry(prompt[i], terminal_color);

        // Cursor starts after the prompt.
        screen_rows[s] = 0;
        screen_cols[s] = 10;
    }
}

// Switch between virtual screens.
void change_screen(int new_screen)
{
    // Prevent invalid screen index.
	if (new_screen < 0 || new_screen >= NUMBER_SCREENS)
		return;
    // Save current screen content.
	for (size_t i = 0; i < VGA_HEIGHT * VGA_WIDTH; i++)
		screen_buffers[current_screen][i] = terminal_buffer[i];
    // Save current cursor position.
	screen_rows[current_screen] = terminal_row;
	screen_cols[current_screen] = terminal_column;
    // Load target screen into VGA memory.
	for (size_t i = 0; i < VGA_HEIGHT * VGA_WIDTH; i++)
		terminal_buffer[i] = screen_buffers[new_screen][i];
    // Restore cursor position.
	terminal_row = screen_rows[new_screen];
	terminal_column = screen_cols[new_screen];
	current_screen = new_screen;
    // Update visible hardware cursor.
	terminal_update_cursor(terminal_column, terminal_row);
}