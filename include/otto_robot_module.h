#ifndef OTTO_ROBOT_MODULE_H
#define OTTO_ROBOT_MODULE_H

#include <Arduino.h>
#include "pin_config.h"
#include <Otto.h>
#include <esp_log.h>

// Otto机器人动作定义 (基于OttoDIY库)
typedef enum
{
    OTTO_ACTION_STOP = 0,
    OTTO_ACTION_FORWARD,
    OTTO_ACTION_BACKWARD,
    OTTO_ACTION_LEFT,
    OTTO_ACTION_RIGHT,
    OTTO_ACTION_DANCE,
    OTTO_ACTION_MOONWALK_LEFT,
    OTTO_ACTION_MOONWALK_RIGHT,
    OTTO_ACTION_CRUSAITO_1,
    OTTO_ACTION_CRUSAITO_2,
    OTTO_ACTION_FLAPPING_1,
    OTTO_ACTION_FLAPPING_2,
    OTTO_ACTION_SWING,
    OTTO_ACTION_TIPTOE_SWING,
    OTTO_ACTION_BEND_LEFT,
    OTTO_ACTION_BEND_RIGHT,
    OTTO_ACTION_SHAKE_LEFT,
    OTTO_ACTION_SHAKE_RIGHT,
    OTTO_ACTION_UP_DOWN,
    OTTO_ACTION_HAPPY,
    OTTO_ACTION_SUPER_HAPPY,
    OTTO_ACTION_SAD,
    OTTO_ACTION_SLEEPING,
    OTTO_ACTION_FART,
    OTTO_ACTION_CONFUSED,
    OTTO_ACTION_LOVE,
    OTTO_ACTION_ANGRY,
    OTTO_ACTION_FRETFUL,
    OTTO_ACTION_MAGIC,
    OTTO_ACTION_WAVE,
    OTTO_ACTION_VICTORY,
    OTTO_ACTION_FAIL
} otto_action_t;

// Otto机器人模块类 (基于OttoDIY库)
class OttoRobotModule
{
private:
    Otto myOtto; // OttoDIY库实例
    bool initialized;
    uint16_t move_speed;
    uint16_t move_size;

    // 舵机引脚
    int pin_left_leg;
    int pin_right_leg;
    int pin_left_foot;
    int pin_right_foot;

    // 舵机修整值 (用于校准)
    int trim_left_leg;
    int trim_right_leg;
    int trim_left_foot;
    int trim_right_foot;

public:
    OttoRobotModule();
    ~OttoRobotModule();

    // 初始化函数
    bool init();
    void set_servo_trims(int trim_LL, int trim_RL, int trim_LF, int trim_RF);
    void save_trims_to_eeprom();
    void load_trims_from_eeprom();
    void clear_trims_from_eeprom();

    // 校准功能
    void calibration_mode();
    void get_current_trims(int &trim_LL, int &trim_RL, int &trim_LF, int &trim_RF);
    void print_calibration_help();
    void test_individual_servos();               // 单独测试舵机
    void adjust_left_leg_trim(int adjustment);   // 调整左腿trim值
    void adjust_left_foot_trim(int adjustment);  // 调整左脚trim值
    void adjust_right_leg_trim(int adjustment);  // 调整右腿trim值
    void adjust_right_foot_trim(int adjustment); // 调整右脚trim值

    // 基本控制函数
    void all_actions_test();
    void home();
    void set_speed(uint16_t speed);
    void set_size(uint16_t size);
    void move_servos(int time, int servo_positions[4]);
    // phase_diff_arr: array of 4 phase differences (double[4])
    void oscillate_servos(int A[4], int O[4], int T, double phase_diff_arr[4], float cycle = 1);

    // 基本动作函数
    void stop();
    void walk(int steps = 1, int T = 1000, int dir = FORWARD);
    void walk_forward(int steps = 1, int T = 1000);
    void walk_backward(int steps = 1, int T = 1000);
    void turn_left(int steps = 1, int T = 1000);
    void turn_right(int steps = 1, int T = 1000);
    void bend_left(int steps = 1, int T = 1000);
    void bend_right(int steps = 1, int T = 1000);
    void shake_left(int steps = 1, int T = 1000);
    void shake_right(int steps = 1, int T = 1000);
    void up_down(int steps = 1, int T = 1000);
    void swing(int steps = 1, int T = 1000);
    void tiptoe_swing(int steps = 1, int T = 1000);
    void jitter(int steps = 1, int T = 1000);
    void ascendingTurn(int steps = 1, int T = 1000);
    void moonwalker_left(int steps = 1, int T = 1000);
    void moonwalker_right(int steps = 1, int T = 1000);
    void crusaito(int steps = 1, int T = 1000);
    void flapping(int steps = 1, int T = 1000);

    // 手势和表情 (使用舵机模拟)
    void playGesture(int gesture);
    void happy_face();
    void super_happy_face();
    void sad_face();
    void sleeping_face();
    void fart_face();
    void confused_face();
    void love_face();
    void angry_face();
    void fretful_face();
    void magic_face();
    void wave_gesture();
    void victory_gesture();
    void fail_gesture();

    // 音效集成 (需要外部音频模块)
    void sing(int songName);
    void playSound(int soundName);

    // 预定义动作序列
    void perform_action(otto_action_t action);
    void demo_all_actions();
    void dance_routine();

    // 状态查询
    bool is_initialized() const { return initialized; }
    uint16_t get_speed() const { return move_speed; }
    uint16_t get_size() const { return move_size; }
    Otto &get_otto_instance() { return myOtto; }

    // 测试函数
    void test_all_servos();
    void test_basic_movements();
    void test_gestures();
    void test_dance_routines();
    void test_all();

    // 实用函数
    void emergency_stop();
    void print_otto_info();
    void print_servo_positions();
};

// 全局Otto机器人实例
extern OttoRobotModule ottoRobot;

// C风格接口函数
extern "C"
{
    bool otto_init();
    void otto_test_all();
    void otto_test_servos();
    void otto_test_basic_movements();
    void otto_test_gestures();
    void otto_walk_forward(int steps);
    void otto_walk_backward(int steps);
    void otto_turn_left(int steps);
    void otto_turn_right(int steps);
    void otto_dance();
    void otto_happy();
    void otto_sad();
    void otto_wave();
    void otto_stop();
    void otto_demo_all();
    void otto_set_speed(uint16_t speed);
    void otto_home();
}

#endif // OTTO_ROBOT_MODULE_H