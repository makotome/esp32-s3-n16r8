#ifndef DISPLAY_MODULE_H
#define DISPLAY_MODULE_H

#include <Arduino.h>
#include "pin_config.h"
#include <SPI.h>
#include <esp_log.h>

// 颜色定义 (RGB565格式)
#define COLOR_BLACK 0x0000
#define COLOR_WHITE 0xFFFF
#define COLOR_RED 0xF800
#define COLOR_GREEN 0x07E0
#define COLOR_BLUE 0x001F
#define COLOR_YELLOW 0xFFE0
#define COLOR_CYAN 0x07FF
#define COLOR_MAGENTA 0xF81F
#define COLOR_ORANGE 0xFD20
#define COLOR_PINK 0xFC18
#define COLOR_PURPLE 0x8010
#define COLOR_BROWN 0xA145
#define COLOR_GRAY 0x8410
#define COLOR_DARKGRAY 0x4208

// 字体大小
typedef enum
{
    FONT_SIZE_SMALL = 1,
    FONT_SIZE_MEDIUM = 2,
    FONT_SIZE_LARGE = 3,
    FONT_SIZE_XLARGE = 4
} font_size_t;

// 显示方向
typedef enum
{
    DISPLAY_ROTATION_0 = 0,
    DISPLAY_ROTATION_90 = 1,
    DISPLAY_ROTATION_180 = 2,
    DISPLAY_ROTATION_270 = 3
} display_rotation_t;

// 显示模块类
class DisplayModule
{
private:
    SPIClass *spi;
    bool initialized;
    uint8_t rotation;
    uint16_t width;
    uint16_t height;
    uint16_t *frame_buffer;
    bool use_frame_buffer;

    // ST7789私有函数
    void write_command(uint8_t cmd);
    void write_data(uint8_t data);
    void write_data16(uint16_t data);
    void write_data_buffer(const uint8_t *buffer, size_t len);
    void set_address_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
    void reset_display();
    void init_st7789();

public:
    DisplayModule();
    ~DisplayModule();

    // 初始化函数
    bool init();
    bool init_spi();
    bool init_display();

    // 基本控制函数
    void clear_screen(uint16_t color = COLOR_BLACK);
    void set_rotation(display_rotation_t rotation);
    void set_backlight(uint8_t brightness);
    void display_on();
    void display_off();

    // 绘图函数
    void draw_pixel(uint16_t x, uint16_t y, uint16_t color);
    void draw_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
    void draw_rectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
    void fill_rectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
    void draw_circle(uint16_t x0, uint16_t y0, uint16_t r, uint16_t color);
    void fill_circle(uint16_t x0, uint16_t y0, uint16_t r, uint16_t color);
    void draw_triangle(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
    void fill_triangle(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);

    // 文本显示函数
    void draw_char(uint16_t x, uint16_t y, char c, uint16_t color, uint16_t bg_color, font_size_t size);
    void draw_string(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color, font_size_t size);
    void draw_string_centered(const char *str, uint16_t color, uint16_t bg_color, font_size_t size);

    // 位图显示函数
    void draw_bitmap(uint16_t x, uint16_t y, const uint8_t *bitmap, uint16_t w, uint16_t h, uint16_t color);
    void draw_rgb_bitmap(uint16_t x, uint16_t y, const uint16_t *bitmap, uint16_t w, uint16_t h);

    // 缓冲区函数
    bool enable_frame_buffer();
    void disable_frame_buffer();
    void flush_frame_buffer();

    // 状态查询
    bool is_initialized() const { return initialized; }
    uint16_t get_width() const { return width; }
    uint16_t get_height() const { return height; }
    uint8_t get_rotation() const { return rotation; }

    // 测试函数
    void test_colors();
    void test_shapes();
    void test_text();
    void test_animation();
    void test_all();

    // 实用函数
    uint16_t color565(uint8_t r, uint8_t g, uint8_t b);
    void print_display_info();

    // 预定义图案
    void show_boot_screen();
    void show_battery_indicator(uint8_t percentage);
    void show_wifi_status(bool connected);
    void show_robot_face(bool happy);
};

// 全局显示模块实例
extern DisplayModule displayModule;

// C风格接口函数
extern "C"
{
    bool display_init();
    void display_test_all();
    void display_test_colors();
    void display_test_shapes();
    void display_test_text();
    void display_clear(uint16_t color);
    void display_draw_text(uint16_t x, uint16_t y, const char *text, uint16_t color);
    void display_show_boot_screen();
}

#endif // DISPLAY_MODULE_H