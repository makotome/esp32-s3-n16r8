#ifndef SYSTEM_INIT_MODULE_H
#define SYSTEM_INIT_MODULE_H

#include <Arduino.h>
#include "otto_robot_module.h"
#include "esp_sr_voice_control.h"
#include "serial_control_module.h"
#include "voice_command_handler.h"

// 系统初始化模块类
class SystemInitModule
{
private:
    // 模块指针
    OttoRobotModule *otto_robot;
    ESPSRVoiceControl *voice_control;
    SerialControlModule *serial_control;
    VoiceCommandHandler *voice_handler;

    // 状态标志
    bool *voice_enabled_flag;
    bool otto_initialized;
    bool voice_initialized;

    // 私有初始化方法
    bool init_serial_communication();
    bool init_otto_robot();
    bool init_voice_recognition();
    void init_control_modules();
    void print_startup_banner();
    void print_initialization_summary();

public:
    SystemInitModule();
    ~SystemInitModule();

    // 主要初始化函数
    bool initializeSystem(OttoRobotModule *otto_robot_ptr,
                          ESPSRVoiceControl *voice,
                          SerialControlModule *serial,
                          VoiceCommandHandler *handler,
                          bool *voice_flag);

    // 状态查询
    bool isOttoInitialized() const { return otto_initialized; }
    bool isVoiceInitialized() const { return voice_initialized; }
    bool isSystemReady() const { return otto_initialized; }

    // 系统信息
    void printSystemInfo();
    void printHardwareRequirements();
};

// 全局系统初始化实例
extern SystemInitModule systemInit;

#endif // SYSTEM_INIT_MODULE_H