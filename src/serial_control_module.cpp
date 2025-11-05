#include "serial_control_module.h"
#include "pin_config.h"

// 全局串口控制实例
SerialControlModule serialControl;

SerialControlModule::SerialControlModule()
    : otto_robot(nullptr), voice_control(nullptr), voice_enabled_flag(nullptr)
{
}

SerialControlModule::~SerialControlModule()
{
}

void SerialControlModule::init(OttoRobotModule *otto_robot_ptr, ESPSRVoiceControl *voice, bool *voice_flag)
{
    otto_robot = otto_robot_ptr;
    voice_control = voice;
    voice_enabled_flag = voice_flag;
}

void SerialControlModule::processSerialInput()
{
    if (!Serial.available())
        return;

    String input = Serial.readStringUntil('\n');
    input.trim();

    if (input.length() == 0)
        return;

    // 处理语音系统命令
    if (input.startsWith("voice"))
    {
        handle_voice_system_commands(input);
        return;
    }

    // 处理trim调整命令
    if (parse_trim_command(input))
        return;

    // 处理舵机角度命令
    if (parse_servo_angle_command(input))
        return;

    // 处理单字符命令
    if (input.length() == 1)
    {
        char cmd = input.charAt(0);

        // 基本命令
        if (cmd == 'h' || cmd == 'w' || cmd == 's' || cmd == 'q' || cmd == 'i')
        {
            handle_basic_commands(cmd);
        }
        // 测试命令
        else if (cmd >= 'a' && cmd <= 'e')
        {
            handle_basic_commands(cmd);
        }
        // 高级命令
        else if (cmd == 't' || cmd == 'v' || cmd == 'z' || cmd == 'x' || cmd == 'm' || cmd == 'n')
        {
            handle_advanced_commands(cmd);
        }
        // 单独舵机命令提示
        else if (cmd >= '1' && cmd <= '4')
        {
            Serial.printf("单独测试舵机%c - 请输入格式: %c 角度 (例: %c 90)\n", cmd, cmd, cmd);
        }
        else
        {
            Serial.println("无效命令，输入 'm' 查看菜单");
        }
    }
    else
    {
        Serial.println("无效命令，输入 'm' 查看菜单");
    }
}

void SerialControlModule::handle_voice_system_commands(const String &input)
{
    if (!voice_control || !voice_enabled_flag)
    {
        Serial.println("错误：语音控制系统未初始化");
        return;
    }

    if (input == "voice on")
    {
        if (!*voice_enabled_flag)
        {
            bool voice_ok = voice_control->init();
            if (voice_ok)
            {
                *voice_enabled_flag = true;
                voice_control->startListening();
                Serial.println("✓ ESP-SR语音控制已启用");
                Serial.println("现在可以说 \"嗨乐鑫\" 来唤醒Otto了！");
            }
            else
            {
                Serial.println("✗ ESP-SR语音识别系统初始化失败");
            }
        }
        else
        {
            *voice_enabled_flag = true;
            voice_control->startListening();
            Serial.println("✓ ESP-SR语音控制已重新启用");
        }
    }
    else if (input == "voice off")
    {
        *voice_enabled_flag = false;
        voice_control->stopListening();
        Serial.println("✓ ESP-SR语音控制已禁用");
    }
    else if (input == "voice status")
    {
        voice_control->printStatus();
    }
    else if (input == "voice commands")
    {
        voice_control->printAvailableCommands();
    }
    else if (input == "voice menu")
    {
        print_voice_control_menu();
    }
    else
    {
        Serial.println("未知的语音命令，输入 'voice menu' 查看帮助");
    }
}

bool SerialControlModule::parse_trim_command(const String &input)
{
    // 处理trim调整命令 (如 "ll +5", "rf -3")
    if (input.length() >= 4 && (input.startsWith("ll ") || input.startsWith("lf ") ||
                                input.startsWith("rl ") || input.startsWith("rf ")))
    {
        String servo_type = input.substring(0, 2);
        int adjustment = input.substring(3).toInt();

        if (adjustment >= -30 && adjustment <= 30)
        {
            if (!otto_robot || !otto_robot->is_initialized())
            {
                Serial.println("错误：Otto未初始化");
                return true;
            }

            if (servo_type == "ll")
            {
                Serial.printf("调整左腿trim: %+d\n", adjustment);
                otto_robot->adjust_left_leg_trim(adjustment);
            }
            else if (servo_type == "lf")
            {
                Serial.printf("调整左脚trim: %+d\n", adjustment);
                otto_robot->adjust_left_foot_trim(adjustment);
            }
            else if (servo_type == "rl")
            {
                Serial.printf("调整右腿trim: %+d\n", adjustment);
                otto_robot->adjust_right_leg_trim(adjustment);
            }
            else if (servo_type == "rf")
            {
                Serial.printf("调整右脚trim: %+d\n", adjustment);
                otto_robot->adjust_right_foot_trim(adjustment);
            }
        }
        else
        {
            Serial.println("错误：trim调整值应在-30到+30之间");
        }
        return true;
    }
    return false;
}

bool SerialControlModule::parse_servo_angle_command(const String &input)
{
    // 处理带参数的命令 (如 "1 90" - 舵机1设置到90度)
    int spaceIndex = input.indexOf(' ');
    if (spaceIndex > 0)
    {
        int servo_num = input.substring(0, spaceIndex).toInt();
        int angle = input.substring(spaceIndex + 1).toInt();

        if (servo_num >= 1 && servo_num <= 4 && angle >= 0 && angle <= 180)
        {
            test_single_servo(servo_num - 1, angle);
            return true;
        }
        else
        {
            Serial.println("错误：舵机编号应为1-4，角度应为0-180");
            return true;
        }
    }
    return false;
}

void SerialControlModule::handle_basic_commands(char cmd)
{
    if (!otto_robot)
    {
        Serial.println("错误：Otto机器人未初始化");
        return;
    }

    switch (cmd)
    {
    case 'h':
        Serial.println("复位到Home位置");
        if (otto_robot->is_initialized())
            otto_robot->home();
        break;

    case 'w':
        Serial.println("Otto前进 (2步)");
        if (otto_robot->is_initialized())
            otto_robot->walk_forward(2);
        break;

    case 's':
        Serial.println("Otto后退 (2步)");
        if (otto_robot->is_initialized())
            otto_robot->walk_backward(2);
        break;

    case 'q':
        Serial.println("Otto太空步向左 (moonwalk left)");
        if (otto_robot->is_initialized())
            otto_robot->moonwalker_left(2);
        break;

    case 'i':
        Serial.println("显示舵机信息");
        if (otto_robot->is_initialized())
            otto_robot->print_servo_positions();
        break;

    case 'a':
        Serial.println("测试所有舵机 - 0度");
        test_all_servos_angle(0);
        break;

    case 'b':
        Serial.println("测试所有舵机 - 45度");
        test_all_servos_angle(45);
        break;

    case 'c':
        Serial.println("测试所有舵机 - 90度");
        test_all_servos_angle(90);
        break;

    case 'd':
        Serial.println("测试所有舵机 - 135度");
        test_all_servos_angle(135);
        break;

    case 'e':
        Serial.println("测试所有舵机 - 180度");
        test_all_servos_angle(180);
        break;
    }
}

void SerialControlModule::handle_advanced_commands(char cmd)
{
    switch (cmd)
    {
    case 't':
        Serial.println("执行舵机扫描测试");
        servo_sweep_test();
        break;

    case 'v':
        Serial.println("验证舵机连接和移动");
        if (otto_robot && otto_robot->is_initialized())
        {
            Serial.println("测试左腿舵机 (Pin " + String(LEFT_LEG_PIN) + ")...");
            int test_pos[4] = {60, 90, 90, 90}; // 只移动左腿到60度
            otto_robot->move_servos(1000, test_pos);
            delay(2000);

            test_pos[0] = 120; // 移动左腿到120度
            otto_robot->move_servos(1000, test_pos);
            delay(2000);

            test_pos[0] = 90; // 回到90度
            otto_robot->move_servos(1000, test_pos);
            Serial.println("左腿舵机测试完成");
        }
        break;

    case 'z':
        Serial.println("保存当前trim到EEPROM");
        if (otto_robot && otto_robot->is_initialized())
            otto_robot->save_trims_to_eeprom();
        break;

    case 'x':
        Serial.println("清空所有trim值 (设为0)");
        if (otto_robot && otto_robot->is_initialized())
            otto_robot->clear_trims_from_eeprom();
        break;

    case 'm':
        print_servo_test_menu();
        break;

    case 'n':
        print_voice_control_menu();
        break;
    }
}

void SerialControlModule::test_single_servo(int servo_index, int angle)
{
    if (!otto_robot || !otto_robot->is_initialized())
    {
        Serial.println("错误：Otto未初始化");
        return;
    }

    const char *servo_names[] = {"左腿", "右腿", "左脚", "右脚"};
    int servo_pins[] = {LEFT_LEG_PIN, RIGHT_LEG_PIN, LEFT_FOOT_PIN, RIGHT_FOOT_PIN};

    Serial.printf("设置舵机%d(%s, Pin %d)到%d度\n",
                  servo_index + 1, servo_names[servo_index], servo_pins[servo_index], angle);

    // 创建位置数组，只改变指定舵机
    int positions[4] = {90, 90, 90, 90}; // 其他舵机保持90度
    positions[servo_index] = angle;

    // 移动舵机
    otto_robot->move_servos(1000, positions);

    Serial.printf("完成：舵机%d已设置到%d度\n", servo_index + 1, angle);
}

void SerialControlModule::test_all_servos_angle(int angle)
{
    if (!otto_robot || !otto_robot->is_initialized())
    {
        Serial.println("错误：Otto未初始化");
        return;
    }

    Serial.printf("设置所有舵机到%d度\n", angle);

    int positions[4] = {angle, angle, angle, angle};
    otto_robot->move_servos(1500, positions);

    Serial.printf("完成：所有舵机已设置到%d度\n", angle);
    Serial.println("请观察每个舵机的位置是否正确");
}

void SerialControlModule::servo_sweep_test()
{
    if (!otto_robot || !otto_robot->is_initialized())
    {
        Serial.println("错误：Otto未初始化");
        return;
    }

    Serial.println("开始舵机扫描测试...");
    Serial.println("每个舵机将从0度扫描到180度");

    const char *servo_names[] = {"左腿", "右腿", "左脚", "右脚"};

    for (int servo = 0; servo < 4; servo++)
    {
        Serial.printf("\n测试舵机%d(%s):\n", servo + 1, servo_names[servo]);

        // 扫描角度：0, 45, 90, 135, 180
        int test_angles[] = {0, 45, 90, 135, 180};

        for (int i = 0; i < 5; i++)
        {
            int angle = test_angles[i];
            Serial.printf("  设置到%d度...", angle);

            test_single_servo(servo, angle);
            delay(2000); // 等待2秒观察

            Serial.println(" 完成");
        }

        // 回到90度
        test_single_servo(servo, 90);
        delay(1000);
    }

    Serial.println("\n舵机扫描测试完成！");
    Serial.println("所有舵机已回到90度位置");
}

void SerialControlModule::showMainMenu()
{
    print_servo_test_menu();
}

void SerialControlModule::showVoiceMenu()
{
    print_voice_control_menu();
}

void SerialControlModule::print_servo_test_menu()
{
    Serial.println("\n========== Otto机器人控制菜单 ==========");
    Serial.println("基本命令:");
    Serial.println("  h - 回到Home位置 (所有舵机90度)");
    Serial.println("  m - 显示此菜单");
    Serial.println("  n - 显示语音控制菜单");
    Serial.println("  i - 显示舵机信息");
    Serial.println("");
    Serial.println("Otto动作:");
    Serial.println("  w - 前进 (2步)");
    Serial.println("  s - 后退 (2步)");
    Serial.println("  q - 太空步向左 (moonwalk left)");
    Serial.println("");
    Serial.println("🎤 ESP-SR语音控制:");
    if (voice_enabled_flag && *voice_enabled_flag)
    {
        Serial.println("  状态: ✅ 已启用 - 说\"嗨乐鑫\"唤醒");
        Serial.println("  voice off      - 禁用语音控制");
        Serial.println("  voice status   - 查看语音系统状态");
        Serial.println("  voice commands - 查看支持的中文命令");
    }
    else
    {
        Serial.println("  状态: ❌ 未启用");
        Serial.println("  voice on       - 启用ESP-SR语音控制");
    }
    Serial.println("  voice menu     - 显示ESP-SR语音控制详细菜单");
    Serial.println("角度测试:");
    Serial.println("  a - 所有舵机设为0度");
    Serial.println("  b - 所有舵机设为45度");
    Serial.println("  c - 所有舵机设为90度");
    Serial.println("  d - 所有舵机设为135度");
    Serial.println("  e - 所有舵机设为180度");
    Serial.println("");
    Serial.println("单独舵机控制 (格式: 舵机号 角度):");
    Serial.println("  1 90  - 舵机1(左腿)设为90度");
    Serial.println("  2 45  - 舵机2(右腿)设为45度");
    Serial.println("  3 135 - 舵机3(左脚)设为135度");
    Serial.println("  4 0   - 舵机4(右脚)设为0度");
    Serial.println("");
    Serial.println("Trim调整 (格式: 舵机代码 偏移值，自动保存):");
    Serial.println("  ll +5  - 左腿trim增加5 (自动保存)");
    Serial.println("  lf -3  - 左脚trim减少3 (自动保存)");
    Serial.println("  rl +2  - 右腿trim增加2 (自动保存)");
    Serial.println("  rf -1  - 右脚trim减少1 (自动保存)");
    Serial.println("");
    Serial.println("高级测试:");
    Serial.println("  t - 舵机扫描测试 (0-180度)");
    Serial.println("  v - 验证舵机连接 (测试左腿移动)");
    Serial.println("  z - 手动保存trim到EEPROM (trim调整已自动保存)");
    Serial.println("  x - 清空所有trim值 (重置为0)");
    Serial.println("");
    Serial.println("舵机对应关系:");
    Serial.println("  舵机1: 左腿  (Pin " + String(LEFT_LEG_PIN) + ")");
    Serial.println("  舵机2: 右腿  (Pin " + String(RIGHT_LEG_PIN) + ")");
    Serial.println("  舵机3: 左脚  (Pin " + String(LEFT_FOOT_PIN) + ")");
    Serial.println("  舵机4: 右脚  (Pin " + String(RIGHT_FOOT_PIN) + ")");
    Serial.println("=====================================");
}

void SerialControlModule::print_voice_control_menu()
{
    Serial.println("\n========== ESP-SR语音识别系统 ==========");
    Serial.println("硬件连接 (ICS-43434 I2S MEMS麦克风):");
    Serial.println("  VDD  -> 3.3V");
    Serial.println("  GND  -> GND");
    Serial.println("  WS   -> GPIO4  (字选择)");
    Serial.println("  SCK  -> GPIO5  (串行时钟)");
    Serial.println("  DIN  -> GPIO6  (数据输入)");
    Serial.println("  L/R  -> GND    (选择左声道)");
    Serial.println("");

    if (voice_enabled_flag && *voice_enabled_flag)
    {
        Serial.println("✅ ESP-SR语音控制系统状态: 已启用");
        Serial.println("");
        Serial.println("🎵 中文语音控制方法:");
        Serial.println("1. 先说唤醒词: \"嗨乐鑫\"");
        Serial.println("2. 等待系统响应 (约1秒)");
        Serial.println("3. 清晰说出命令词");
        Serial.println("4. Otto执行相应动作");
        Serial.println("");
        Serial.println("📋 支持的中文命令:");
        Serial.println("基本移动:");
        Serial.println("  \"前进\"     - Otto前进两步");
        Serial.println("  \"后退\"     - Otto后退两步");
        Serial.println("  \"左转\"     - Otto左转");
        Serial.println("  \"右转\"     - Otto右转");
        Serial.println("  \"停止\"     - Otto停止动作");
        Serial.println("  \"回家\"     - Otto回到初始位置");
        Serial.println("");
        Serial.println("高级动作:");
        Serial.println("  \"跳舞\"     - Otto跳舞表演");
        Serial.println("  \"太空步\"   - Otto月球漫步");
        Serial.println("  \"摇腿\"     - Otto摇腿动作");
        Serial.println("  \"摆动\"     - Otto左右摆动");
        Serial.println("  \"踮脚\"     - Otto踮脚摆动");
        Serial.println("  \"向左弯\"   - Otto向左弯曲");
        Serial.println("  \"向右弯\"   - Otto向右弯曲");
        Serial.println("  \"上下\"     - Otto上下摆动");
        Serial.println("  \"抖动\"     - Otto快速抖动");
        Serial.println("");
        Serial.println("表情动作:");
        Serial.println("  \"高兴\"     - Otto高兴表情");
        Serial.println("  \"伤心\"     - Otto伤心表情");
        Serial.println("  \"困惑\"     - Otto困惑表情");
        Serial.println("  \"爱心\"     - Otto爱心表情");
        Serial.println("  \"生气\"     - Otto生气表情");
        Serial.println("  \"睡觉\"     - Otto睡觉表情");
        Serial.println("  \"挥手\"     - Otto挥手致意");
        Serial.println("  \"胜利\"     - Otto胜利手势");
        Serial.println("");
        Serial.println("组合动作:");
        Serial.println("  \"巡逻\"     - Otto执行巡逻任务");
        Serial.println("  \"探索\"     - Otto探索周围环境");
        Serial.println("  \"表演\"     - Otto展示所有技能");
        Serial.println("");
        Serial.println("系统控制:");
        Serial.println("  \"大声点\"   - 增强检测灵敏度");
        Serial.println("  \"小声点\"   - 降低检测灵敏度");
        Serial.println("  \"快一点\"   - 提高动作速度");
        Serial.println("  \"慢一点\"   - 降低动作速度");
        Serial.println("  \"状态\"     - 显示系统状态");
        Serial.println("");
        Serial.println("💡 使用技巧:");
        Serial.println("  • 距离麦克风30-50cm");
        Serial.println("  • 发音清晰，语速适中");
        Serial.println("  • 保持安静的环境");
        Serial.println("  • 命令间隔至少2秒");
        Serial.println("  • 支持中文普通话识别");
    }
    else
    {
        Serial.println("❌ ESP-SR语音控制系统状态: 未启用或未初始化");
        Serial.println("");
        Serial.println("故障排除:");
        Serial.println("  1. 检查PSRAM是否可用");
        Serial.println("  2. 检查ICS-43434麦克风连接");
        Serial.println("  3. 确认引脚连接正确");
        Serial.println("  4. 检查3.3V电源供应");
        Serial.println("  5. 确认ESP-SR库正确安装");
        Serial.println("  6. 输入 'voice on' 尝试启用");
    }

    Serial.println("");
    Serial.println("🎛️ ESP-SR控制命令:");
    Serial.println("  voice on       - 启用ESP-SR语音控制");
    Serial.println("  voice off      - 禁用ESP-SR语音控制");
    Serial.println("  voice status   - 显示语音系统详细状态");
    Serial.println("  voice commands - 显示支持的中文命令列表");
    Serial.println("  voice menu     - 显示此菜单");
    Serial.println("");
    Serial.println("📊 系统要求:");
    Serial.println("  • ESP32-S3 (支持PSRAM)");
    Serial.println("  • 最少4MB PSRAM");
    Serial.println("  • ESP-SR库 v0.0.0+");
    Serial.println("  • Arduino框架");
    Serial.println("  • PlatformIO构建系统");
    Serial.println("=====================================");
}

void SerialControlModule::print_system_info()
{
    Serial.println("\n========== 系统信息 ==========");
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
        Serial.println("PSRAM: 未检测到");
    }

    Serial.println("=============================");
}