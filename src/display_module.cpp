#include "display_module.h"
#include <math.h>

static const char *TAG = "DISPLAY_MODULE";

// 全局显示模块实例
DisplayModule displayModule;

// 5x7 字体数据 (简化版)
static const uint8_t font5x7[][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, // 空格
    {0x00, 0x00, 0x5F, 0x00, 0x00}, // !
    {0x00, 0x07, 0x00, 0x07, 0x00}, // "
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, // #
    // ... 更多字符可以根据需要添加
};

DisplayModule::DisplayModule()
{
    spi = nullptr;
    initialized = false;
    rotation = 0;
    width = DISPLAY_WIDTH;
    height = DISPLAY_HEIGHT;
    frame_buffer = nullptr;
    use_frame_buffer = false;
}

DisplayModule::~DisplayModule()
{
    if (frame_buffer)
    {
        free(frame_buffer);
    }
}

bool DisplayModule::init()
{
    ESP_LOGI(TAG, "Initializing Display Module...");

    if (!init_spi())
    {
        ESP_LOGE(TAG, "Failed to initialize SPI");
        return false;
    }

    if (!init_display())
    {
        ESP_LOGE(TAG, "Failed to initialize display");
        return false;
    }

    initialized = true;

    // 显示启动画面
    show_boot_screen();

    ESP_LOGI(TAG, "Display Module initialized successfully");
    return true;
}

bool DisplayModule::init_spi()
{
    ESP_LOGI(TAG, "Initializing SPI...");

    spi = new SPIClass(HSPI);
    spi->begin(DISPLAY_CLK_PIN, -1, DISPLAY_MOSI_PIN, -1);
    spi->setFrequency(40000000); // 40MHz
    spi->setDataMode(DISPLAY_SPI_MODE);
    spi->setBitOrder(MSBFIRST);

    // 初始化控制引脚
    pinMode(DISPLAY_DC_PIN, OUTPUT);
    pinMode(DISPLAY_RST_PIN, OUTPUT);

    if (DISPLAY_CS_PIN != GPIO_NUM_NC)
    {
        pinMode(DISPLAY_CS_PIN, OUTPUT);
        digitalWrite(DISPLAY_CS_PIN, HIGH);
    }

    ESP_LOGI(TAG, "SPI initialized successfully");
    return true;
}

bool DisplayModule::init_display()
{
    ESP_LOGI(TAG, "Initializing ST7789 display...");

    reset_display();
    init_st7789();

    set_rotation(DISPLAY_ROTATION_0);
    clear_screen(COLOR_BLACK);
    display_on();

    ESP_LOGI(TAG, "ST7789 display initialized successfully");
    return true;
}

void DisplayModule::reset_display()
{
    digitalWrite(DISPLAY_RST_PIN, LOW);
    delay(10);
    digitalWrite(DISPLAY_RST_PIN, HIGH);
    delay(120);
}

void DisplayModule::write_command(uint8_t cmd)
{
    digitalWrite(DISPLAY_DC_PIN, LOW);
    if (DISPLAY_CS_PIN != GPIO_NUM_NC)
    {
        digitalWrite(DISPLAY_CS_PIN, LOW);
    }
    spi->transfer(cmd);
    if (DISPLAY_CS_PIN != GPIO_NUM_NC)
    {
        digitalWrite(DISPLAY_CS_PIN, HIGH);
    }
}

void DisplayModule::write_data(uint8_t data)
{
    digitalWrite(DISPLAY_DC_PIN, HIGH);
    if (DISPLAY_CS_PIN != GPIO_NUM_NC)
    {
        digitalWrite(DISPLAY_CS_PIN, LOW);
    }
    spi->transfer(data);
    if (DISPLAY_CS_PIN != GPIO_NUM_NC)
    {
        digitalWrite(DISPLAY_CS_PIN, HIGH);
    }
}

void DisplayModule::write_data16(uint16_t data)
{
    write_data(data >> 8);
    write_data(data & 0xFF);
}

void DisplayModule::write_data_buffer(const uint8_t *buffer, size_t len)
{
    digitalWrite(DISPLAY_DC_PIN, HIGH);
    if (DISPLAY_CS_PIN != GPIO_NUM_NC)
    {
        digitalWrite(DISPLAY_CS_PIN, LOW);
    }
    spi->transferBytes((uint8_t *)buffer, nullptr, len);
    if (DISPLAY_CS_PIN != GPIO_NUM_NC)
    {
        digitalWrite(DISPLAY_CS_PIN, HIGH);
    }
}

void DisplayModule::init_st7789()
{
    // ST7789 初始化序列
    write_command(0x01); // 软件重置
    delay(150);

    write_command(0x11); // 退出睡眠模式
    delay(120);

    write_command(0x3A); // 像素格式设置
    write_data(0x05);    // 16位/像素

    write_command(0x36); // 内存访问控制
    uint8_t madctl = 0x00;
    if (DISPLAY_MIRROR_X)
        madctl |= 0x40;
    if (DISPLAY_MIRROR_Y)
        madctl |= 0x80;
    if (DISPLAY_SWAP_XY)
        madctl |= 0x20;
    if (DISPLAY_RGB_ORDER == DISPLAY_RGB_ORDER_BGR)
        madctl |= 0x08;
    write_data(madctl);

    if (DISPLAY_INVERT_COLOR)
    {
        write_command(0x21); // 显示反转开
    }
    else
    {
        write_command(0x20); // 显示反转关
    }

    write_command(0x29); // 显示开
    delay(100);
}

void DisplayModule::set_address_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    x0 += DISPLAY_OFFSET_X;
    x1 += DISPLAY_OFFSET_X;
    y0 += DISPLAY_OFFSET_Y;
    y1 += DISPLAY_OFFSET_Y;

    write_command(0x2A); // 列地址设置
    write_data16(x0);
    write_data16(x1);

    write_command(0x2B); // 行地址设置
    write_data16(y0);
    write_data16(y1);

    write_command(0x2C); // 内存写入
}

void DisplayModule::clear_screen(uint16_t color)
{
    fill_rectangle(0, 0, width, height, color);
}

void DisplayModule::set_backlight(uint8_t brightness)
{
    // 调用pin_config.cpp中的函数
    extern void set_backlight_brightness(uint8_t brightness);
    set_backlight_brightness(brightness);
}

void DisplayModule::set_rotation(display_rotation_t rotation)
{
    uint8_t madctl = 0;

    switch (rotation)
    {
    case DISPLAY_ROTATION_0:
        madctl = 0x00;
        width = DISPLAY_WIDTH;
        height = DISPLAY_HEIGHT;
        break;
    case DISPLAY_ROTATION_90:
        madctl = 0x60;
        width = DISPLAY_HEIGHT;
        height = DISPLAY_WIDTH;
        break;
    case DISPLAY_ROTATION_180:
        madctl = 0xC0;
        width = DISPLAY_WIDTH;
        height = DISPLAY_HEIGHT;
        break;
    case DISPLAY_ROTATION_270:
        madctl = 0xA0;
        width = DISPLAY_HEIGHT;
        height = DISPLAY_WIDTH;
        break;
    }

    write_command(0x36); // MADCTL
    write_data(madctl);
    this->rotation = (uint8_t)rotation;
}

void DisplayModule::display_on()
{
    write_command(0x29);
}

void DisplayModule::display_off()
{
    write_command(0x28);
}

void DisplayModule::draw_pixel(uint16_t x, uint16_t y, uint16_t color)
{
    if (x >= width || y >= height)
        return;

    if (use_frame_buffer && frame_buffer)
    {
        frame_buffer[y * width + x] = color;
        return;
    }

    set_address_window(x, y, x, y);
    write_data16(color);
}

void DisplayModule::fill_rectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (x >= width || y >= height)
        return;

    if (x + w > width)
        w = width - x;
    if (y + h > height)
        h = height - y;

    if (use_frame_buffer && frame_buffer)
    {
        for (uint16_t j = y; j < y + h; j++)
        {
            for (uint16_t i = x; i < x + w; i++)
            {
                frame_buffer[j * width + i] = color;
            }
        }
        return;
    }

    set_address_window(x, y, x + w - 1, y + h - 1);

    uint8_t color_bytes[2] = {(uint8_t)(color >> 8), (uint8_t)(color & 0xFF)};

    digitalWrite(DISPLAY_DC_PIN, HIGH);
    if (DISPLAY_CS_PIN != GPIO_NUM_NC)
    {
        digitalWrite(DISPLAY_CS_PIN, LOW);
    }

    for (uint32_t i = 0; i < (uint32_t)w * h; i++)
    {
        spi->transfer(color_bytes[0]);
        spi->transfer(color_bytes[1]);
    }

    if (DISPLAY_CS_PIN != GPIO_NUM_NC)
    {
        digitalWrite(DISPLAY_CS_PIN, HIGH);
    }
}

void DisplayModule::draw_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    int16_t steep = abs(y1 - y0) > abs(x1 - x0);

    if (steep)
    {
        std::swap(x0, y0);
        std::swap(x1, y1);
    }

    if (x0 > x1)
    {
        std::swap(x0, x1);
        std::swap(y0, y1);
    }

    int16_t dx = x1 - x0;
    int16_t dy = abs(y1 - y0);
    int16_t err = dx / 2;
    int16_t ystep = (y0 < y1) ? 1 : -1;

    for (; x0 <= x1; x0++)
    {
        if (steep)
        {
            draw_pixel(y0, x0, color);
        }
        else
        {
            draw_pixel(x0, y0, color);
        }

        err -= dy;
        if (err < 0)
        {
            y0 += ystep;
            err += dx;
        }
    }
}

void DisplayModule::draw_rectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    draw_line(x, y, x + w - 1, y, color);
    draw_line(x, y, x, y + h - 1, color);
    draw_line(x + w - 1, y, x + w - 1, y + h - 1, color);
    draw_line(x, y + h - 1, x + w - 1, y + h - 1, color);
}

void DisplayModule::draw_circle(uint16_t x0, uint16_t y0, uint16_t r, uint16_t color)
{
    int16_t f = 1 - r;
    int16_t ddF_x = 1;
    int16_t ddF_y = -2 * r;
    int16_t x = 0;
    int16_t y = r;

    draw_pixel(x0, y0 + r, color);
    draw_pixel(x0, y0 - r, color);
    draw_pixel(x0 + r, y0, color);
    draw_pixel(x0 - r, y0, color);

    while (x < y)
    {
        if (f >= 0)
        {
            y--;
            ddF_y += 2;
            f += ddF_y;
        }
        x++;
        ddF_x += 2;
        f += ddF_x;

        draw_pixel(x0 + x, y0 + y, color);
        draw_pixel(x0 - x, y0 + y, color);
        draw_pixel(x0 + x, y0 - y, color);
        draw_pixel(x0 - x, y0 - y, color);
        draw_pixel(x0 + y, y0 + x, color);
        draw_pixel(x0 - y, y0 + x, color);
        draw_pixel(x0 + y, y0 - x, color);
        draw_pixel(x0 - y, y0 - x, color);
    }
}

void DisplayModule::fill_circle(uint16_t x0, uint16_t y0, uint16_t r, uint16_t color)
{
    draw_line(x0, y0 - r, x0, y0 - r + 2 * r + 1, color);
    int16_t f = 1 - r;
    int16_t ddF_x = 1;
    int16_t ddF_y = -2 * r;
    int16_t x = 0;
    int16_t y = r;

    while (x < y)
    {
        if (f >= 0)
        {
            y--;
            ddF_y += 2;
            f += ddF_y;
        }
        x++;
        ddF_x += 2;
        f += ddF_x;

        draw_line(x0 + x, y0 - y, x0 + x, y0 + y, color);
        draw_line(x0 - x, y0 - y, x0 - x, y0 + y, color);
        draw_line(x0 + y, y0 - x, x0 + y, y0 + x, color);
        draw_line(x0 - y, y0 - x, x0 - y, y0 + x, color);
    }
}

void DisplayModule::draw_char(uint16_t x, uint16_t y, char c, uint16_t color, uint16_t bg_color, font_size_t size)
{
    if (c < 32 || c > 126)
        c = 32; // 限制在可打印字符范围内

    // 简化的字符绘制 - 这里只是示例，实际项目中应该使用完整的字体库
    for (int8_t i = 0; i < 5; i++)
    {
        uint8_t line = (c == 32) ? 0x00 : 0x7E; // 空格或简单的竖线
        for (int8_t j = 0; j < 8; j++, line >>= 1)
        {
            if (line & 1)
            {
                if (size == 1)
                {
                    draw_pixel(x + i, y + j, color);
                }
                else
                {
                    fill_rectangle(x + i * size, y + j * size, size, size, color);
                }
            }
            else if (bg_color != color)
            {
                if (size == 1)
                {
                    draw_pixel(x + i, y + j, bg_color);
                }
                else
                {
                    fill_rectangle(x + i * size, y + j * size, size, size, bg_color);
                }
            }
        }
    }
}

void DisplayModule::draw_string(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color, font_size_t size)
{
    uint16_t cur_x = x;
    while (*str)
    {
        draw_char(cur_x, y, *str++, color, bg_color, size);
        cur_x += 6 * size; // 字符宽度 + 间距
        if (cur_x > width)
            break; // 防止超出屏幕边界
    }
}

void DisplayModule::draw_string_centered(const char *str, uint16_t color, uint16_t bg_color, font_size_t size)
{
    uint16_t len = strlen(str);
    uint16_t char_width = 6 * size;
    uint16_t text_width = len * char_width;
    uint16_t x = (width > text_width) ? (width - text_width) / 2 : 0;
    uint16_t y = height / 2 - (4 * size);

    draw_string(x, y, str, color, bg_color, size);
}

uint16_t DisplayModule::color565(uint8_t r, uint8_t g, uint8_t b)
{
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

void DisplayModule::show_boot_screen()
{
    clear_screen(COLOR_BLACK);

    // 绘制启动画面
    draw_string_centered("ESP32-S3", COLOR_WHITE, COLOR_BLACK, FONT_SIZE_LARGE);
    draw_string(50, height / 2 + 20, "Robot System", COLOR_CYAN, COLOR_BLACK, FONT_SIZE_MEDIUM);
    draw_string(70, height / 2 + 40, "Booting...", COLOR_YELLOW, COLOR_BLACK, FONT_SIZE_SMALL);

    // 绘制一个简单的进度条
    draw_rectangle(20, height - 30, width - 40, 10, COLOR_WHITE);
    for (int i = 0; i < 5; i++)
    {
        fill_rectangle(22 + i * 40, height - 28, 35, 6, COLOR_GREEN);
        delay(200);
    }
}

void DisplayModule::test_colors()
{
    ESP_LOGI(TAG, "Testing colors...");

    uint16_t colors[] = {COLOR_RED, COLOR_GREEN, COLOR_BLUE, COLOR_YELLOW,
                         COLOR_CYAN, COLOR_MAGENTA, COLOR_WHITE, COLOR_BLACK};
    const char *color_names[] = {"RED", "GREEN", "BLUE", "YELLOW",
                                 "CYAN", "MAGENTA", "WHITE", "BLACK"};

    for (int i = 0; i < 8; i++)
    {
        clear_screen(colors[i]);
        draw_string_centered(color_names[i],
                             colors[i] == COLOR_BLACK ? COLOR_WHITE : COLOR_BLACK,
                             colors[i], FONT_SIZE_MEDIUM);
        delay(1000);
    }
}

void DisplayModule::test_shapes()
{
    ESP_LOGI(TAG, "Testing shapes...");

    clear_screen(COLOR_BLACK);

    // 测试各种形状
    draw_rectangle(10, 10, 50, 30, COLOR_RED);
    fill_rectangle(70, 10, 50, 30, COLOR_GREEN);

    draw_circle(35, 80, 20, COLOR_BLUE);
    fill_circle(105, 80, 20, COLOR_YELLOW);

    draw_line(10, 120, 120, 160, COLOR_CYAN);
    draw_line(120, 120, 10, 160, COLOR_MAGENTA);

    delay(3000);
}

void DisplayModule::test_text()
{
    ESP_LOGI(TAG, "Testing text...");

    clear_screen(COLOR_BLACK);

    draw_string(10, 10, "Size 1", COLOR_WHITE, COLOR_BLACK, FONT_SIZE_SMALL);
    draw_string(10, 30, "Size 2", COLOR_RED, COLOR_BLACK, FONT_SIZE_MEDIUM);
    draw_string(10, 60, "Size 3", COLOR_GREEN, COLOR_BLACK, FONT_SIZE_LARGE);

    draw_string_centered("Centered Text", COLOR_YELLOW, COLOR_BLACK, FONT_SIZE_MEDIUM);

    delay(3000);
}

void DisplayModule::test_animation()
{
    ESP_LOGI(TAG, "Testing animation...");

    clear_screen(COLOR_BLACK);

    // 简单的弹球动画
    int16_t x = 20, y = 20;
    int16_t dx = 2, dy = 2;

    for (int i = 0; i < 200; i++)
    {
        // 清除前一帧
        fill_circle(x, y, 8, COLOR_BLACK);

        // 更新位置
        x += dx;
        y += dy;

        // 边界检测
        if (x <= 8 || x >= width - 8)
            dx = -dx;
        if (y <= 8 || y >= height - 8)
            dy = -dy;

        // 绘制新位置
        fill_circle(x, y, 8, COLOR_RED);

        delay(50);
    }
}

void DisplayModule::test_all()
{
    ESP_LOGI(TAG, "Running all display tests...");

    show_boot_screen();
    delay(2000);

    test_colors();
    test_shapes();
    test_text();
    test_animation();

    clear_screen(COLOR_BLACK);
    draw_string_centered("Test Complete!", COLOR_GREEN, COLOR_BLACK, FONT_SIZE_LARGE);
    delay(2000);

    ESP_LOGI(TAG, "All display tests completed");
}

void DisplayModule::print_display_info()
{
    ESP_LOGI(TAG, "=== Display Module Information ===");
    ESP_LOGI(TAG, "Initialized: %s", initialized ? "Yes" : "No");
    ESP_LOGI(TAG, "Display Type: ST7789");
    ESP_LOGI(TAG, "Resolution: %dx%d", width, height);
    ESP_LOGI(TAG, "Rotation: %d", rotation);
    ESP_LOGI(TAG, "Frame Buffer: %s", use_frame_buffer ? "Enabled" : "Disabled");
    ESP_LOGI(TAG, "SPI Frequency: 40MHz");
    ESP_LOGI(TAG, "Color Format: RGB565");
    ESP_LOGI(TAG, "=================================");
}

// C风格接口函数实现
extern "C"
{
    bool display_init()
    {
        return displayModule.init();
    }

    void display_test_all()
    {
        displayModule.test_all();
    }

    void display_test_colors()
    {
        displayModule.test_colors();
    }

    void display_test_shapes()
    {
        displayModule.test_shapes();
    }

    void display_test_text()
    {
        displayModule.test_text();
    }

    void display_clear(uint16_t color)
    {
        displayModule.clear_screen(color);
    }

    void display_draw_text(uint16_t x, uint16_t y, const char *text, uint16_t color)
    {
        displayModule.draw_string(x, y, text, color, COLOR_BLACK, FONT_SIZE_MEDIUM);
    }

    void display_show_boot_screen()
    {
        displayModule.show_boot_screen();
    }
}