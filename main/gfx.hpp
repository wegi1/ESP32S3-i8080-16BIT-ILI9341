#pragma once
#include <stdint.h>

extern uint16_t LCD_W;
extern uint16_t LCD_H;

#define COL_BLACK 0x0000
#define COL_WHITE 0xFFFF
#define COL_RED 0xF800
#define COL_GREEN 0x07E0
#define COL_BLUE 0x001F

void gfx_init(uint16_t *fb);
uint16_t gfx_rand_color(void);
void gfx_clear(uint16_t color);
void gfx_pixel(int16_t x, int16_t y, uint16_t color);
void gfx_line(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color);
void gfx_rect(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
void gfx_fill_rect(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
void gfx_circle(int16_t x0, int16_t y0, int16_t r, uint16_t color);
void gfx_fill_circle(int16_t x0, int16_t y0, int16_t r, uint16_t color);
void gfx_set_size(uint16_t w, uint16_t h);