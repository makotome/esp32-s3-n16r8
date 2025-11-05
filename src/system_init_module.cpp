#include "system_init_module.h"

// 全局系统初始化实例
SystemInitModule systemInit;

SystemInitModule::SystemInitModule()
    : otto_robot(nullptr), voice_control(nullptr),
      serial_control(nullptr), voice_handler(nullptr),
      voice_enabled_flag(nullptr),
      otto_initialized(false), voice_initialized(false)
{
}

SystemInitModule::~SystemInitModule()
{
}

bool SystemInitModule::initializeSystem(OttoRobotModule *otto_robot_ptr,
                                        ESPSRVoiceControl *voice,
                                        SerialControlModule *serial,
                                        VoiceCommandHandler *handler,
                                        bool *voice_flag)
{
    // 保存模块指针
    otto_robot = otto_robot_ptr;
    voice_control = voice;
    serial_control = serial;
    voice_handler = handler;
    voice_enabled_flag = voice_flag;

    print_startup_banner();

    // 1. 初始化串口通信
    if (!init_serial_communication())
    {
        Serial.println("✗ 串口初始化失败");
        return false;
    }

    // 2. 初始化Otto机器人
    otto_initialized = init_otto_robot();

    // 3. 初始化语音识别系统
    voice_initialized = init_voice_recognition();
    if (voice_initialized && voice_enabled_flag)
    {
        *voice_enabled_flag = true;
    }

    // 4. 初始化控制模块
    init_control_modules();

    // 5. 打印初始化摘要
    print_initialization_summary();

    return otto_initialized; // 系统至少需要Otto初始化成功
}

bool SystemInitModule::init_serial_communication()
{
    // 初始化USB CDC串口通信
    Serial.begin(115200);

    // 等待USB串口连接
    unsigned long start_time = millis();
    while (!Serial && (millis() - start_time) < 5000)
    {
        delay(10);
    }

    if (Serial)
    {
        Serial.println("✓ USB CDC串口通信初始化成功");
        return true;
    }
    else
    {
        // 即使串口未连接也继续运行
        return true;
    }
}

bool SystemInitModule::init_otto_robot()
{
    Serial.println("\n--- 初始化Otto机器人模块 ---");

    if (!otto_robot)
    {
        Serial.println("✗ Otto机器人模块指针为空");
        return false;
    }

    bool otto_ok = otto_robot->init();
    if (otto_ok)
    {
        Serial.println("✓ Otto机器人模块初始化成功");
        otto_robot->print_otto_info();
        return true;
    }
    else
    {
        Serial.println("✗ Otto机器人模块初始化失败");
        Serial.println("请检查:");
        Serial.println("  1. 舵机连接是否正确");
        Serial.println("  2. 电源供应是否充足");
        Serial.println("  3. 引脚配置是否正确");
        return false;
    }
}

bool SystemInitModule::init_voice_recognition()
{
    Serial.println("\n--- 初始化ESP-SR语音识别系统 ---");

    if (!voice_control)
    {
        Serial.println("✗ 语音控制模块指针为空");
        return false;
    }

    printHardwareRequirements();

    bool voice_ok = voice_control->init();
    if (voice_ok)
    {
        Serial.println("✓ ESP-SR语音识别系统初始化成功");
        voice_control->startListening();
        voice_control->printAvailableCommands();
        return true;
    }
    else
    {
        Serial.println("✗ ESP-SR语音识别系统初始化失败");
        Serial.println("原因可能:");
        Serial.println("  1. 未检测到PSRAM");
        Serial.println("  2. 未连接ICS-43434麦克风");
        Serial.println("  3. 引脚连接错误");
        Serial.println("  4. ESP-SR库未正确安装");
        Serial.println("将继续使用串口控制模式");
        return false;
    }
}

void SystemInitModule::init_control_modules()
{
    Serial.println("\n--- 初始化控制模块 ---");

    // 初始化串口控制模块
    if (serial_control)
    {
        serial_control->init(otto_robot, voice_control, voice_enabled_flag);
        Serial.println("✓ 串口控制模块初始化完成");
    }

    // 初始化语音命令处理模块
    if (voice_handler)
    {
        voice_handler->init(otto_robot, voice_control);
        Serial.println("✓ 语音命令处理模块初始化完成");
    }
}

void SystemInitModule::print_startup_banner()
{
    Serial.println("\n=== ESP32-S3 Otto舵机测试系统 ===");
    Serial.printf("芯片型号: %s\n", ESP.getChipModel());
    Serial.printf("CPU频率: %d MHz\n", ESP.getCpuFreqMHz());
    Serial.printf("Flash大小: %d KB\n", ESP.getFlashChipSize() / 1024);
    Serial.printf("自由堆内存: %d KB\n", ESP.getFreeHeap() / 1024);

    if (ESP.getPsramSize() > 0)
    {
        Serial.printf("PSRAM大小: %d KB\n", ESP.getPsramSize() / 1024);
        Serial.printf("自由PSRAM: %d KB\n", ESP.getFreePsram() / 1024);
    }
    else
    {
        Serial.println("⚠️  警告: 未检测到PSRAM，语音识别可能无法工作");
    }
}

void SystemInitModule::print_initialization_summary()
{
    Serial.println("\n========== 系统初始化摘要 ==========");

    // Otto机器人状态
    Serial.print("Otto机器人: ");
    if (otto_initialized)
    {
        Serial.println("✅ 已初始化 - 可以执行动作");
    }
    else
    {
        Serial.println("❌ 初始化失败 - 请检查硬件连接");
    }

    // 语音识别状态
    Serial.print("ESP-SR语音识别: ");
    if (voice_initialized)
    {
        Serial.println("✅ 已初始化 - 说\"嗨乐鑫\"唤醒");
    }
    else
    {
        Serial.println("❌ 未初始化 - 仅支持串口控制");
        Serial.println("  输入 'voice on' 尝试启用语音控制");
    }

    // 控制方式
    Serial.println("\n可用的控制方式:");
    Serial.println("  🖥️  串口控制: 输入 'm' 查看命令菜单");
    if (voice_initialized)
    {
        Serial.println("  🎤 语音控制: 说\"嗨乐鑫\"唤醒Otto");
        Serial.println("  📋 语音菜单: 输入 'n' 查看语音命令");
    }

    Serial.println("\n系统初始化完成！");
    Serial.println("=====================================");

    // 显示主菜单
    if (serial_control)
    {
        delay(1000);
        serial_control->showMainMenu();
    }
}

void SystemInitModule::printSystemInfo()
{
    Serial.println("\n========== 详细系统信息 ==========");
    Serial.printf("芯片型号: %s\n", ESP.getChipModel());
    Serial.printf("芯片修订版: %d\n", ESP.getChipRevision());
    Serial.printf("CPU频率: %d MHz\n", ESP.getCpuFreqMHz());
    Serial.printf("Flash大小: %d KB\n", ESP.getFlashChipSize() / 1024);
    Serial.printf("Flash速度: %d MHz\n", ESP.getFlashChipSpeed() / 1000000);
    Serial.printf("自由堆内存: %d KB\n", ESP.getFreeHeap() / 1024);
    Serial.printf("最大分配块: %d KB\n", ESP.getMaxAllocHeap() / 1024);

    if (ESP.getPsramSize() > 0)
    {
        Serial.printf("PSRAM大小: %d KB\n", ESP.getPsramSize() / 1024);
        Serial.printf("自由PSRAM: %d KB\n", ESP.getFreePsram() / 1024);
        Serial.printf("最大PSRAM分配: %d KB\n", ESP.getMaxAllocPsram() / 1024);
    }
    else
    {
        Serial.println("PSRAM: 未检测到");
    }

    Serial.println("\n模块状态:");
    Serial.printf("Otto机器人: %s\n", otto_initialized ? "已初始化" : "未初始化");
    Serial.printf("ESP-SR语音: %s\n", voice_initialized ? "已初始化" : "未初始化");

    Serial.println("================================");
}

void SystemInitModule::printHardwareRequirements()
{
    Serial.println("硬件要求:");
    Serial.println("  麦克风: ICS-43434 I2S MEMS麦克风");
    Serial.println("  连接: WS->GPIO4, SCK->GPIO5, DIN->GPIO6");
    Serial.println("  电源: 3.3V, GND, L/R->GND");
    Serial.println("  Otto舵机: 4个180度舵机");
    Serial.println("  PSRAM: 至少4MB用于ESP-SR");
}