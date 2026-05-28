#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_err.h"
#include "esp_lcd_io_spi.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_log.h"

#include "display_output.h"
#include "log_tags.h"

#define DISPLAY_HOST SPI2_HOST
#define DISPLAY_PIN_MOSI 19
#define DISPLAY_PIN_SCLK 18
#define DISPLAY_PIN_CS 5
#define DISPLAY_PIN_DC 16
#define DISPLAY_PIN_RST 23
#define DISPLAY_PIN_BCKL 4

#define DISPLAY_WIDTH 240
#define DISPLAY_HEIGHT 135
#define DISPLAY_X_GAP 40
#define DISPLAY_Y_GAP 52

#define TEXT_SCALE_TITLE 3
#define TEXT_SCALE_BODY 2
#define TEXT_SCALE_SMALL 1

typedef struct
{
    uint8_t cols[5];
} glyph5x7_t;

static const glyph5x7_t glyphs[128] = {
    [' '] = {{0x00, 0x00, 0x00, 0x00, 0x00}},
    ['-'] = {{0x08, 0x08, 0x08, 0x08, 0x08}},
    ['.'] = {{0x00, 0x60, 0x60, 0x00, 0x00}},
    [':'] = {{0x00, 0x36, 0x36, 0x00, 0x00}},
    ['/'] = {{0x03, 0x0C, 0x30, 0x60, 0x40}},
    ['0'] = {{0x3E, 0x45, 0x49, 0x51, 0x3E}},
    ['1'] = {{0x00, 0x21, 0x7F, 0x01, 0x00}},
    ['2'] = {{0x23, 0x45, 0x49, 0x51, 0x21}},
    ['3'] = {{0x22, 0x41, 0x49, 0x49, 0x36}},
    ['4'] = {{0x18, 0x28, 0x48, 0x7F, 0x08}},
    ['5'] = {{0x72, 0x51, 0x51, 0x51, 0x4E}},
    ['6'] = {{0x1E, 0x29, 0x49, 0x49, 0x06}},
    ['7'] = {{0x40, 0x47, 0x48, 0x50, 0x60}},
    ['8'] = {{0x36, 0x49, 0x49, 0x49, 0x36}},
    ['9'] = {{0x30, 0x49, 0x49, 0x4A, 0x3C}},
    ['A'] = {{0x7E, 0x11, 0x11, 0x11, 0x7E}},
    ['B'] = {{0x7F, 0x49, 0x49, 0x49, 0x36}},
    ['C'] = {{0x3E, 0x41, 0x41, 0x41, 0x22}},
    ['D'] = {{0x7F, 0x41, 0x41, 0x22, 0x1C}},
    ['E'] = {{0x7F, 0x49, 0x49, 0x49, 0x41}},
    ['F'] = {{0x7F, 0x09, 0x09, 0x09, 0x01}},
    ['G'] = {{0x3E, 0x41, 0x49, 0x49, 0x7A}},
    ['H'] = {{0x7F, 0x08, 0x08, 0x08, 0x7F}},
    ['I'] = {{0x00, 0x41, 0x7F, 0x41, 0x00}},
    ['J'] = {{0x20, 0x40, 0x41, 0x3F, 0x01}},
    ['K'] = {{0x7F, 0x08, 0x14, 0x22, 0x41}},
    ['L'] = {{0x7F, 0x40, 0x40, 0x40, 0x40}},
    ['M'] = {{0x7F, 0x02, 0x0C, 0x02, 0x7F}},
    ['N'] = {{0x7F, 0x04, 0x08, 0x10, 0x7F}},
    ['O'] = {{0x3E, 0x41, 0x41, 0x41, 0x3E}},
    ['P'] = {{0x7F, 0x09, 0x09, 0x09, 0x06}},
    ['Q'] = {{0x3E, 0x41, 0x51, 0x21, 0x5E}},
    ['R'] = {{0x7F, 0x09, 0x19, 0x29, 0x46}},
    ['S'] = {{0x46, 0x49, 0x49, 0x49, 0x31}},
    ['T'] = {{0x01, 0x01, 0x7F, 0x01, 0x01}},
    ['U'] = {{0x3F, 0x40, 0x40, 0x40, 0x3F}},
    ['V'] = {{0x1F, 0x20, 0x40, 0x20, 0x1F}},
    ['W'] = {{0x3F, 0x40, 0x38, 0x40, 0x3F}},
    ['X'] = {{0x63, 0x14, 0x08, 0x14, 0x63}},
    ['Y'] = {{0x07, 0x08, 0x70, 0x08, 0x07}},
    ['Z'] = {{0x61, 0x51, 0x49, 0x45, 0x43}},
};

static bool display_ready = false;
static esp_lcd_panel_io_handle_t panel_io = NULL;
static esp_lcd_panel_handle_t panel = NULL;
static uint16_t row_buffer[DISPLAY_WIDTH];

static const char *state_label(display_state_t state)
{
    switch (state)
    {
    case DISPLAY_STATE_BOOT:
        return "BOOT";
    case DISPLAY_STATE_READY:
        return "READY";
    case DISPLAY_STATE_ADVERTISING:
        return "ADVERTISING";
    case DISPLAY_STATE_CONNECTED:
        return "CONNECTED";
    case DISPLAY_STATE_POKEMON_IN_RANGE:
        return "POKEMON";
    case DISPLAY_STATE_POKESTOP_IN_RANGE:
        return "POKESTOP";
    case DISPLAY_STATE_CAUGHT:
        return "CAUGHT";
    case DISPLAY_STATE_FLED:
        return "FLED";
    case DISPLAY_STATE_BAG_FULL:
        return "BAG FULL";
    case DISPLAY_STATE_BALLS_EMPTY:
        return "BALLS EMPTY";
    case DISPLAY_STATE_BOX_FULL:
        return "BOX FULL";
    case DISPLAY_STATE_ITEMS:
        return "ITEMS";
    case DISPLAY_STATE_UNKNOWN:
    default:
        return "UNKNOWN";
    }
}

static uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b)
{
    return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

static void fill_rect(int x, int y, int w, int h, uint16_t color)
{
    if (!display_ready || w <= 0 || h <= 0)
    {
        return;
    }

    if (x < 0)
    {
        w += x;
        x = 0;
    }
    if (y < 0)
    {
        h += y;
        y = 0;
    }
    if (x + w > DISPLAY_WIDTH)
    {
        w = DISPLAY_WIDTH - x;
    }
    if (y + h > DISPLAY_HEIGHT)
    {
        h = DISPLAY_HEIGHT - y;
    }
    if (w <= 0 || h <= 0)
    {
        return;
    }

    for (int i = 0; i < w; i++)
    {
        row_buffer[i] = color;
    }

    for (int row = 0; row < h; row++)
    {
        esp_lcd_panel_draw_bitmap(panel, x, y + row, x + w, y + row + 1, row_buffer);
    }
}

static void draw_char(int x, int y, char ch, uint16_t fg, uint16_t bg, int scale)
{
    unsigned char glyph_index = (unsigned char)toupper((unsigned char)ch);
    const glyph5x7_t glyph = glyphs[glyph_index];

    fill_rect(x, y, 5 * scale, 7 * scale, bg);

    for (int col = 0; col < 5; col++)
    {
        uint8_t bits = glyph.cols[col];
        for (int row = 0; row < 7; row++)
        {
            if (bits & (1U << row))
            {
                fill_rect(x + (col * scale), y + (row * scale), scale, scale, fg);
            }
        }
    }
}

static void draw_text(int x, int y, const char *text, uint16_t fg, uint16_t bg, int scale)
{
    if (!text)
    {
        return;
    }

    int cursor_x = x;
    for (size_t i = 0; text[i] != '\0'; i++)
    {
        draw_char(cursor_x, y, text[i], fg, bg, scale);
        cursor_x += (6 * scale);
    }
}

static void clear_screen(uint16_t color)
{
    fill_rect(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT, color);
}

static void draw_box(int x, int y, int w, int h, uint16_t border, uint16_t fill)
{
    fill_rect(x, y, w, h, border);
    fill_rect(x + 1, y + 1, w - 2, h - 2, fill);
}

static void draw_centered_text(int y, const char *text, uint16_t fg, uint16_t bg, int scale)
{
    if (!text)
    {
        return;
    }

    int text_width = (int)strlen(text) * (6 * scale);
    int x = (DISPLAY_WIDTH - text_width) / 2;
    if (x < 0)
    {
        x = 0;
    }

    draw_text(x, y, text, fg, bg, scale);
}

static void draw_boot_screen(const char *device_name, const uint8_t mac[6])
{
    char mac_text[18];
    snprintf(mac_text, sizeof(mac_text), "%02X:%02X:%02X:%02X:%02X:%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    uint16_t background = rgb565(10, 18, 34);
    uint16_t accent = rgb565(73, 190, 255);
    uint16_t accent2 = rgb565(80, 220, 140);
    uint16_t text = rgb565(245, 248, 250);
    uint16_t dim = rgb565(150, 180, 190);

    clear_screen(background);
    draw_box(10, 10, 220, 32, accent, rgb565(16, 26, 44));
    draw_box(10, 50, 220, 34, accent2, rgb565(14, 18, 28));
    draw_box(10, 92, 220, 33, accent, rgb565(14, 18, 28));

    draw_centered_text(16, "DVMETA", text, rgb565(16, 26, 44), TEXT_SCALE_TITLE);
    draw_centered_text(60, device_name, text, rgb565(14, 18, 28), TEXT_SCALE_BODY);
    draw_centered_text(70, "POKEMON GO PLUS CLONE", accent2, rgb565(14, 18, 28), TEXT_SCALE_SMALL);
    draw_centered_text(100, mac_text, dim, rgb565(14, 18, 28), TEXT_SCALE_BODY);
}

static void draw_state_screen(display_state_t state, const char *detail)
{
    uint16_t background = rgb565(12, 12, 18);
    uint16_t accent = rgb565(75, 180, 255);
    uint16_t warn = rgb565(245, 180, 60);
    uint16_t good = rgb565(80, 220, 140);
    uint16_t bad = rgb565(245, 90, 90);
    uint16_t text = rgb565(245, 245, 245);
    uint16_t muted = rgb565(170, 170, 180);

    switch (state)
    {
    case DISPLAY_STATE_CONNECTED:
    case DISPLAY_STATE_READY:
    case DISPLAY_STATE_ADVERTISING:
        accent = good;
        break;
    case DISPLAY_STATE_POKEMON_IN_RANGE:
    case DISPLAY_STATE_POKESTOP_IN_RANGE:
    case DISPLAY_STATE_ITEMS:
        accent = warn;
        break;
    case DISPLAY_STATE_CAUGHT:
        accent = good;
        break;
    case DISPLAY_STATE_FLED:
    case DISPLAY_STATE_BAG_FULL:
    case DISPLAY_STATE_BALLS_EMPTY:
    case DISPLAY_STATE_BOX_FULL:
    case DISPLAY_STATE_UNKNOWN:
        accent = bad;
        break;
    case DISPLAY_STATE_BOOT:
    default:
        break;
    }

    clear_screen(background);
    draw_box(8, 8, 224, 26, accent, rgb565(16, 20, 30));
    draw_text(16, 14, "DVMETA", text, rgb565(16, 20, 30), TEXT_SCALE_BODY);
    draw_text(136, 14, state_label(state), accent, rgb565(16, 20, 30), TEXT_SCALE_BODY);

    draw_box(8, 42, 70, 50, accent, rgb565(18, 22, 32));
    draw_box(85, 42, 70, 50, good, rgb565(18, 22, 32));
    draw_box(162, 42, 70, 50, warn, rgb565(18, 22, 32));

    draw_text(16, 52, "STATE", muted, rgb565(18, 22, 32), TEXT_SCALE_SMALL);
    draw_centered_text(66, state_label(state), text, rgb565(18, 22, 32), TEXT_SCALE_BODY);

    draw_text(96, 52, "LINK", muted, rgb565(18, 22, 32), TEXT_SCALE_SMALL);
    draw_centered_text(66, detail && detail[0] ? detail : "ACTIVE", text, rgb565(18, 22, 32), TEXT_SCALE_BODY);

    draw_text(174, 52, "MODE", muted, rgb565(18, 22, 32), TEXT_SCALE_SMALL);
    draw_centered_text(66, state == DISPLAY_STATE_CONNECTED ? "SYNC" : "READY", text, rgb565(18, 22, 32), TEXT_SCALE_BODY);

    draw_box(8, 102, 224, 25, accent, rgb565(14, 16, 24));
    draw_text(16, 109, detail && detail[0] ? detail : "SULPOG-STYLE UI", muted, rgb565(14, 16, 24), TEXT_SCALE_SMALL);
}

void init_display_output(void)
{
    if (display_ready)
    {
        return;
    }

    spi_bus_config_t buscfg = {
        .mosi_io_num = DISPLAY_PIN_MOSI,
        .miso_io_num = -1,
        .sclk_io_num = DISPLAY_PIN_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = DISPLAY_WIDTH * 40 * sizeof(uint16_t),
    };

    ESP_ERROR_CHECK(spi_bus_initialize(DISPLAY_HOST, &buscfg, SPI_DMA_CH_AUTO));

    esp_lcd_panel_io_spi_config_t io_config = {
        .dc_gpio_num = DISPLAY_PIN_DC,
        .cs_gpio_num = DISPLAY_PIN_CS,
        .pclk_hz = 40 * 1000 * 1000,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
        .spi_mode = 0,
        .trans_queue_depth = 10,
        .on_color_trans_done = NULL,
        .user_ctx = NULL,
        .cs_ena_pretrans = 0,
        .cs_ena_posttrans = 0,
        .flags = {
            .dc_low_on_data = 1,
            .dc_low_on_param = 1,
            .dc_high_on_cmd = 0,
            .octal_mode = 0,
            .quad_mode = 0,
            .sio_mode = 0,
            .lsb_first = 0,
            .cs_high_active = 0,
        },
    };

    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(DISPLAY_HOST, &io_config, &panel_io));

    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = DISPLAY_PIN_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
        .data_endian = 0,
        .bits_per_pixel = 16,
        .vendor_config = NULL,
        .flags = {
            .reset_active_high = 0,
        },
    };

    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(panel_io, &panel_config, &panel));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(panel, true));
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel, false, true));
    ESP_ERROR_CHECK(esp_lcd_panel_set_gap(panel, DISPLAY_X_GAP, DISPLAY_Y_GAP));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel, true));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));

    gpio_config_t backlight = {
        .pin_bit_mask = 1ULL << DISPLAY_PIN_BCKL,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&backlight));
    ESP_ERROR_CHECK(gpio_set_level(DISPLAY_PIN_BCKL, 1));

    display_ready = true;
    ESP_LOGI(PGPEMU_TAG, "display output initialized: ST7789 %dx%d", DISPLAY_WIDTH, DISPLAY_HEIGHT);
    clear_screen(rgb565(0, 0, 0));
}

void display_show_boot(const char *device_name, const uint8_t mac[6])
{
    if (!display_ready)
    {
        return;
    }

    draw_boot_screen(device_name ? device_name : "PGP EMU", mac);
}

void display_show_state(display_state_t state, const char *detail)
{
    if (!display_ready)
    {
        return;
    }

    draw_state_screen(state, detail);
    ESP_LOGI(PGPEMU_TAG, "display: %s%s%s",
             state_label(state),
             detail ? " - " : "",
             detail ? detail : "");
}