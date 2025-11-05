#ifndef VOICE_COMMAND_HANDLER_H
#define VOICE_COMMAND_HANDLER_H

#include <Arduino.h>
#include "otto_robot_module.h"
#include "esp_sr_voice_control.h"

// 语音命令处理模块类
class VoiceCommandHandler
{
private:
    OttoRobotModule *otto_robot;
    ESPSRVoiceControl *voice_control;

    // 状态变量
    unsigned long last_voice_check;
    unsigned long voice_check_interval;

    // 私有方法
    void execute_wake_up_command();
    void execute_movement_command(OttoVoiceCommand cmd);
    void execute_action_command(OttoVoiceCommand cmd);
    void execute_expression_command(OttoVoiceCommand cmd);
    void execute_combination_command(OttoVoiceCommand cmd);
    void execute_system_command(OttoVoiceCommand cmd);
    void play_feedback_sound(OttoVoiceCommand cmd);
    void print_command_executed(OttoVoiceCommand cmd);

public:
    VoiceCommandHandler();
    ~VoiceCommandHandler();

    // 初始化
    void init(OttoRobotModule *otto_robot_ptr, ESPSRVoiceControl *voice);

    // 主要处理函数
    void processVoiceCommands();

    // 配置
    void setCheckInterval(unsigned long interval_ms);

    // 命令处理
    void handleVoiceCommand(OttoVoiceCommand cmd);

    // 状态查询
    bool isReadyToProcess() const;
};

// 全局语音命令处理实例
extern VoiceCommandHandler voiceHandler;

#endif // VOICE_COMMAND_HANDLER_H