/*
 * demos.c
 *
 *  Created on: 03.10.2019
 *      Author: bolo
 */

//-------------------------
#include "demos.hpp"
#include "gfx.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_random.h"

static void (*s_flush)(void) = nullptr;

static inline void present_frame(void)
{
    if (s_flush)
        s_flush();
}

static inline void delay_ms(uint32_t ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}

void demos_init(uint16_t *fb, void (*flush_cb)(void))
{
    gfx_init(fb);
    s_flush = flush_cb;
}
//==============================
static void demo_01(void);
static void demo_02(void);
static void demo_03(void);
static void demo_04(void);
static void demo_05(void);
static void demo_06(void);
static void demo_07(void);
static void demo_08(void);
static void demo_09(void);
static void demo_10(void);
static void demo_11(void);
static void demo_12(void);
static void demo_13(void);
//==============================
void start_demos(void)
{
    lcd_set_rotation(1);
    demo_01();
    demo_02();
    demo_03();
    demo_04();
    lcd_set_rotation(1);
    demo_05();
    lcd_set_rotation(5);
    demo_06();
    demo_07();
    demo_08();
    demo_09();
    demo_10();
    lcd_set_rotation(1);
    // demo_11();
    demo_12();
    demo_13();
}
//------------------------------
static void demo_11(void)
{
    int16_t r = 116, x0 = r, y0 = LCD_H / 2;
    gfx_clear(COL_BLACK);

    while (x0 < LCD_W - r - 1)
    {
        gfx_fill_circle(x0, y0, r, COL_BLACK);
        x0++;
        gfx_fill_circle(x0, y0, r, COL_RED);
        present_frame();
    }
    while (x0 > r + 1)
    {
        gfx_fill_circle(x0, y0, r, COL_BLACK);
        x0--;
        gfx_fill_circle(x0, y0, r, COL_RED);
        present_frame();
    }

    delay_ms(500);
}

static void demo_12(void)
{
    int16_t r = 45, x0 = r, y0 = r;
    uint8_t mv = 0;
    gfx_clear(COL_BLACK);
    for (uint16_t cnt = 0; cnt < 200; cnt++)
    {
        gfx_fill_circle(x0, y0, r, COL_BLACK);
        if (mv == 0)
        {
            if (x0 < LCD_W - r - 1 && y0 < LCD_H - r - 1)
            {
                x0++;
                y0++;
            }
            else
                mv = (x0 >= LCD_W - r - 1) ? 3 : 1;
        }
        else if (mv == 1)
        {
            if (x0 < LCD_W - r - 1 && y0 > r + 1)
            {
                x0++;
                y0--;
            }
            else
                mv = (x0 >= LCD_W - r - 1) ? 2 : 0;
        }
        else if (mv == 2)
        {
            if (x0 > r + 1 && y0 > r + 1)
            {
                x0--;
                y0--;
            }
            else
                mv = (x0 <= r + 1) ? 1 : 3;
        }
        else
        {
            if (x0 > r + 1 && y0 < LCD_H - r - 1)
            {
                x0--;
                y0++;
            }
            else
                mv = (x0 <= r + 1) ? 0 : 2;
        }
        gfx_fill_circle(x0, y0, r, COL_BLUE);
        present_frame();
    }
    delay_ms(500);
}

static void demo_13(void)
{
    gfx_clear(COL_BLUE);
    present_frame();
    delay_ms(100);
}
//------------------------------
static void demo_09(void)
{
    gfx_clear(COL_BLACK);
    for (uint16_t i = 0; i < 100; i++)
    {
        gfx_rect(esp_random() % LCD_W, esp_random() % LCD_H,
                 esp_random() % LCD_W, esp_random() % LCD_H, gfx_rand_color());
        present_frame();
    }
    delay_ms(1000);
}

static void demo_10(void)
{
    gfx_clear(COL_BLACK);
    for (uint16_t i = 0; i < 2500; i++)
    {
        gfx_fill_circle(30 + (esp_random() % (LCD_W - 60)),
                        30 + (esp_random() % (LCD_H - 60)),
                        esp_random() % 45, gfx_rand_color());
        if ((i % 15) == 0)
            present_frame();
    }
    present_frame();
    delay_ms(1000);
}
//------------------------------
static void demo_07(void)
{
    int16_t sz = 80, x0 = 0, y0 = 0, x1 = sz, y1 = sz;
    uint8_t mv = 0;
    gfx_clear(COL_BLACK);
    gfx_fill_rect(x0, y0, x1, y1, COL_RED);
    for (uint16_t cnt = 0; cnt < 200; cnt++)
    {
        gfx_fill_rect(x0, y0, x1, y1, COL_BLACK);
        if (mv == 0)
        {
            if (x1 < LCD_W - 1 && y1 < LCD_H - 1)
            {
                x0++;
                x1++;
                y0++;
                y1++;
            }
            else
                mv = (x1 >= LCD_W - 1) ? 3 : 1;
        }
        else if (mv == 1)
        {
            if (x1 < LCD_W - 1 && y0 > 0)
            {
                x0++;
                x1++;
                y0--;
                y1--;
            }
            else
                mv = (x1 >= LCD_W - 1) ? 2 : 0;
        }
        else if (mv == 2)
        {
            if (x0 > 0 && y0 > 0)
            {
                x0--;
                x1--;
                y0--;
                y1--;
            }
            else
                mv = (x0 <= 0) ? 1 : 3;
        }
        else
        {
            if (x0 > 0 && y1 < LCD_H - 1)
            {
                x0--;
                x1--;
                y0++;
                y1++;
            }
            else
                mv = (x0 <= 0) ? 0 : 2;
        }
        gfx_fill_rect(x0, y0, x1, y1, COL_RED);
        present_frame();
    }
}

static void demo_08(void)
{
    gfx_clear(COL_BLACK);
    int16_t x0 = 0, y0 = 0, x1 = 4, y1 = LCD_H - 1;
    while (y0 < LCD_H - 1)
    {
        gfx_line(x0, y0, x1, y1, COL_BLUE);
        y0 += 8;
        x1 += 6;
        present_frame();
    }
    x0 = LCD_W - 1;
    y0 = LCD_H - 1;
    x1 = LCD_W - 5;
    y1 = 0;
    while (y0 > 0)
    {
        gfx_line(x0, y0, x1, y1, COL_BLUE);
        y0 -= 8;
        x1 -= 6;
        present_frame();
    }
    x0 = 0;
    y0 = LCD_H - 1;
    x1 = 4;
    y1 = 0;
    while (y0 > 0)
    {
        gfx_line(x0, y0, x1, y1, COL_RED);
        y0 -= 8;
        x1 += 6;
        present_frame();
    }
    x0 = LCD_W - 1;
    y0 = 0;
    x1 = LCD_W - 5;
    y1 = LCD_H - 1;
    while (y0 < LCD_H - 1)
    {
        gfx_line(x0, y0, x1, y1, COL_RED);
        y0 += 8;
        x1 -= 6;
        present_frame();
    }
    delay_ms(1000);
}
//------------------------------
static void demo_04(void)
{
    gfx_clear(COL_BLACK);
    for (uint32_t i = 0; i < 1500; i++)
    {
        gfx_circle(20 + (esp_random() % (LCD_W - 40)),
                   20 + (esp_random() % (LCD_H - 40)),
                   esp_random() % 20, gfx_rand_color());
        if ((i % 12) == 0)
            present_frame();
    }
    present_frame();
    delay_ms(500);
}

static void demo_05(void)
{
    gfx_clear(COL_BLACK);
    for (int16_t y = 0; y < LCD_H; y++)
    {
        gfx_line(0, y, LCD_W - 1, y, gfx_rand_color());
    }
    present_frame();
    delay_ms(500);

    for (int16_t x = 0; x < LCD_W; x++)
    {
        gfx_line(x, 0, x, LCD_H - 1, gfx_rand_color());
    }
    present_frame();
    delay_ms(500);

    int16_t x0 = 0, x1 = LCD_W - 1, y0 = 0, y1 = LCD_H - 1;
    for (int16_t i = 0; i < LCD_W / 2; i++)
    {
        gfx_rect(x0++, y0++, x1--, y1--, gfx_rand_color());
    }
    present_frame();
    delay_ms(500);
}

static void demo_06(void)
{
    for (uint32_t i = 0; i < 2000; i++)
    {
        gfx_fill_rect(esp_random() % LCD_W, esp_random() % LCD_H,
                      esp_random() % LCD_W, esp_random() % LCD_H, gfx_rand_color());
        if ((i % 15) == 0)
            present_frame();
    }
    delay_ms(500);
}
//------------------------------
static void demo_01(void)
{
    gfx_clear(COL_RED);
    present_frame();
    delay_ms(1000);
}

static void demo_02(void)
{
    gfx_clear(COL_BLACK);
    for (uint32_t i = 0; i < 15000; i++)
    {
        gfx_pixel(esp_random() % LCD_W, esp_random() % LCD_H, gfx_rand_color());
        if ((i % 150) == 0)
            present_frame();
    }
    present_frame();
    delay_ms(500);
}

static void demo_03(void)
{
    gfx_clear(COL_BLACK);
    for (uint32_t i = 0; i < 1000; i++)
    {
        gfx_line(esp_random() % LCD_W, esp_random() % LCD_H,
                 esp_random() % LCD_W, esp_random() % LCD_H, gfx_rand_color());
        if ((i % 8) == 0)
            present_frame();
    }
    present_frame();
    delay_ms(500);
}
//-----------------------------------
