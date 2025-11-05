#include <Arduino.h>
#include "otto_robot_module.h"
#include "esp_sr_voice_control.h"
#include "serial_control_module.h"
#include "voice_command_handler.h"

// 全局模块实例
OttoRobotModule otto_robot;
ESPSRVoiceControl voice_control;
SerialControlModule serial_control;
VoiceCommandHandler voice_handler;
bool voice_enabled = false;

void setup()
{
    Serial.begin(115200);
    delay(2000);

    Serial.println("\n=== ESP32-S3-N16R8 Otto机器人系统 ===");
    Serial.printf("芯片型号: %s\n", ESP.getChipModel());
    Serial.printf("CPU频率: %d MHz\n", ESP.getCpuFreqMHz());
    Serial.printf("Flash大小: %d MB\n", ESP.getFlashChipSize() / (1024 * 1024));

    // 检查PSRAM
    if (ESP.getPsramSize() > 0)
    {
        Serial.printf("PSRAM大小: %d MB\n", ESP.getPsramSize() / (1024 * 1024));
        Serial.printf("可用PSRAM: %d KB\n", ESP.getFreePsram() / 1024);
        Serial.println("✅ PSRAM检测成功");
    }
    else
    {
        Serial.println("❌ 未检测到PSRAM - 语音识别将无法使用");
    }

    Serial.println("\n--- 系统初始化开始 ---");

    // 1. 初始化Otto机器人
    Serial.println("初始化Otto机器人...");
    if (!otto_robot.init())
    {
        Serial.println("❌ Otto机器人初始化失败");
        while (1)
            delay(1000);
    }
    Serial.println("✅ Otto机器人初始化成功");

    // 2. 初始化语音识别（可选）
    Serial.println("初始化ESP-SR语音识别...");
    if (voice_control.init())
    {
        Serial.println("✅ 语音识别初始化成功");
        voice_enabled = true;
        voice_control.startListening();
    }
    else
    {
        Serial.println("⚠️  语音识别初始化失败，将使用串口控制");
        voice_enabled = false;
    }

    // 3. 初始化控制模块
    serial_control.init(&otto_robot, &voice_control, &voice_enabled);
    voice_handler.init(&otto_robot, &voice_control);

    Serial.println("✅ 系统初始化完成");
    Serial.println("=== Otto机器人就绪 ===");
    Serial.println("支持串口控制和语音控制");
    Serial.println("输入 m 查看串口命令");
}

void loop()
{
    // 处理串口输入（串口控制）
    serial_control.processSerialInput();

    // 处理语音命令（语音控制）
    voice_handler.processVoiceCommands();

    delay(10); // 小延时避免看门狗重置
}
