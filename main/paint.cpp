#include "paint.hpp"
#include "gfx.hpp"
#include "touch_xpt2046.hpp"
#include <stdlib.h>

#define TOOLBAR_H 32

#define COL_YELLOW 0xFFE0
#define COL_DARK 0x2104

// 4 konkretne kolory (bez białego i cyjanu)
static const uint16_t palette[] = {
    COL_RED, COL_GREEN, COL_BLUE, COL_YELLOW};
static const int NUM_COLORS = sizeof(palette) / sizeof(palette[0]);
static const int16_t brush_sizes[] = {1, 3, 6};
static const int NUM_BRUSHES = 3;

static uint16_t cur_color = COL_YELLOW; // Domyślny kolor startowy
static int16_t cur_radius = 3;
static bool was_pressed = false;
static TouchPoint last_pt = {0, 0};

static void paint_draw_toolbar(void)
{
    gfx_fill_rect(0, 0, LCD_W - 1, TOOLBAR_H - 1, COL_DARK);
    gfx_line(0, TOOLBAR_H, LCD_W - 1, TOOLBAR_H, COL_WHITE);

    // 9 szerokich slotów: 4 kolory + 3 grubości + 1 CLR + 1 EXIT
    const int TOTAL_SLOTS = 9;
    int16_t btn_w = LCD_W / TOTAL_SLOTS;

    // 1. Paleta kolorów (sloty 0..3)
    for (int i = 0; i < NUM_COLORS; i++)
    {
        int16_t x0 = i * btn_w + 2;
        int16_t x1 = (i + 1) * btn_w - 2;
        gfx_fill_rect(x0, 3, x1, TOOLBAR_H - 4, palette[i]);
        if (palette[i] == cur_color)
        {
            gfx_rect(x0 - 1, 2, x1 + 1, TOOLBAR_H - 3, COL_WHITE);
        }
    }

    // 2. Wybór grubości pędzla (sloty 4..6)
    for (int i = 0; i < NUM_BRUSHES; i++)
    {
        int16_t slot = NUM_COLORS + i;
        int16_t cx = slot * btn_w + (btn_w / 2);
        int16_t cy = TOOLBAR_H / 2;
        if (brush_sizes[i] == cur_radius)
        {
            gfx_rect(slot * btn_w + 1, 2, (slot + 1) * btn_w - 1, TOOLBAR_H - 3, COL_YELLOW);
        }
        gfx_fill_circle(cx, cy, brush_sizes[i], COL_WHITE);
    }

    // 3. Przycisk CLR (slot 7 - czerwony z białym krzyżykiem X)
    int16_t clr_x0 = 7 * btn_w + 2;
    int16_t clr_x1 = 8 * btn_w - 2;
    gfx_fill_rect(clr_x0, 3, clr_x1, TOOLBAR_H - 4, COL_RED);
    gfx_line(clr_x0 + 4, 7, clr_x1 - 4, TOOLBAR_H - 8, COL_WHITE);
    gfx_line(clr_x1 - 4, 7, clr_x0 + 4, TOOLBAR_H - 8, COL_WHITE);

    // 4. Przycisk EXIT (slot 8 - niebieski z wyraźną białą strzałką w lewo)
    int16_t exit_x0 = 8 * btn_w + 2;
    int16_t exit_x1 = LCD_W - 2;
    int16_t mid_y = TOOLBAR_H / 2;
    gfx_fill_rect(exit_x0, 3, exit_x1, TOOLBAR_H - 4, COL_BLUE);
    gfx_line(exit_x0 + 4, mid_y, exit_x1 - 4, mid_y, COL_WHITE);
    gfx_line(exit_x0 + 4, mid_y, exit_x0 + 10, mid_y - 6, COL_WHITE);
    gfx_line(exit_x0 + 4, mid_y, exit_x0 + 10, mid_y + 6, COL_WHITE);
}

static void paint_clear_canvas(void)
{
    gfx_fill_rect(0, TOOLBAR_H + 1, LCD_W - 1, LCD_H - 1, COL_BLACK);
}

void paint_init(void)
{
    gfx_clear(COL_BLACK);
    paint_draw_toolbar();
    was_pressed = true;
}

static void draw_smooth_stroke(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    int steps = (dx > dy) ? dx : dy;

    if (steps == 0)
    {
        if (y0 > TOOLBAR_H + cur_radius)
        {
            gfx_fill_circle(x0, y0, cur_radius, cur_color);
        }
        return;
    }

    for (int i = 0; i <= steps; i++)
    {
        int16_t x = x0 + (x1 - x0) * i / steps;
        int16_t y = y0 + (y1 - y0) * i / steps;
        if (y > TOOLBAR_H + cur_radius)
        {
            gfx_fill_circle(x, y, cur_radius, cur_color);
        }
    }
}

bool paint_step(void)
{
    TouchPoint pt;
    if (!touch_read_calibrated(&pt))
    {
        was_pressed = false;
        return true;
    }

    if (pt.y <= TOOLBAR_H)
    {
        if (!was_pressed)
        {
            const int TOTAL_SLOTS = 9;
            int16_t btn_w = LCD_W / TOTAL_SLOTS;
            int slot = pt.x / btn_w;

            if (slot < NUM_COLORS)
            {
                cur_color = palette[slot];
                paint_draw_toolbar();
            }
            else if (slot < NUM_COLORS + NUM_BRUSHES)
            {
                cur_radius = brush_sizes[slot - NUM_COLORS];
                paint_draw_toolbar();
            }
            else if (slot == 7)
            {
                paint_clear_canvas();
            }
            else if (slot >= 8)
            {
                return false; // Kliknięto EXIT
            }
        }
        was_pressed = true;
        return true;
    }

    if (!was_pressed)
    {
        draw_smooth_stroke(pt.x, pt.y, pt.x, pt.y);
    }
    else
    {
        draw_smooth_stroke(last_pt.x, last_pt.y, pt.x, pt.y);
    }

    last_pt = pt;
    was_pressed = true;
    return true;
}
