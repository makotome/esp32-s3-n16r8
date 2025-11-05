#ifndef SERIAL_CONTROL_MODULE_H
#define SERIAL_CONTROL_MODULE_H

#include <Arduino.h>
#include "otto_robot_module.h"

// 串口控制模块类
class SerialControlModule
{
private:
    OttoRobotModule *otto_robot;
    bool *voice_enabled_flag;

    // 私有辅助函数
    void print_servo_test_menu();
    void print_voice_control_menu();
    void test_single_servo(int servo_index, int angle);
    void test_all_servos_angle(int angle);
    void servo_sweep_test();
    bool parse_trim_command(const String &input);
    bool parse_servo_angle_command(const String &input);
    void handle_basic_commands(char cmd);
    void handle_advanced_commands(char cmd);

public:
    SerialControlModule();
    ~SerialControlModule();

    // 初始化
    void init(OttoRobotModule *otto_robot_ptr, bool *voice_flag);

    // 主要处理函数
    void processSerialInput();

    // 菜单显示
    void showMainMenu();
    void showVoiceMenu();

    // 工具函数
    void print_system_info();
};

// 全局串口控制实例
extern SerialControlModule serialControl;

#endif // SERIAL_CONTROL_MODULE_H