/*
 * GFX.c
 *
 *  Created on: 10.09.2019
 *      Author: bolo
 */

#include "gfx.hpp"
#include "esp_random.h"
#include <stdlib.h>

static uint16_t *s_fb = nullptr;

static inline void swap_i16(int16_t &a, int16_t &b)
{
    int16_t t = a;
    a = b;
    b = t;
}

void gfx_init(uint16_t *fb)
{
    s_fb = fb;
}

uint16_t gfx_rand_color(void)
{
    return (uint16_t)(esp_random() & 0xFFFF);
}

void gfx_clear(uint16_t color)
{
    for (uint32_t i = 0; i < (LCD_W * LCD_H); i++)
    {
        s_fb[i] = color;
    }
}

void gfx_pixel(int16_t x, int16_t y, uint16_t color)
{
    if ((uint16_t)x < LCD_W && (uint16_t)y < LCD_H)
    {
        s_fb[y * LCD_W + x] = color;
    }
}

void gfx_line(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color)
{
    if (y1 == y2 || x1 == x2)
    {
        gfx_fill_rect(x1, y1, x2, y2, color);
        return;
    }

    bool steep = abs(y2 - y1) > abs(x2 - x1);
    if (steep)
    {
        swap_i16(x1, y1);
        swap_i16(x2, y2);
    }
    if (x1 > x2)
    {
        swap_i16(x1, x2);
        swap_i16(y1, y2);
    }

    int16_t dx = x2 - x1;
    int16_t dy = abs(y2 - y1);
    int16_t err = dx / 2;
    int16_t ystep = (y1 < y2) ? 1 : -1;

    for (; x1 <= x2; x1++)
    {
        if (steep)
            gfx_pixel(y1, x1, color);
        else
            gfx_pixel(x1, y1, color);
        err -= dy;
        if (err < 0)
        {
            y1 += ystep;
            err += dx;
        }
    }
}
/*--------------------------------------------------------------------*/
void gfx_circle(int16_t cx, int16_t cy, int16_t rad, uint16_t col)
{
    int16_t u = 0, v = rad, d = 3 - (rad << 1);
    while (u <= v)
    {
        gfx_pixel(cx + u, cy - v, col);
        gfx_pixel(cx + v, cy - u, col);
        gfx_pixel(cx + v, cy + u, col);
        gfx_pixel(cx + u, cy + v, col);
        gfx_pixel(cx - u, cy + v, col);
        gfx_pixel(cx - v, cy + u, col);
        gfx_pixel(cx - u, cy - v, col);
        gfx_pixel(cx - v, cy - u, col);
        u++;
        d += (d < 0) ? (4 * u + 6) : (10 + 4 * (u - v--));
    }
}
//==============================================================================
void gfx_fill_rect(int16_t ax, int16_t ay, int16_t bx, int16_t by, uint16_t col)
{
    if (ax > bx)
        swap_i16(ax, bx);
    if (ay > by)
        swap_i16(ay, by);
    if (bx < 0 || by < 0 || ax >= LCD_W || ay >= LCD_H)
        return;
    if (ax < 0)
        ax = 0;
    if (ay < 0)
        ay = 0;
    if (bx >= LCD_W)
        bx = LCD_W - 1;
    if (by >= LCD_H)
        by = LCD_H - 1;
    for (int16_t row = ay; row <= by; row++)
    {
        uint16_t *dst = &s_fb[row * LCD_W + ax];
        for (int16_t n = bx - ax + 1; n > 0; n--)
            *dst++ = col;
    }
}
//==============================================================================
void gfx_rect(int16_t ax, int16_t ay, int16_t bx, int16_t by, uint16_t col)
{
    gfx_line(ax, ay, bx, ay, col);
    gfx_line(ax, by, bx, by, col);
    gfx_line(ax, ay, ax, by, col);
    gfx_line(bx, ay, bx, by, col);
}
//==============================================================================
void gfx_fill_circle(int16_t cx, int16_t cy, int16_t rad, uint16_t col)
{
    if (rad <= 0)
    {
        gfx_pixel(cx, cy, col);
        return;
    }
    int16_t f = 1 - rad, ddx = 1, ddy = -2 * rad, u = 0, v = rad;
    gfx_fill_rect(cx, cy - rad, cx, cy + rad, col);
    while (u < v)
    {
        if (f >= 0)
        {
            v--;
            ddy += 2;
            f += ddy;
        }
        u++;
        ddx += 2;
        f += ddx;
        gfx_fill_rect(cx + u, cy - v, cx + u, cy + v, col);
        gfx_fill_rect(cx - u, cy - v, cx - u, cy + v, col);
        gfx_fill_rect(cx + v, cy - u, cx + v, cy + u, col);
        gfx_fill_rect(cx - v, cy - u, cx - v, cy + u, col);
    }
}
//==============================================================================
uint16_t LCD_W = 240;
uint16_t LCD_H = 320;

void gfx_set_size(uint16_t w, uint16_t h)
{
    LCD_W = w;
    LCD_H = h;
}
//==============================================================================

//==============================================================================
