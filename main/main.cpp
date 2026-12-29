#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "esp_lcd_panel_io.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "vectordotsball.hpp"
#include "demos.hpp"
#include "soc/gpio_struct.h"
#include "esp_rom_sys.h"
#include "soc/gpio_sig_map.h"
#include "gfx.hpp"
#include "rom/cache.h"
#include "touch_xpt2046.hpp"
#include "paint.hpp"
#include "nvs_flash.h"

//------------------------------------------
static const char *TAG = "ILI9341_16BIT";

#define LCD_H_RES 240
#define LCD_V_RES 320
#define LCD_PIXEL_CLOCK (16 * 1000 * 1000)

// Piny sterujące (zgodne z wcześniejszą rozpiską 34-pin)
#define PIN_LCD_WR GPIO_NUM_38
#define PIN_LCD_DC GPIO_NUM_39
#define PIN_LCD_CS GPIO_NUM_40
#define PIN_LCD_RST GPIO_NUM_41
#define PIN_LCD_BL GPIO_NUM_42
#define PIN_LCD_RD GPIO_NUM_3
//------------------------------------------
static void nothing_to_DO(void);
//------------------------------------------
// Magistrala danych 16-bit (DB0..DB15)
static const int data_gpio_nums[16] = {
    4, 5, 6, 7, 15, 16, 17, 18,  // DB0 - DB7
    8, 9, 10, 11, 12, 13, 14, 21 // DB8 - DB15
};

static SemaphoreHandle_t trans_done_sem = NULL;
static esp_lcd_panel_io_handle_t s_io = NULL;
static uint16_t *s_fb_ptr = NULL;

//==========================================================================
static const uint8_t ili_init[] = {
    0xCF, 3, 0x00, 0xC1, 0x30,
    0xED, 4, 0x64, 0x03, 0x12, 0x81,
    0xE8, 3, 0x85, 0x10, 0x7A,
    0xCB, 5, 0x39, 0x2C, 0x00, 0x34, 0x02,
    0xF7, 1, 0x20,
    0xEA, 2, 0x00, 0x00,
    0xC0, 1, 0x1B,
    0xC1, 1, 0x01,
    0xC5, 2, 0x30, 0x30,
    0xC7, 1, 0xB7,
    0xB6, 2, 0x0A, 0xA2,
    0xF2, 1, 0x00,
    0x26, 1, 0x01,
    0xE0, 15, 0x0F, 0x2A, 0x28, 0x08, 0x0E, 0x08, 0x54, 0xA9, 0x43, 0x0A, 0x0F, 0x00, 0x00, 0x00, 0x00,
    0xE1, 15, 0x00, 0x15, 0x17, 0x07, 0x11, 0x06, 0x2B, 0x56, 0x3C, 0x05, 0x10, 0x0F, 0x3F, 0x3F, 0x0F,
    0x36, 1, 0x48,
    0x3A, 1, 0x55,
    0x2A, 4, 0x00, 0x00, 0x00, 0xEF,
    0x2B, 4, 0x00, 0x00, 0x01, 0x3F,
    0x11, 120,
    0x29, 0,
    0xB1, 2, 0x01, 0x12,
    0x00};
//-------------
static uint16_t cur_w = 240, cur_h = 320;
static uint8_t cur_orient = 5, alt_orient = 4, port_orient = 5, port_alt = 4;
static const uint8_t madctl_lut[8] = {0x68, 0xE8, 0xA8, 0x28, 0x08, 0x48, 0x88, 0xC8};
//==========================================================================
// Callback wywoływany przez GDMA po zakończeniu wysyłania bloku do GRAM
static bool IRAM_ATTR on_color_trans_done(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_io_event_data_t *edata, void *user_ctx)
{
    BaseType_t high_task_awoken = pdFALSE;
    xSemaphoreGiveFromISR(trans_done_sem, &high_task_awoken);
    return high_task_awoken == pdTRUE;
}
//============================================================================
void lcd_set_rotation(uint8_t mode)
{
    mode &= 7;
    cur_orient = mode;
    cur_w = (mode < 4) ? 320 : 240;
    cur_h = (mode < 4) ? 240 : 320;
    alt_orient = (mode & 3) ? 0 : 1;
    port_orient = (mode & 3) ? 7 : 5;
    port_alt = (mode & 3) ? 5 : 7;
    uint8_t hi_w = (cur_w - 1) >> 8, lo_w = (cur_w - 1) & 0xFF, hi_h = (cur_h - 1) >> 8, lo_h = (cur_h - 1) & 0xFF;
    esp_lcd_panel_io_tx_param(s_io, 0x36, &madctl_lut[mode], 1);
    esp_lcd_panel_io_tx_param(s_io, 0x2A, (uint8_t[]){0, 0, hi_w, lo_w}, 4);
    esp_lcd_panel_io_tx_param(s_io, 0x2B, (uint8_t[]){0, 0, hi_h, lo_h}, 4);
    gfx_set_size(cur_w, cur_h);
}
//=========================================================================================================================
static uint16_t get_scanline(esp_lcd_panel_io_handle_t io)
{
    constexpr uint32_t D0_D7_MASK = (0x0FUL << 4) | (0x0FUL << 15);
    constexpr uint32_t RD_MASK = (1UL << 3);

    // 1. Wyślij komendę 0x45 (Get Scanline) przez kontroler i80
    esp_lcd_panel_io_tx_param(io, 0x45, NULL, 0);

    // 2. Jednym zapisem do rejestru przełącz D0..D7 na wejście (odłącz wyjścia i80)
    GPIO.enable_w1tc = D0_D7_MASK;

    // 3. 3 takty na pinie RD (dummy, MSB, LSB) z zachowaniem tRDL > 60 ns i tRDH > 100 ns
    uint8_t raw[3];
    for (int b = 0; b < 3; b++)
    {
        GPIO.out_w1tc = RD_MASK; // RD = 0
        for (int n = 0; n < 25; n++)
        {
            __asm volatile("NOP");
        } // ~120-150 ns (> 60 ns tRDL)
        uint32_t in = GPIO.in;
        raw[b] = ((in >> 4) & 0x0F) | (((in >> 15) & 0x0F) << 4);
        GPIO.out_w1ts = RD_MASK; // RD = 1
        for (int n = 0; n < 35; n++)
        {
            __asm volatile("NOP");
        } // ~160-200 ns (> 100 ns tRDH)
    }

    // 4. Jednym zapisem do rejestru oddaj D0..D7 z powrotem pod kontroler LCD i80
    GPIO.enable_w1ts = D0_D7_MASK;

    return ((uint16_t)(raw[1] & 0x01) << 8) | raw[2];
}
//=================================================================================
static void flush_lcd(void)
{
    while (get_scanline(s_io) > 300)
    {
        __asm volatile("NOP");
    }
    while (get_scanline(s_io) <= 310)
    {
        __asm volatile("NOP");
    }
    Cache_WriteBack_All();
    esp_lcd_panel_io_tx_color(s_io, 0x2C, s_fb_ptr, LCD_H_RES * LCD_V_RES * sizeof(uint16_t));
    xSemaphoreTake(trans_done_sem, portMAX_DELAY);
}
//=========================================================================================================================
extern "C" void app_main(void)
{
    trans_done_sem = xSemaphoreCreateBinary();
    nothing_to_DO();
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    gpio_reset_pin(PIN_LCD_RD);
    gpio_set_direction(PIN_LCD_RD, GPIO_MODE_OUTPUT);
    gpio_set_level(PIN_LCD_RD, 1);

    gpio_reset_pin(PIN_LCD_CS);
    gpio_set_direction(PIN_LCD_CS, GPIO_MODE_OUTPUT);
    gpio_set_level(PIN_LCD_CS, 0);

    // 1. Włączenie podświetlenia (GPIO HIGH)
    gpio_config_t bk_gpio_config = {};
    bk_gpio_config.pin_bit_mask = 1ULL << PIN_LCD_BL;
    bk_gpio_config.mode = GPIO_MODE_OUTPUT;
    ESP_ERROR_CHECK(gpio_config(&bk_gpio_config));
    gpio_set_level(PIN_LCD_BL, 0);

    // 2. Konfiguracja sprzętowej szyny równoległej i8080 (16-bit)
    esp_lcd_i80_bus_handle_t i80_bus = NULL;
    esp_lcd_i80_bus_config_t bus_config = {};
    bus_config.dc_gpio_num = PIN_LCD_DC;
    bus_config.wr_gpio_num = PIN_LCD_WR;
    bus_config.clk_src = LCD_CLK_SRC_DEFAULT;
    bus_config.bus_width = 16;
    bus_config.max_transfer_bytes = LCD_H_RES * LCD_V_RES * sizeof(uint16_t);
    bus_config.psram_trans_align = 64;
    bus_config.sram_trans_align = 4;
    memcpy(bus_config.data_gpio_nums, data_gpio_nums, sizeof(data_gpio_nums));
    ESP_ERROR_CHECK(esp_lcd_new_i80_bus(&bus_config, &i80_bus));
    for (int i = 0; i < 8; i++)
    {
        int pin = data_gpio_nums[i];
        gpio_input_enable((gpio_num_t)pin);
        GPIO.func_out_sel_cfg[pin].oen_sel = 1;
    }
    GPIO.enable_w1ts = (0x0FUL << 4) | (0x0FUL << 15);

    // 3. Konfiguracja protokołu panelu IO na szynie i8080
    esp_lcd_panel_io_handle_t io_handle = NULL;
    esp_lcd_panel_io_i80_config_t io_config = {};
    io_config.cs_gpio_num = -1;
    io_config.pclk_hz = LCD_PIXEL_CLOCK;
    io_config.trans_queue_depth = 4;
    io_config.on_color_trans_done = on_color_trans_done;
    io_config.user_ctx = NULL;
    io_config.lcd_cmd_bits = 8;
    io_config.lcd_param_bits = 8;
    io_config.dc_levels.dc_idle_level = 0;
    io_config.dc_levels.dc_cmd_level = 0;
    io_config.dc_levels.dc_dummy_level = 0;
    io_config.dc_levels.dc_data_level = 1;
    io_config.flags.swap_color_bytes = false;
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_i80(i80_bus, &io_config, &io_handle));

    // Sprzętowy reset LCD na PIN_LCD_RST (GPIO41)
    gpio_set_direction(PIN_LCD_RST, GPIO_MODE_OUTPUT);
    gpio_set_level(PIN_LCD_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(20));
    gpio_set_level(PIN_LCD_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(120));

    for (size_t i = 0; ili_init[i] != 0;)
    {
        uint8_t cmd = ili_init[i];
        uint8_t len = ili_init[i + 1];
        i += 2;
        if (len > 15)
        {
            esp_lcd_panel_io_tx_param(io_handle, cmd, NULL, 0);
            vTaskDelay(pdMS_TO_TICKS(len));
        }
        else
        {
            esp_lcd_panel_io_tx_param(io_handle, cmd, len ? &ili_init[i] : NULL, len);
            i += len;
        }
    }

    // 5. Alokacja bufora pełnej klatki 320x240 w wewnętrznym SRAM (153.6 KB)
    size_t fb_size = LCD_H_RES * LCD_V_RES * sizeof(uint16_t);
    // uint16_t *fb = (uint16_t *)heap_caps_malloc(fb_size, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    uint16_t *fb = (uint16_t *)heap_caps_aligned_alloc(64, fb_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_DMA);

    assert(fb != NULL);

    s_io = io_handle;
    s_fb_ptr = fb;
    demos_init(fb, flush_lcd);
    //---------------------------
    lcd_set_rotation(5); // Portrait 240x320 (lub ustaw 0 / 1 dla poziomego 320x240)

    // 1. Inicjalizacja SPI i dotyku XPT2046
    touch_init();
    bool force_calib = touch_is_pressed();

    if (force_calib || !touch_load_calib_nvs())
    {
        touch_run_calibration(flush_lcd);
        touch_save_calib_nvs();
    }

    // 3. Start aplikacji Paint (rysuje górny pasek narzędzi i czyści płótno)
    paint_init();
    // 4. Główna pętla programu z synchronizacją V-Sync (62.5 Hz)

    while (paint_step())
    {
        flush_lcd();
    }
    //---------------------------
    start_demos();

    lcd_set_rotation(5); // Portrait 240x320 (0x48)

    int64_t t0 = esp_timer_get_time();
    Cache_WriteBack_All();
    esp_lcd_panel_io_tx_color(io_handle, 0x2C, fb, fb_size);

    xSemaphoreTake(trans_done_sem, portMAX_DELAY);
    int64_t dt = esp_timer_get_time() - t0;

    ESP_LOGI(TAG, "Pelna klatka 320x240 (16-bit i8080 @ 16MHz) wyslana w: %lld us (%.1f FPS)", dt, 1000000.0f / dt);
    // vTaskDelay(pdMS_TO_TICKS(1000));
    uint16_t sl;
    uint32_t cnt = 0;

    // Synchronizacja startu (żeby nie liczyć pierwszej ułamkowej ramki)
    do
    {
        sl = get_scanline(io_handle);
    } while (sl < 300 || sl > 305);
    while (get_scanline(io_handle) <= 310)
    {
        __asm volatile("NOP");
    }

    int64_t t_start = esp_timer_get_time(); // 1. Czas start

    while (cnt < 100)
    {
        do
        {
            sl = get_scanline(io_handle);
        } while (sl < 300 || sl > 305); // 2. Czekaj na 300..305
        cnt++; // 3. Zwiększ licznik
        while (get_scanline(io_handle) <= 310)
        {
            __asm volatile("NOP");
        } // 5. Czekaj na > 310
    }

    int64_t t_end = esp_timer_get_time(); // 4. Pobierz czas po 100 ramkach
    float frame_us = (t_end - t_start) / 100.0f;
    ESP_LOGI(TAG, "Czas 1 ramki (srednia ze 100): %.3f ms (%.1f us) | Refresh: %.2f Hz",
             frame_us / 1000.0f, frame_us, 1000000.0f / frame_us);

    while (1)
    {
        run_vectordots_ball_step(fb);
        flush_lcd();
    }
}
//-------------------------------
static void nothing_to_DO(void)
{
    __asm volatile("NOP");
}