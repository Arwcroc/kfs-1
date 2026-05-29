// include/kernel/keyboard.h
#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdint.h>
#include <stdbool.h>

#define KEY_CTRL_PRESS   0x1D
#define KEY_CTRL_RELEASE 0x9D
#define KEY_1            0x02
#define KEY_2            0x03
#define KEY_3            0x04

void handle_key(uint8_t scancode);

#endif