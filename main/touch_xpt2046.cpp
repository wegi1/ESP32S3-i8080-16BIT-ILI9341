#include "touch_xpt2046.hpp"
#include "gfx.hpp"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include <algorithm>
#include <stdio.h>

static const char *TAG = "XPT2046";
static spi_device_handle_t s_spi = NULL;

// Domyślna macierz (1:1 przed kalibracją)
static TouchCalibMatrix s_matrix = {1, 0, 0, 0, 1, 0, 1};

#define CMD_READ_X 0xD0
#define CMD_READ_Y 0x90
#define NVS_NAMESPACE "touch_cfg"

void touch_init(void)
{
    gpio_config_t pen_conf = {};
    pen_conf.pin_bit_mask = (1ULL << PIN_TOUCH_PEN);
    pen_conf.mode = GPIO_MODE_INPUT;
    pen_conf.pull_up_en = GPIO_PULLUP_ENABLE;
    gpio_config(&pen_conf);

    spi_bus_config_t buscfg = {};
    buscfg.mosi_io_num = PIN_TOUCH_MOSI;
    buscfg.miso_io_num = PIN_TOUCH_MISO;
    buscfg.sclk_io_num = PIN_TOUCH_SCK;
    buscfg.quadwp_io_num = -1;
    buscfg.quadhd_io_num = -1;
    buscfg.max_transfer_sz = 32;

    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_DISABLED));

    spi_device_interface_config_t devcfg = {};
    devcfg.clock_speed_hz = 2 * 1000 * 1000;
    devcfg.mode = 0;
    devcfg.spics_io_num = PIN_TOUCH_CS;
    devcfg.queue_size = 1;

    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &devcfg, &s_spi));

    uint16_t dummy_x, dummy_y;
    touch_read_raw(&dummy_x, &dummy_y);
}

bool touch_is_pressed(void)
{
    return gpio_get_level((gpio_num_t)PIN_TOUCH_PEN) == 0;
}

static uint16_t spi_read_channel(uint8_t cmd)
{
    uint8_t tx[3] = {cmd, 0x00, 0x00};
    uint8_t rx[3] = {0};

    spi_transaction_t t = {};
    t.length = 24;
    t.tx_buffer = tx;
    t.rx_buffer = rx;

    spi_device_polling_transmit(s_spi, &t);

    return ((uint16_t)rx[1] << 5) | (rx[2] >> 3);
}

bool touch_read_raw(uint16_t *raw_x, uint16_t *raw_y)
{
    if (!touch_is_pressed())
    {
        return false;
    }

    const int SAMPLES = 9;
    uint16_t buf_x[SAMPLES];
    uint16_t buf_y[SAMPLES];

    for (int i = 0; i < SAMPLES; i++)
    {
        if (!touch_is_pressed())
            return false;
        buf_x[i] = spi_read_channel(CMD_READ_X);
        buf_y[i] = spi_read_channel(CMD_READ_Y);
    }

    std::sort(buf_x, buf_x + SAMPLES);
    std::sort(buf_y, buf_y + SAMPLES);

    *raw_x = buf_x[SAMPLES / 2];
    *raw_y = buf_y[SAMPLES / 2];

    if (*raw_x < 50 || *raw_x > 4050 || *raw_y < 50 || *raw_y > 4050)
    {
        return false;
    }

    return true;
}

bool touch_read_calibrated(TouchPoint *pt)
{
    uint16_t rx, ry;
    if (!touch_read_raw(&rx, &ry))
    {
        return false;
    }

    if (s_matrix.Divider == 0)
    {
        pt->x = rx;
        pt->y = ry;
        return true;
    }

    int64_t x = ((s_matrix.An * rx) + (s_matrix.Bn * ry) + s_matrix.Cn) / s_matrix.Divider;
    int64_t y = ((s_matrix.Dn * rx) + (s_matrix.En * ry) + s_matrix.Fn) / s_matrix.Divider;

    if (x < 0)
        x = 0;
    if (x >= LCD_W)
        x = LCD_W - 1;
    if (y < 0)
        y = 0;
    if (y >= LCD_H)
        y = LCD_H - 1;

    pt->x = (int16_t)x;
    pt->y = (int16_t)y;
    return true;
}

static void draw_crosshair(int16_t x, int16_t y, uint16_t color)
{
    gfx_line(x - 10, y, x + 10, y, color);
    gfx_line(x, y - 10, x, y + 10, color);
    gfx_circle(x, y, 6, color);
}

void touch_run_calibration(void (*flush_cb)(void))
{
    TouchPoint scr[3] = {
        {(int16_t)(LCD_W * 15 / 100), (int16_t)(LCD_H * 15 / 100)},
        {(int16_t)(LCD_W * 85 / 100), (int16_t)(LCD_H * 50 / 100)},
        {(int16_t)(LCD_W * 50 / 100), (int16_t)(LCD_H * 85 / 100)}};
    TouchPoint raw[3];

    for (int i = 0; i < 3; i++)
    {
        gfx_clear(COL_BLACK);
        draw_crosshair(scr[i].x, scr[i].y, COL_RED);
        if (flush_cb)
            flush_cb();

        while (touch_is_pressed())
        {
            vTaskDelay(pdMS_TO_TICKS(20));
        }
        vTaskDelay(pdMS_TO_TICKS(150));

        uint16_t rx = 0, ry = 0;
        while (true)
        {
            if (touch_read_raw(&rx, &ry))
            {
                vTaskDelay(pdMS_TO_TICKS(50));
                if (touch_read_raw(&rx, &ry))
                {
                    raw[i].x = rx;
                    raw[i].y = ry;
                    break;
                }
            }
            vTaskDelay(pdMS_TO_TICKS(10));
        }

        draw_crosshair(scr[i].x, scr[i].y, COL_GREEN);
        if (flush_cb)
            flush_cb();
        vTaskDelay(pdMS_TO_TICKS(300));
    }

    int64_t x0 = raw[0].x, y0 = raw[0].y;
    int64_t x1 = raw[1].x, y1 = raw[1].y;
    int64_t x2 = raw[2].x, y2 = raw[2].y;

    int64_t xd0 = scr[0].x, yd0 = scr[0].y;
    int64_t xd1 = scr[1].x, yd1 = scr[1].y;
    int64_t xd2 = scr[2].x, yd2 = scr[2].y;

    s_matrix.Divider = ((x0 - x2) * (y1 - y2)) - ((x1 - x2) * (y0 - y2));

    if (s_matrix.Divider != 0)
    {
        s_matrix.An = ((xd0 - xd2) * (y1 - y2)) - ((xd1 - xd2) * (y0 - y2));
        s_matrix.Bn = ((x0 - x2) * (xd1 - xd2)) - ((xd0 - xd2) * (x1 - x2));
        s_matrix.Cn = (y0 * ((x2 * xd1) - (x1 * xd2))) +
                      (y1 * ((x0 * xd2) - (x2 * xd0))) +
                      (y2 * ((x1 * xd0) - (x0 * xd1)));

        s_matrix.Dn = ((yd0 - yd2) * (y1 - y2)) - ((yd1 - yd2) * (y0 - y2));
        s_matrix.En = ((x0 - x2) * (yd1 - yd2)) - ((yd0 - yd2) * (x1 - x2));
        s_matrix.Fn = (y0 * ((x2 * yd1) - (x1 * yd2))) +
                      (y1 * ((x0 * yd2) - (x2 * yd0))) +
                      (y2 * ((x1 * yd0) - (x0 * yd1)));
    }
}

TouchCalibMatrix touch_get_matrix(void) { return s_matrix; }
void touch_set_matrix(const TouchCalibMatrix &m) { s_matrix = m; }

// --- OBSŁUGA PAMIĘCI NIEULOTNEJ NVS ---

static void make_nvs_key(char *buf, size_t len)
{
    snprintf(buf, len, "cal_%ux%u", (unsigned)LCD_W, (unsigned)LCD_H);
}

bool touch_save_calib_nvs(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Blad otwarcia NVS do zapisu: %s", esp_err_to_name(err));
        return false;
    }

    char key[16];
    make_nvs_key(key, sizeof(key));

    err = nvs_set_blob(handle, key, &s_matrix, sizeof(TouchCalibMatrix));
    if (err == ESP_OK)
    {
        err = nvs_commit(handle);
    }
    nvs_close(handle);

    if (err == ESP_OK)
    {
        ESP_LOGI(TAG, "Zapisano kalibracje w NVS pod kluczem '%s'", key);
        return true;
    }
    return false;
}

bool touch_load_calib_nvs(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);
    if (err != ESP_OK)
    {
        return false; // Brak przestrzeni nazw = pierwszy start
    }

    char key[16];
    make_nvs_key(key, sizeof(key));

    size_t required_size = sizeof(TouchCalibMatrix);
    TouchCalibMatrix loaded;
    err = nvs_get_blob(handle, key, &loaded, &required_size);
    nvs_close(handle);

    if (err == ESP_OK && required_size == sizeof(TouchCalibMatrix) && loaded.Divider != 0)
    {
        s_matrix = loaded;
        ESP_LOGI(TAG, "Wczytano kalibracje z NVS ('%s')", key);
        return true;
    }

    ESP_LOGW(TAG, "Brak zapisanej kalibracji dla '%s'", key);
    return false;
}

void touch_clear_calib_nvs(void)
{
    nvs_handle_t handle;
    if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle) == ESP_OK)
    {
        nvs_erase_all(handle);
        nvs_commit(handle);
        nvs_close(handle);
        ESP_LOGI(TAG, "Wyczyszczono dane kalibracji w NVS");
    }
}
