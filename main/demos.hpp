#pragma once
#include <stdint.h>

extern void lcd_set_rotation(uint8_t mode);

void demos_init(uint16_t *fb, void (*flush_cb)(void));
void start_demos(void);
