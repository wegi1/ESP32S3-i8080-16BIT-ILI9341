#pragma once

#include <stdint.h>
#include <stdbool.h>

// Piny zgodne z PCB
#define PIN_TOUCH_PEN 1
#define PIN_TOUCH_SCK 2
#define PIN_TOUCH_MOSI 45
#define PIN_TOUCH_MISO 47
#define PIN_TOUCH_CS 48

struct TouchPoint
{
    int16_t x;
    int16_t y;
};

// Macierz kalibracji Carlosa Vidalesa (arytmetyka stałoprzecinkowa)
struct TouchCalibMatrix
{
    int64_t An, Bn, Cn;
    int64_t Dn, En, Fn;
    int64_t Divider;
};

void touch_init(void);
bool touch_is_pressed(void);
bool touch_read_raw(uint16_t *raw_x, uint16_t *raw_y);
bool touch_read_calibrated(TouchPoint *pt);

// Kalibracja 3-punktowa
void touch_run_calibration(void (*flush_cb)(void));
TouchCalibMatrix touch_get_matrix(void);
void touch_set_matrix(const TouchCalibMatrix &m);

// Obsługa pamięci nieulotnej NVS (klucz powiązany z aktualnym LCD_W x LCD_H)
bool touch_load_calib_nvs(void);
bool touch_save_calib_nvs(void);
void touch_clear_calib_nvs(void);
