#ifndef ESP_SR_VOICE_CONTROL_H
#define ESP_SR_VOICE_CONTROL_H

#include <Arduino.h>
#include "driver/i2s.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "pin_config.h"

// ESP-SR库头文件 - 使用ESP32-S3专用版本
// 如果ESP-SR库不可用，将使用简化的音频检测
#ifdef CONFIG_USE_WAKENET
// 解决Otto库和ESP-SR库的宏冲突
#ifdef wave
#undef wave
#endif

#include "esp_afe_sr_iface.h"
#include "esp_afe_sr_models.h"
#include "esp_mn_iface.h"
#include "esp_mn_models.h"
#include "esp_wn_iface.h"
#include "esp_wn_models.h"
#include "model_path.h"
#define ESP_SR_AVAILABLE 1

// 重新定义Otto的wave宏（如果需要）
#define wave 3
#else
#define ESP_SR_AVAILABLE 0
// 使用简化的音频检测代替ESP-SR
#warning "ESP-SR库不可用，将使用简化的音频模式检测"
#endif

// ICS-43434麦克风配置
#define I2S_CH_NUM 1
#define I2S_SAMPLE_RATE 16000
#define I2S_SAMPLE_BITS 32
#define I2S_MIC_CHANNEL I2S_CHANNEL_FMT_ONLY_LEFT
#define I2S_PORT I2S_NUM_0

// 使用pin_config.h中定义的麦克风引脚
#define I2S_MIC_WS AUDIO_I2S_MIC_GPIO_WS   // GPIO_NUM_4
#define I2S_MIC_SCK AUDIO_I2S_MIC_GPIO_SCK // GPIO_NUM_5
#define I2S_MIC_DIN AUDIO_I2S_MIC_GPIO_DIN // GPIO_NUM_6
// LR引脚接地，选择左声道

// Otto语音命令枚举
enum OttoVoiceCommand
{
    OTTO_CMD_NONE = 0,
    // 基础控制
    OTTO_CMD_WAKE_UP, // 唤醒词："嗨乐鑫"
    OTTO_CMD_STOP,    // "停止"
    OTTO_CMD_HOME,    // "回家"

    // 基本移动
    OTTO_CMD_FORWARD,  // "前进"
    OTTO_CMD_BACKWARD, // "后退"
    OTTO_CMD_LEFT,     // "左转"
    OTTO_CMD_RIGHT,    // "右转"

    // 高级动作
    OTTO_CMD_DANCE,      // "跳舞"
    OTTO_CMD_MOONWALK,   // "太空步"
    OTTO_CMD_SHAKE_LEG,  // "摇腿"
    OTTO_CMD_SWING,      // "摆动"
    OTTO_CMD_TIPTOE,     // "踮脚"
    OTTO_CMD_BEND_LEFT,  // "向左弯"
    OTTO_CMD_BEND_RIGHT, // "向右弯"
    OTTO_CMD_UP_DOWN,    // "上下"
    OTTO_CMD_JITTER,     // "抖动"

    // 表情动作
    OTTO_CMD_HAPPY,    // "高兴"
    OTTO_CMD_SAD,      // "伤心"
    OTTO_CMD_CONFUSED, // "困惑"
    OTTO_CMD_LOVE,     // "爱心"
    OTTO_CMD_ANGRY,    // "生气"
    OTTO_CMD_SLEEPING, // "睡觉"
    OTTO_CMD_WAVE,     // "挥手"
    OTTO_CMD_VICTORY,  // "胜利"

    // 组合动作
    OTTO_CMD_PATROL,   // "巡逻" - 前进、转弯、继续前进
    OTTO_CMD_EXPLORE,  // "探索" - 随机移动和动作
    OTTO_CMD_SHOW_OFF, // "表演" - 展示所有技能

    // 系统控制
    OTTO_CMD_VOLUME_UP,   // "大声点"
    OTTO_CMD_VOLUME_DOWN, // "小声点"
    OTTO_CMD_FASTER,      // "快一点"
    OTTO_CMD_SLOWER,      // "慢一点"
    OTTO_CMD_STATUS       // "状态"
};

// 语音命令信息结构体
// 前向声明
class ESPSRVoiceControl;

// 语音命令信息结构体
struct VoiceCommandInfo
{
    OttoVoiceCommand command;
    const char *chinese_text;
    const char *description;
    int command_id;
};

// 语音识别状态
enum VoiceRecognitionState
{
    VOICE_IDLE = 0,
    VOICE_WAKE_UP_DETECTED,
    VOICE_LISTENING_FOR_COMMAND,
    VOICE_COMMAND_DETECTED,
    VOICE_PROCESSING
};

class ESPSRVoiceControl
{
public:
    // 语音命令信息类型定义
    typedef struct VoiceCommandInfo VoiceCommandInfo;

private:
#if ESP_SR_AVAILABLE
    // ESP-SR核心组件
    esp_afe_sr_iface_t *afe_handle;
    esp_afe_sr_data_t *afe_data;

    // 多网络命令识别
    esp_mn_iface_t *multinet;
    model_iface_data_t *model_data;

    // 唤醒词检测
    esp_wn_iface_t *wakenet;
    model_iface_data_t *wake_model_data;
#else
    // 简化音频检测变量
    int16_t *audio_samples;
    int volume_threshold;
    int short_sound_count;
    int long_sound_count;
    unsigned long last_sound_time;
    unsigned long pattern_start_time;
    bool pattern_active;
#endif

    // 状态管理
    VoiceRecognitionState current_state;
    bool is_initialized;
    bool is_wake_word_detected;
    bool is_listening;
    unsigned long last_wake_time;
    unsigned long wake_timeout;

    // FreeRTOS任务和队列
    TaskHandle_t audio_task_handle;
    TaskHandle_t detection_task_handle;
    QueueHandle_t voice_command_queue;
    QueueHandle_t audio_data_queue;

    // I2S配置
    i2s_config_t i2s_config;
    i2s_pin_config_t pin_config;

    // 音频处理缓冲区
    int16_t *audio_buffer;
    int16_t *fetch_buffer;
    size_t audio_buffer_size;
    size_t afe_chunksize;

    // 命令映射表
    static const VoiceCommandInfo command_table[];
    static const int command_count;

    // 私有方法
    bool initI2SMicrophone();
    bool initESPSR();
    bool loadSRModels();
    void setupVoiceCommands();

#if !ESP_SR_AVAILABLE
    // 简化音频检测函数
    void processSimpleAudioDetection(int16_t *audio_data, int frame_size);
    OttoVoiceCommand parseAudioPattern(int short_sounds, int long_sounds);
#endif

    // 任务函数
    void audioProcessingTask();
    void detectionTask();
    static void audioTaskWrapper(void *parameter);
    static void detectionTaskWrapper(void *parameter);

    // 音频数据处理
    int readMicrophoneData(int16_t *buffer, int buffer_len);
    void processAudioFrame(int16_t *audio_data, int frame_size);

    // 语音检测处理
    void handleWakeWordDetection();
    void handleCommandDetection(int command_id, float confidence);
    OttoVoiceCommand mapCommandID(int command_id);

    // 资源管理
    void cleanupResources();

public:
    ESPSRVoiceControl();
    ~ESPSRVoiceControl();

    // 初始化和生命周期管理
    bool init();
    void deinit();

    // 控制接口
    bool startListening();
    bool stopListening();
    void resetWakeWordState();

    // 命令获取
    bool hasNewCommand();
    OttoVoiceCommand getLastCommand();

    // 状态查询
    bool isInitialized() const { return is_initialized; }
    VoiceRecognitionState getState() const { return current_state; }
    bool isWakeWordActive() const { return is_wake_word_detected; }
    bool isCurrentlyListening() const { return is_listening; }

    // 配置管理
    void setWakeWordTimeout(unsigned long timeout_ms);
    void enableWakeWord(bool enable);

    // 调试和信息接口
    void printStatus();
    void printAvailableCommands();
    void printSystemInfo();
    String commandToString(OttoVoiceCommand cmd);

    // 音量控制（用于调试）
    void setVolume(int volume); // 0-100
};

// 全局实例声明
extern ESPSRVoiceControl espSRVoice;

#endif // ESP_SR_VOICE_CONTROL_H