#ifndef AUDIO_MODULE_H
#define AUDIO_MODULE_H

#include <Arduino.h>
#include "pin_config.h"
#include <driver/i2s.h>
#include <esp_log.h>

// 音频缓冲区大小
#define AUDIO_BUFFER_SIZE 1024
#define AUDIO_DMA_BUF_COUNT 8
#define AUDIO_DMA_BUF_LEN 64

// 音频状态枚举
typedef enum
{
    AUDIO_STATE_IDLE,
    AUDIO_STATE_RECORDING,
    AUDIO_STATE_PLAYING,
    AUDIO_STATE_ERROR
} audio_state_t;

// 音频模块类
class AudioModule
{
private:
    audio_state_t current_state;
    int16_t *audio_buffer;
    size_t buffer_size;
    bool mic_initialized;
    bool speaker_initialized;

public:
    AudioModule();
    ~AudioModule();

    // 初始化函数
    bool init();
    bool init_microphone();
    bool init_speaker();

    // 控制函数
    bool start_recording();
    bool stop_recording();
    bool start_playback();
    bool stop_playback();

    // 数据处理函数
    size_t read_audio_data(int16_t *buffer, size_t samples);
    size_t write_audio_data(const int16_t *buffer, size_t samples);

    // 状态查询
    audio_state_t get_state() const { return current_state; }
    bool is_mic_initialized() const { return mic_initialized; }
    bool is_speaker_initialized() const { return speaker_initialized; }

    // 音量控制
    void set_volume(uint8_t volume);
    uint8_t get_volume() const;

    // 测试函数
    bool test_microphone();
    bool test_speaker();
    bool test_audio_loopback();

    // 实用函数
    void generate_tone(uint16_t frequency, uint16_t duration_ms);
    void play_startup_sound();
    void print_audio_info();
};

// 全局音频模块实例
extern AudioModule audioModule;

// C风格接口函数
extern "C"
{
    bool audio_init();
    bool audio_test_all();
    void audio_test_microphone();
    void audio_test_speaker();
    void audio_test_loopback();
    void audio_play_tone(uint16_t freq, uint16_t duration);
}

#endif // AUDIO_MODULE_H