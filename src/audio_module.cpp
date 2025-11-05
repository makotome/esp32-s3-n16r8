#include "audio_module.h"
#include <math.h>

static const char *TAG = "AUDIO_MODULE";

// 全局音频模块实例
AudioModule audioModule;

AudioModule::AudioModule()
{
    current_state = AUDIO_STATE_IDLE;
    audio_buffer = nullptr;
    buffer_size = AUDIO_BUFFER_SIZE;
    mic_initialized = false;
    speaker_initialized = false;
}

AudioModule::~AudioModule()
{
    if (audio_buffer)
    {
        free(audio_buffer);
    }
}

bool AudioModule::init()
{
    ESP_LOGI(TAG, "Initializing Audio Module...");

    // 分配音频缓冲区
    audio_buffer = (int16_t *)malloc(buffer_size * sizeof(int16_t));
    if (!audio_buffer)
    {
        ESP_LOGE(TAG, "Failed to allocate audio buffer");
        return false;
    }

    // 初始化麦克风和扬声器
    bool mic_ok = init_microphone();
    bool spk_ok = init_speaker();

    if (mic_ok && spk_ok)
    {
        current_state = AUDIO_STATE_IDLE;
        ESP_LOGI(TAG, "Audio Module initialized successfully");
        return true;
    }
    else
    {
        current_state = AUDIO_STATE_ERROR;
        ESP_LOGE(TAG, "Audio Module initialization failed");
        return false;
    }
}

bool AudioModule::init_microphone()
{
    ESP_LOGI(TAG, "Initializing microphone (I2S0)...");

    i2s_config_t i2s_config_mic = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
        .sample_rate = AUDIO_INPUT_SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = AUDIO_DMA_BUF_COUNT,
        .dma_buf_len = AUDIO_DMA_BUF_LEN,
        .use_apll = false,
        .tx_desc_auto_clear = false,
        .fixed_mclk = 0};

    i2s_pin_config_t pin_config_mic = {
        .bck_io_num = AUDIO_I2S_MIC_GPIO_SCK,
        .ws_io_num = AUDIO_I2S_MIC_GPIO_WS,
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num = AUDIO_I2S_MIC_GPIO_DIN};

    esp_err_t ret = i2s_driver_install(I2S_NUM_0, &i2s_config_mic, 0, NULL);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to install I2S driver for microphone: %s", esp_err_to_name(ret));
        return false;
    }

    ret = i2s_set_pin(I2S_NUM_0, &pin_config_mic);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to set I2S pins for microphone: %s", esp_err_to_name(ret));
        return false;
    }

    mic_initialized = true;
    ESP_LOGI(TAG, "Microphone initialized successfully");
    return true;
}

bool AudioModule::init_speaker()
{
    ESP_LOGI(TAG, "Initializing speaker (I2S1)...");

    i2s_config_t i2s_config_spk = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate = AUDIO_OUTPUT_SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = AUDIO_DMA_BUF_COUNT,
        .dma_buf_len = AUDIO_DMA_BUF_LEN,
        .use_apll = false,
        .tx_desc_auto_clear = true,
        .fixed_mclk = 0};

    i2s_pin_config_t pin_config_spk = {
        .bck_io_num = AUDIO_I2S_SPK_GPIO_BCLK,
        .ws_io_num = AUDIO_I2S_SPK_GPIO_LRCK,
        .data_out_num = AUDIO_I2S_SPK_GPIO_DOUT,
        .data_in_num = I2S_PIN_NO_CHANGE};

    esp_err_t ret = i2s_driver_install(I2S_NUM_1, &i2s_config_spk, 0, NULL);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to install I2S driver for speaker: %s", esp_err_to_name(ret));
        return false;
    }

    ret = i2s_set_pin(I2S_NUM_1, &pin_config_spk);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to set I2S pins for speaker: %s", esp_err_to_name(ret));
        return false;
    }

    speaker_initialized = true;
    ESP_LOGI(TAG, "Speaker initialized successfully");
    return true;
}

bool AudioModule::start_recording()
{
    if (!mic_initialized)
    {
        ESP_LOGE(TAG, "Microphone not initialized");
        return false;
    }

    esp_err_t ret = i2s_start(I2S_NUM_0);
    if (ret == ESP_OK)
    {
        current_state = AUDIO_STATE_RECORDING;
        ESP_LOGI(TAG, "Recording started");
        return true;
    }

    ESP_LOGE(TAG, "Failed to start recording: %s", esp_err_to_name(ret));
    return false;
}

bool AudioModule::stop_recording()
{
    esp_err_t ret = i2s_stop(I2S_NUM_0);
    if (ret == ESP_OK)
    {
        current_state = AUDIO_STATE_IDLE;
        ESP_LOGI(TAG, "Recording stopped");
        return true;
    }

    ESP_LOGE(TAG, "Failed to stop recording: %s", esp_err_to_name(ret));
    return false;
}

bool AudioModule::start_playback()
{
    if (!speaker_initialized)
    {
        ESP_LOGE(TAG, "Speaker not initialized");
        return false;
    }

    esp_err_t ret = i2s_start(I2S_NUM_1);
    if (ret == ESP_OK)
    {
        current_state = AUDIO_STATE_PLAYING;
        ESP_LOGI(TAG, "Playback started");
        return true;
    }

    ESP_LOGE(TAG, "Failed to start playback: %s", esp_err_to_name(ret));
    return false;
}

bool AudioModule::stop_playback()
{
    esp_err_t ret = i2s_stop(I2S_NUM_1);
    if (ret == ESP_OK)
    {
        current_state = AUDIO_STATE_IDLE;
        ESP_LOGI(TAG, "Playback stopped");
        return true;
    }

    ESP_LOGE(TAG, "Failed to stop playback: %s", esp_err_to_name(ret));
    return false;
}

size_t AudioModule::read_audio_data(int16_t *buffer, size_t samples)
{
    if (!mic_initialized || current_state != AUDIO_STATE_RECORDING)
    {
        return 0;
    }

    size_t bytes_read = 0;
    esp_err_t ret = i2s_read(I2S_NUM_0, buffer, samples * sizeof(int16_t), &bytes_read, portMAX_DELAY);

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to read audio data: %s", esp_err_to_name(ret));
        return 0;
    }

    return bytes_read / sizeof(int16_t);
}

size_t AudioModule::write_audio_data(const int16_t *buffer, size_t samples)
{
    if (!speaker_initialized || current_state != AUDIO_STATE_PLAYING)
    {
        return 0;
    }

    size_t bytes_written = 0;
    esp_err_t ret = i2s_write(I2S_NUM_1, buffer, samples * sizeof(int16_t), &bytes_written, portMAX_DELAY);

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to write audio data: %s", esp_err_to_name(ret));
        return 0;
    }

    return bytes_written / sizeof(int16_t);
}

void AudioModule::generate_tone(uint16_t frequency, uint16_t duration_ms)
{
    if (!speaker_initialized)
    {
        ESP_LOGW(TAG, "Speaker not initialized, cannot generate tone");
        return;
    }

    ESP_LOGI(TAG, "Generating %dHz tone for %dms", frequency, duration_ms);

    const int sample_rate = AUDIO_OUTPUT_SAMPLE_RATE;
    const int samples_per_period = sample_rate / frequency;
    const int total_samples = (sample_rate * duration_ms) / 1000;

    int16_t *tone_buffer = (int16_t *)malloc(samples_per_period * sizeof(int16_t));
    if (!tone_buffer)
    {
        ESP_LOGE(TAG, "Failed to allocate tone buffer");
        return;
    }

    // 生成正弦波
    for (int i = 0; i < samples_per_period; i++)
    {
        float angle = 2.0 * M_PI * i / samples_per_period;
        tone_buffer[i] = (int16_t)(sin(angle) * 8000); // 降低音量
    }

    start_playback();

    // 播放音调
    int samples_played = 0;
    while (samples_played < total_samples)
    {
        int samples_to_play = min(samples_per_period, total_samples - samples_played);
        write_audio_data(tone_buffer, samples_to_play);
        samples_played += samples_to_play;
    }

    stop_playback();
    free(tone_buffer);
}

void AudioModule::play_startup_sound()
{
    ESP_LOGI(TAG, "Playing startup sound...");

    // 播放一系列音调作为启动音
    generate_tone(440, 200); // A4
    delay(50);
    generate_tone(554, 200); // C#5
    delay(50);
    generate_tone(659, 300); // E5
}

bool AudioModule::test_microphone()
{
    ESP_LOGI(TAG, "Testing microphone...");

    if (!mic_initialized)
    {
        ESP_LOGE(TAG, "Microphone not initialized");
        return false;
    }

    start_recording();

    // 读取一些音频数据来测试
    int16_t test_buffer[256];
    size_t samples_read = read_audio_data(test_buffer, 256);

    stop_recording();

    if (samples_read > 0)
    {
        ESP_LOGI(TAG, "Microphone test passed - read %d samples", samples_read);
        return true;
    }
    else
    {
        ESP_LOGE(TAG, "Microphone test failed - no data read");
        return false;
    }
}

bool AudioModule::test_speaker()
{
    ESP_LOGI(TAG, "Testing speaker...");

    if (!speaker_initialized)
    {
        ESP_LOGE(TAG, "Speaker not initialized");
        return false;
    }

    // 播放测试音调
    generate_tone(1000, 500); // 1kHz for 500ms

    ESP_LOGI(TAG, "Speaker test completed");
    return true;
}

bool AudioModule::test_audio_loopback()
{
    ESP_LOGI(TAG, "Testing audio loopback...");

    if (!mic_initialized || !speaker_initialized)
    {
        ESP_LOGE(TAG, "Audio components not initialized");
        return false;
    }

    // 简单的环回测试
    start_recording();
    start_playback();

    int16_t buffer[128];
    for (int i = 0; i < 100; i++)
    { // 运行一段时间
        size_t samples_read = read_audio_data(buffer, 128);
        if (samples_read > 0)
        {
            write_audio_data(buffer, samples_read);
        }
        delay(10);
    }

    stop_recording();
    stop_playback();

    ESP_LOGI(TAG, "Audio loopback test completed");
    return true;
}

void AudioModule::print_audio_info()
{
    ESP_LOGI(TAG, "=== Audio Module Information ===");
    ESP_LOGI(TAG, "State: %s",
             current_state == AUDIO_STATE_IDLE ? "IDLE" : current_state == AUDIO_STATE_RECORDING ? "RECORDING"
                                                      : current_state == AUDIO_STATE_PLAYING     ? "PLAYING"
                                                                                                 : "ERROR");
    ESP_LOGI(TAG, "Microphone: %s", mic_initialized ? "Initialized" : "Not initialized");
    ESP_LOGI(TAG, "Speaker: %s", speaker_initialized ? "Initialized" : "Not initialized");
    ESP_LOGI(TAG, "Input Sample Rate: %d Hz", AUDIO_INPUT_SAMPLE_RATE);
    ESP_LOGI(TAG, "Output Sample Rate: %d Hz", AUDIO_OUTPUT_SAMPLE_RATE);
    ESP_LOGI(TAG, "Buffer Size: %d samples", buffer_size);
    ESP_LOGI(TAG, "===============================");
}

// C风格接口函数实现
extern "C"
{
    bool audio_init()
    {
        return audioModule.init();
    }

    bool audio_test_all()
    {
        bool mic_ok = audioModule.test_microphone();
        bool spk_ok = audioModule.test_speaker();
        bool loop_ok = audioModule.test_audio_loopback();

        ESP_LOGI(TAG, "Audio Test Results - Mic: %s, Speaker: %s, Loopback: %s",
                 mic_ok ? "PASS" : "FAIL",
                 spk_ok ? "PASS" : "FAIL",
                 loop_ok ? "PASS" : "FAIL");

        return mic_ok && spk_ok && loop_ok;
    }

    void audio_test_microphone()
    {
        audioModule.test_microphone();
    }

    void audio_test_speaker()
    {
        audioModule.test_speaker();
    }

    void audio_test_loopback()
    {
        audioModule.test_audio_loopback();
    }

    void audio_play_tone(uint16_t freq, uint16_t duration)
    {
        audioModule.generate_tone(freq, duration);
    }
}