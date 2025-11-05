#include "pin_config.h"
#include <Arduino.h>
#include <esp_log.h>

static const char *TAG = "PIN_CONFIG";

/**
 * @brief 初始化肢体控制引脚
 */
void init_limb_pins()
{
    ESP_LOGI(TAG, "Initializing limb control pins...");

    for (int i = 0; i < LIMB_PINS_COUNT; i++)
    {
        pinMode(LIMB_PINS[i], OUTPUT);
        digitalWrite(LIMB_PINS[i], LOW);
        ESP_LOGI(TAG, "Limb pin GPIO_%d initialized", LIMB_PINS[i]);
    }
}

/**
 * @brief 初始化显示屏相关引脚
 */
void init_display_pins()
{
    ESP_LOGI(TAG, "Initializing display pins...");

    // 背光引脚
    pinMode(DISPLAY_BACKLIGHT_PIN, OUTPUT);
    digitalWrite(DISPLAY_BACKLIGHT_PIN, DISPLAY_BACKLIGHT_OUTPUT_INVERT ? LOW : HIGH);

    // SPI引脚
    pinMode(DISPLAY_MOSI_PIN, OUTPUT);
    pinMode(DISPLAY_CLK_PIN, OUTPUT);
    pinMode(DISPLAY_DC_PIN, OUTPUT);
    pinMode(DISPLAY_RST_PIN, OUTPUT);

    // 如果CS引脚不是NC，则初始化
    if (DISPLAY_CS_PIN != GPIO_NUM_NC)
    {
        pinMode(DISPLAY_CS_PIN, OUTPUT);
        digitalWrite(DISPLAY_CS_PIN, HIGH);
    }

    ESP_LOGI(TAG, "Display pins initialized");
}

/**
 * @brief 初始化电源管理引脚
 */
void init_power_pins()
{
    ESP_LOGI(TAG, "Initializing power management pins...");

    // 充电检测引脚设为输入
    pinMode(POWER_CHARGE_DETECT_PIN, INPUT);

    ESP_LOGI(TAG, "Power management pins initialized");
}

/**
 * @brief 初始化系统控制引脚
 */
void init_system_pins()
{
    ESP_LOGI(TAG, "Initializing system control pins...");

    // BOOT按钮引脚设为输入上拉
    pinMode(BOOT_BUTTON_GPIO, INPUT_PULLUP);

    ESP_LOGI(TAG, "System control pins initialized");
}

/**
 * @brief 初始化所有引脚
 */
void init_all_pins()
{
    ESP_LOGI(TAG, "Starting pin initialization...");

    init_power_pins();
    init_limb_pins();
    init_display_pins();
    init_system_pins();

    ESP_LOGI(TAG, "All pins initialized successfully");
}

/**
 * @brief 获取BOOT按钮状态
 * @return true 按钮被按下, false 按钮未按下
 */
bool is_boot_button_pressed()
{
    return digitalRead(BOOT_BUTTON_GPIO) == LOW;
}

/**
 * @brief 获取充电检测状态
 * @return true 正在充电, false 未充电
 */
bool is_charging()
{
    return digitalRead(POWER_CHARGE_DETECT_PIN) == HIGH;
}

/**
 * @brief 设置背光亮度（如果支持PWM）
 * @param brightness 亮度值 (0-255)
 */
void set_backlight_brightness(uint8_t brightness)
{
    if (DISPLAY_BACKLIGHT_OUTPUT_INVERT)
    {
        brightness = 255 - brightness;
    }
    analogWrite(DISPLAY_BACKLIGHT_PIN, brightness);
}

/**
 * @brief 控制肢体引脚输出
 * @param pin_index 引脚索引 (0-5)
 * @param state 输出状态 (HIGH/LOW)
 */
void set_limb_pin_state(uint8_t pin_index, bool state)
{
    if (pin_index < LIMB_PINS_COUNT)
    {
        digitalWrite(LIMB_PINS[pin_index], state ? HIGH : LOW);
        ESP_LOGD(TAG, "Limb pin %d (GPIO_%d) set to %s",
                 pin_index, LIMB_PINS[pin_index], state ? "HIGH" : "LOW");
    }
    else
    {
        ESP_LOGW(TAG, "Invalid limb pin index: %d", pin_index);
    }
}

/**
 * @brief 打印引脚配置信息
 */
void print_pin_configuration()
{
    ESP_LOGI(TAG, "=== ESP32-S3 Pin Configuration ===");

    ESP_LOGI(TAG, "Power Management:");
    ESP_LOGI(TAG, "  Charge Detect: GPIO_%d", POWER_CHARGE_DETECT_PIN);
    ESP_LOGI(TAG, "  ADC Unit: %d, Channel: %d", POWER_ADC_UNIT, POWER_ADC_CHANNEL);

    ESP_LOGI(TAG, "Limb Control:");
    ESP_LOGI(TAG, "  Right Leg: GPIO_%d", RIGHT_LEG_PIN);
    ESP_LOGI(TAG, "  Right Foot: GPIO_%d", RIGHT_FOOT_PIN);
    ESP_LOGI(TAG, "  Left Leg: GPIO_%d", LEFT_LEG_PIN);
    ESP_LOGI(TAG, "  Left Foot: GPIO_%d", LEFT_FOOT_PIN);
    ESP_LOGI(TAG, "  Left Hand: GPIO_%d", LEFT_HAND_PIN);
    ESP_LOGI(TAG, "  Right Hand: GPIO_%d", RIGHT_HAND_PIN);

    ESP_LOGI(TAG, "Audio I2S:");
    ESP_LOGI(TAG, "  Input Sample Rate: %d Hz", AUDIO_INPUT_SAMPLE_RATE);
    ESP_LOGI(TAG, "  Output Sample Rate: %d Hz", AUDIO_OUTPUT_SAMPLE_RATE);
    ESP_LOGI(TAG, "  Mic WS: GPIO_%d, SCK: GPIO_%d, DIN: GPIO_%d",
             AUDIO_I2S_MIC_GPIO_WS, AUDIO_I2S_MIC_GPIO_SCK, AUDIO_I2S_MIC_GPIO_DIN);
    ESP_LOGI(TAG, "  Spk DOUT: GPIO_%d, BCLK: GPIO_%d, LRCK: GPIO_%d",
             AUDIO_I2S_SPK_GPIO_DOUT, AUDIO_I2S_SPK_GPIO_BCLK, AUDIO_I2S_SPK_GPIO_LRCK);

    ESP_LOGI(TAG, "Display ST7789:");
    ESP_LOGI(TAG, "  Size: %dx%d pixels", DISPLAY_WIDTH, DISPLAY_HEIGHT);
    ESP_LOGI(TAG, "  Backlight: GPIO_%d", DISPLAY_BACKLIGHT_PIN);
    ESP_LOGI(TAG, "  MOSI: GPIO_%d, CLK: GPIO_%d", DISPLAY_MOSI_PIN, DISPLAY_CLK_PIN);
    ESP_LOGI(TAG, "  DC: GPIO_%d, RST: GPIO_%d", DISPLAY_DC_PIN, DISPLAY_RST_PIN);
    ESP_LOGI(TAG, "  CS: %s", DISPLAY_CS_PIN == GPIO_NUM_NC ? "NC" : "GPIO_" + String(DISPLAY_CS_PIN));

    ESP_LOGI(TAG, "System Control:");
    ESP_LOGI(TAG, "  Boot Button: GPIO_%d", BOOT_BUTTON_GPIO);

    ESP_LOGI(TAG, "================================");
}