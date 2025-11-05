#ifndef PIN_CONFIG_H
#define PIN_CONFIG_H

#include <driver/gpio.h>
#include <driver/adc.h>
#include <hal/lcd_types.h>

// ================================
// 电源管理引脚配置
// ================================
#define POWER_CHARGE_DETECT_PIN GPIO_NUM_21
#define POWER_ADC_UNIT ADC_UNIT_2
#define POWER_ADC_CHANNEL ADC_CHANNEL_3

// ================================
// 机器人肢体控制引脚配置
// ================================
#define RIGHT_LEG_PIN GPIO_NUM_39  // 恢复原始配置，ESP32-S3支持PWM
#define RIGHT_FOOT_PIN GPIO_NUM_38 // 恢复原始配置，ESP32-S3支持PWM
#define LEFT_LEG_PIN GPIO_NUM_17
#define LEFT_FOOT_PIN GPIO_NUM_18
#define LEFT_HAND_PIN GPIO_NUM_8
#define RIGHT_HAND_PIN GPIO_NUM_12

// ================================
// 音频I2S配置
// ================================
#define AUDIO_INPUT_SAMPLE_RATE 16000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000
#define AUDIO_I2S_METHOD_SIMPLEX

// 麦克风I2S引脚
#define AUDIO_I2S_MIC_GPIO_WS GPIO_NUM_4
#define AUDIO_I2S_MIC_GPIO_SCK GPIO_NUM_5
#define AUDIO_I2S_MIC_GPIO_DIN GPIO_NUM_6

// 扬声器I2S引脚
#define AUDIO_I2S_SPK_GPIO_DOUT GPIO_NUM_7
#define AUDIO_I2S_SPK_GPIO_BCLK GPIO_NUM_15
#define AUDIO_I2S_SPK_GPIO_LRCK GPIO_NUM_16

// ================================
// 显示屏配置 - ST7789
// ================================
#define DISPLAY_BACKLIGHT_PIN GPIO_NUM_3
#define DISPLAY_MOSI_PIN GPIO_NUM_10
#define DISPLAY_CLK_PIN GPIO_NUM_9
#define DISPLAY_DC_PIN GPIO_NUM_46
#define DISPLAY_RST_PIN GPIO_NUM_11
#define DISPLAY_CS_PIN GPIO_NUM_NC

// 显示屏类型和参数
#define LCD_TYPE_ST7789_SERIAL
#define DISPLAY_WIDTH 240
#define DISPLAY_HEIGHT 240
#define DISPLAY_MIRROR_X false
#define DISPLAY_MIRROR_Y false
#define DISPLAY_SWAP_XY false
#define DISPLAY_INVERT_COLOR true
#define DISPLAY_RGB_ORDER_RGB 0
#define DISPLAY_RGB_ORDER_BGR 1
#define DISPLAY_RGB_ORDER DISPLAY_RGB_ORDER_RGB
#define DISPLAY_OFFSET_X 0
#define DISPLAY_OFFSET_Y 0
#define DISPLAY_BACKLIGHT_OUTPUT_INVERT false
#define DISPLAY_SPI_MODE 3

// ================================
// 系统控制引脚
// ================================
#define BOOT_BUTTON_GPIO GPIO_NUM_0

// ================================
// 引脚数组定义（便于批量操作）
// ================================
static const gpio_num_t LIMB_PINS[] = {
    RIGHT_LEG_PIN,
    RIGHT_FOOT_PIN,
    LEFT_LEG_PIN,
    LEFT_FOOT_PIN,
    LEFT_HAND_PIN,
    RIGHT_HAND_PIN};

static const gpio_num_t AUDIO_I2S_PINS[] = {
    AUDIO_I2S_MIC_GPIO_WS,
    AUDIO_I2S_MIC_GPIO_SCK,
    AUDIO_I2S_MIC_GPIO_DIN,
    AUDIO_I2S_SPK_GPIO_DOUT,
    AUDIO_I2S_SPK_GPIO_BCLK,
    AUDIO_I2S_SPK_GPIO_LRCK};

static const gpio_num_t DISPLAY_SPI_PINS[] = {
    DISPLAY_MOSI_PIN,
    DISPLAY_CLK_PIN,
    DISPLAY_DC_PIN,
    DISPLAY_RST_PIN,
    DISPLAY_BACKLIGHT_PIN};

// ================================
// 引脚计数宏
// ================================
#define LIMB_PINS_COUNT (sizeof(LIMB_PINS) / sizeof(LIMB_PINS[0]))
#define AUDIO_I2S_PINS_COUNT (sizeof(AUDIO_I2S_PINS) / sizeof(AUDIO_I2S_PINS[0]))
#define DISPLAY_SPI_PINS_COUNT (sizeof(DISPLAY_SPI_PINS) / sizeof(DISPLAY_SPI_PINS[0]))

#endif // PIN_CONFIG_H