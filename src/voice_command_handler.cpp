#include "voice_command_handler.h"

// 全局语音命令处理实例
VoiceCommandHandler voiceHandler;

VoiceCommandHandler::VoiceCommandHandler()
    : otto_robot(nullptr), voice_control(nullptr),
      last_voice_check(0), voice_check_interval(100)
{
}

VoiceCommandHandler::~VoiceCommandHandler()
{
}

void VoiceCommandHandler::init(OttoRobotModule *otto_robot_ptr, ESPSRVoiceControl *voice)
{
    otto_robot = otto_robot_ptr;
    voice_control = voice;
    last_voice_check = 0;
}

void VoiceCommandHandler::processVoiceCommands()
{
    if (!voice_control || !isReadyToProcess())
        return;

    // 检查是否有新的语音命令
    if (millis() - last_voice_check > voice_check_interval)
    {
        if (voice_control->hasNewCommand())
        {
            OttoVoiceCommand voiceCmd = voice_control->getLastCommand();
            if (voiceCmd != OTTO_CMD_NONE)
            {
                handleVoiceCommand(voiceCmd);
            }
        }
        last_voice_check = millis();
    }
}

void VoiceCommandHandler::setCheckInterval(unsigned long interval_ms)
{
    voice_check_interval = interval_ms;
}

void VoiceCommandHandler::handleVoiceCommand(OttoVoiceCommand cmd)
{
    if (!otto_robot || !otto_robot->is_initialized())
    {
        Serial.println("错误：Otto未初始化，无法执行语音命令");
        return;
    }

    print_command_executed(cmd);

    switch (cmd)
    {
    case OTTO_CMD_WAKE_UP:
        execute_wake_up_command();
        break;

    // 基本移动命令
    case OTTO_CMD_FORWARD:
    case OTTO_CMD_BACKWARD:
    case OTTO_CMD_LEFT:
    case OTTO_CMD_RIGHT:
        execute_movement_command(cmd);
        break;

    // 高级动作命令
    case OTTO_CMD_DANCE:
    case OTTO_CMD_MOONWALK:
    case OTTO_CMD_SHAKE_LEG:
    case OTTO_CMD_SWING:
    case OTTO_CMD_TIPTOE:
    case OTTO_CMD_BEND_LEFT:
    case OTTO_CMD_BEND_RIGHT:
    case OTTO_CMD_UP_DOWN:
    case OTTO_CMD_JITTER:
        execute_action_command(cmd);
        break;

    // 表情动作命令
    case OTTO_CMD_HAPPY:
    case OTTO_CMD_SAD:
    case OTTO_CMD_CONFUSED:
    case OTTO_CMD_LOVE:
    case OTTO_CMD_ANGRY:
    case OTTO_CMD_SLEEPING:
    case OTTO_CMD_WAVE:
    case OTTO_CMD_VICTORY:
        execute_expression_command(cmd);
        break;

    // 组合动作命令
    case OTTO_CMD_PATROL:
    case OTTO_CMD_EXPLORE:
    case OTTO_CMD_SHOW_OFF:
        execute_combination_command(cmd);
        break;

    // 系统控制命令
    case OTTO_CMD_STOP:
    case OTTO_CMD_HOME:
    case OTTO_CMD_VOLUME_UP:
    case OTTO_CMD_VOLUME_DOWN:
    case OTTO_CMD_FASTER:
    case OTTO_CMD_SLOWER:
    case OTTO_CMD_STATUS:
        execute_system_command(cmd);
        break;

    default:
        Serial.println("❓ 未知的语音命令");
        break;
    }

    Serial.println("准备接收下一个语音命令...\n");
}

void VoiceCommandHandler::execute_wake_up_command()
{
    Serial.println("🎵 Otto已唤醒，请说出中文命令...");

    // 可以添加LED指示或蜂鸣器提示
    // 这里先用舵机做一个简单的"点头"动作表示唤醒
    if (otto_robot && otto_robot->is_initialized())
    {
        // 简单的点头动作：轻微前倾再回正
        int nod_positions[4] = {85, 95, 90, 90}; // 轻微前倾
        otto_robot->move_servos(300, nod_positions);
        delay(300);

        int home_positions[4] = {90, 90, 90, 90}; // 回正
        otto_robot->move_servos(300, home_positions);
    }
}

void VoiceCommandHandler::execute_movement_command(OttoVoiceCommand cmd)
{
    switch (cmd)
    {
    case OTTO_CMD_FORWARD:
        Serial.println("🚶 执行: Otto前进");
        otto_robot->walk_forward(2);
        Serial.println("✅ 前进完成");
        break;

    case OTTO_CMD_BACKWARD:
        Serial.println("🚶 执行: Otto后退");
        otto_robot->walk_backward(2);
        Serial.println("✅ 后退完成");
        break;

    case OTTO_CMD_LEFT:
        Serial.println("↩️ 执行: Otto左转");
        otto_robot->turn_left(2);
        Serial.println("✅ 左转完成");
        break;

    case OTTO_CMD_RIGHT:
        Serial.println("↪️ 执行: Otto右转");
        otto_robot->turn_right(2);
        Serial.println("✅ 右转完成");
        break;

    default:
        break;
    }
}

void VoiceCommandHandler::execute_action_command(OttoVoiceCommand cmd)
{
    switch (cmd)
    {
    case OTTO_CMD_DANCE:
        Serial.println("💃 执行: Otto跳舞表演");
        // 执行完整的舞蹈序列
        otto_robot->moonwalker_left(2);
        delay(500);
        otto_robot->moonwalker_right(2);
        delay(500);
        otto_robot->swing(2);
        delay(500);
        otto_robot->swing(2);
        delay(500);
        otto_robot->moonwalker_left(1);
        Serial.println("✅ 跳舞表演完成");
        break;

    case OTTO_CMD_MOONWALK:
        Serial.println("🌙 执行: Otto太空步");
        otto_robot->moonwalker_left(2);
        delay(500);
        otto_robot->moonwalker_right(2);
        Serial.println("✅ 太空步完成");
        break;

    case OTTO_CMD_SHAKE_LEG:
        Serial.println("🦵 执行: Otto摇腿");
        otto_robot->shake_left(1);
        delay(1000);
        otto_robot->shake_right(1);
        Serial.println("✅ 摇腿完成");
        break;

    case OTTO_CMD_SWING:
        Serial.println("🎵 执行: Otto摆动");
        otto_robot->swing(3);
        Serial.println("✅ 摆动完成");
        break;

    case OTTO_CMD_TIPTOE:
        Serial.println("👟 执行: Otto踮脚摆动");
        otto_robot->tiptoe_swing(3);
        Serial.println("✅ 踮脚摆动完成");
        break;

    case OTTO_CMD_BEND_LEFT:
        Serial.println("↙️ 执行: Otto向左弯");
        otto_robot->bend_left(2);
        Serial.println("✅ 向左弯完成");
        break;

    case OTTO_CMD_BEND_RIGHT:
        Serial.println("↘️ 执行: Otto向右弯");
        otto_robot->bend_right(2);
        Serial.println("✅ 向右弯完成");
        break;

    case OTTO_CMD_UP_DOWN:
        Serial.println("⬆️⬇️ 执行: Otto上下摆动");
        otto_robot->up_down(3);
        Serial.println("✅ 上下摆动完成");
        break;

    case OTTO_CMD_JITTER:
        Serial.println("📳 执行: Otto抖动");
        otto_robot->jitter(3);
        Serial.println("✅ 抖动完成");
        break;

    default:
        break;
    }
}

void VoiceCommandHandler::execute_system_command(OttoVoiceCommand cmd)
{
    switch (cmd)
    {
    case OTTO_CMD_STOP:
        Serial.println("🛑 执行: Otto停止");
        otto_robot->home();
        Serial.println("✅ 已停止并回到初始位置");
        break;

    case OTTO_CMD_HOME:
        Serial.println("🏠 执行: Otto回家");
        otto_robot->home();
        Serial.println("✅ 已回到初始位置");
        break;

    case OTTO_CMD_VOLUME_UP:
        Serial.println("🔊 执行: 增强检测灵敏度");
        if (voice_control)
        {
            voice_control->setWakeWordTimeout(8000); // 延长唤醒超时
            Serial.println("✅ 检测灵敏度已增强");
        }
        break;

    case OTTO_CMD_VOLUME_DOWN:
        Serial.println("🔉 执行: 降低检测灵敏度");
        if (voice_control)
        {
            voice_control->setWakeWordTimeout(3000); // 缩短唤醒超时
            Serial.println("✅ 检测灵敏度已降低");
        }
        break;

    case OTTO_CMD_FASTER:
        Serial.println("⚡ 执行: 提高动作速度");
        otto_robot->set_speed(800); // 更快的速度
        Serial.println("✅ 动作速度已提高");
        break;

    case OTTO_CMD_SLOWER:
        Serial.println("🐌 执行: 降低动作速度");
        otto_robot->set_speed(1500); // 更慢的速度
        Serial.println("✅ 动作速度已降低");
        break;

    case OTTO_CMD_STATUS:
        Serial.println("📊 执行: 显示Otto状态");
        otto_robot->print_otto_info();
        otto_robot->print_servo_positions();
        if (voice_control)
        {
            voice_control->printStatus();
        }
        Serial.println("✅ 状态信息已显示");
        break;

    default:
        break;
    }
}

void VoiceCommandHandler::execute_expression_command(OttoVoiceCommand cmd)
{
    switch (cmd)
    {
    case OTTO_CMD_HAPPY:
        Serial.println("😊 执行: Otto高兴表情");
        otto_robot->happy_face();
        Serial.println("✅ 高兴表情完成");
        break;

    case OTTO_CMD_SAD:
        Serial.println("😢 执行: Otto伤心表情");
        otto_robot->sad_face();
        Serial.println("✅ 伤心表情完成");
        break;

    case OTTO_CMD_CONFUSED:
        Serial.println("😕 执行: Otto困惑表情");
        otto_robot->confused_face();
        Serial.println("✅ 困惑表情完成");
        break;

    case OTTO_CMD_LOVE:
        Serial.println("💖 执行: Otto爱心表情");
        otto_robot->love_face();
        Serial.println("✅ 爱心表情完成");
        break;

    case OTTO_CMD_ANGRY:
        Serial.println("😠 执行: Otto生气表情");
        otto_robot->angry_face();
        Serial.println("✅ 生气表情完成");
        break;

    case OTTO_CMD_SLEEPING:
        Serial.println("😴 执行: Otto睡觉表情");
        otto_robot->sleeping_face();
        Serial.println("✅ 睡觉表情完成");
        break;

    case OTTO_CMD_WAVE:
        Serial.println("👋 执行: Otto挥手");
        otto_robot->wave_gesture();
        Serial.println("✅ 挥手完成");
        break;

    case OTTO_CMD_VICTORY:
        Serial.println("✌️ 执行: Otto胜利手势");
        otto_robot->victory_gesture();
        Serial.println("✅ 胜利手势完成");
        break;

    default:
        break;
    }
}

void VoiceCommandHandler::execute_combination_command(OttoVoiceCommand cmd)
{
    switch (cmd)
    {
    case OTTO_CMD_PATROL:
        Serial.println("🚶‍♂️ 执行: Otto巡逻模式");
        // 巡逻序列：前进-右转-前进-左转-前进-180度转-前进
        otto_robot->walk_forward(3);
        delay(500);
        otto_robot->turn_right(2);
        delay(500);
        otto_robot->walk_forward(3);
        delay(500);
        otto_robot->turn_left(2);
        delay(500);
        otto_robot->walk_forward(2);
        delay(500);
        otto_robot->turn_right(4); // 180度转弯
        delay(500);
        otto_robot->walk_forward(2);
        otto_robot->home();
        Serial.println("✅ 巡逻模式完成");
        break;

    case OTTO_CMD_EXPLORE:
        Serial.println("🔍 执行: Otto探索模式");
        // 探索序列：随机移动和动作组合
        otto_robot->walk_forward(2);
        delay(300);
        otto_robot->moonwalker_left(1);
        delay(300);
        otto_robot->turn_right(1);
        delay(300);
        otto_robot->swing(2);
        delay(300);
        otto_robot->walk_backward(1);
        delay(300);
        otto_robot->shake_left(1);
        delay(300);
        otto_robot->turn_left(2);
        delay(300);
        otto_robot->up_down(2);
        otto_robot->home();
        Serial.println("✅ 探索模式完成");
        break;

    case OTTO_CMD_SHOW_OFF:
        Serial.println("🎭 执行: Otto技能展示");
        // 技能展示：展示所有技能
        Serial.println("  - 基本移动技能");
        otto_robot->walk_forward(2);
        delay(500);
        otto_robot->walk_backward(2);
        delay(500);
        otto_robot->turn_left(2);
        delay(500);
        otto_robot->turn_right(2);
        delay(500);

        Serial.println("  - 高级动作技能");
        otto_robot->moonwalker_left(2);
        delay(500);
        otto_robot->swing(2);
        delay(500);
        otto_robot->shake_left(1);
        delay(500);
        otto_robot->up_down(2);
        delay(500);

        Serial.println("  - 表情技能");
        otto_robot->happy_face();
        delay(1000);
        otto_robot->wave_gesture();
        delay(1000);
        otto_robot->victory_gesture();
        delay(1000);

        otto_robot->home();
        Serial.println("✅ 技能展示完成");
        break;

    default:
        break;
    }
}

void VoiceCommandHandler::play_feedback_sound(OttoVoiceCommand cmd)
{
    // 这里可以添加音频反馈
    // 例如通过DAC播放确认音效
    // 或者通过蜂鸣器播放不同的音调

    // 暂时用串口输出代替
    // 未来可以集成音频模块
}

void VoiceCommandHandler::print_command_executed(OttoVoiceCommand cmd)
{
    if (!voice_control)
        return;

    String cmdStr = voice_control->commandToString(cmd);
    Serial.println("\n🎤 ESP-SR语音命令: " + cmdStr);
}

bool VoiceCommandHandler::isReadyToProcess() const
{
    return otto_robot && otto_robot->is_initialized() &&
           voice_control && voice_control->isInitialized();
}