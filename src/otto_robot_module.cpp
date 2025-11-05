#include "otto_robot_module.h"
#include <EEPROM.h>

static const char *TAG = "OTTO_ROBOT";

// 全局Otto机器人实例
OttoRobotModule ottoRobot;

// EEPROM地址定义
#define EEPROM_SIZE 64
#define TRIM_EEPROM_ADDRESS 0

OttoRobotModule::OttoRobotModule()
{
    initialized = false;
    move_speed = 1000; // 1000ms 默认速度
    move_size = 15;    // 默认步幅大小

    // 设置舵机引脚 (基于pin_config.h中的定义)
    pin_left_leg = LEFT_LEG_PIN;
    pin_right_leg = RIGHT_LEG_PIN;
    pin_left_foot = LEFT_FOOT_PIN;
    pin_right_foot = RIGHT_FOOT_PIN;

    // 默认修整值 (可以根据实际硬件调整)
    // Trim值范围通常为 -30 到 +30 度
    // 正值：舵机顺时针微调，负值：舵机逆时针微调
    trim_left_leg = -10; // 左腿修整值 - 您说左腿正确，保持-10
    trim_right_leg = 0;  // 右腿修整值 - 初始校正值，可根据实际调整
    trim_left_foot = 0;  // 左脚修整值 - 您说左脚正确，保持0
    trim_right_foot = 0; // 右脚修整值 - 初始校正值，可根据实际调整
}

OttoRobotModule::~OttoRobotModule()
{
    // 析构函数 - 停止Otto
    if (initialized)
    {
        emergency_stop();
    }
}

bool OttoRobotModule::init()
{
    ESP_LOGI(TAG, "Initializing Otto Robot Module with OttoDIY Library...");

    // 初始化EEPROM
    EEPROM.begin(EEPROM_SIZE);

    // 从EEPROM加载修整值
    load_trims_from_eeprom();

    // 初始化Otto (OttoDIYLib::init(YL, YR, RL, RR, load_calibration, Buzzer))
    // 只传入必要的6个参数，若没有蜂鸣器则传入 -1
    myOtto.init(pin_left_leg, pin_right_leg, pin_left_foot, pin_right_foot, true, -1);

    // 设置修整值
    myOtto.setTrims(trim_left_leg, trim_right_leg, trim_left_foot, trim_right_foot);

    // 移动到家位置
    home();

    initialized = true;
    ESP_LOGI(TAG, "Otto Robot Module initialized successfully");
    ESP_LOGI(TAG, "Servo pins: LL=%d, RL=%d, LF=%d, RF=%d",
             pin_left_leg, pin_right_leg, pin_left_foot, pin_right_foot);
    ESP_LOGI(TAG, "Trims: LL=%d, RL=%d, LF=%d, RF=%d",
             trim_left_leg, trim_right_leg, trim_left_foot, trim_right_foot);

    return true;
}

void OttoRobotModule::set_servo_trims(int trim_LL, int trim_RL, int trim_LF, int trim_RF)
{
    trim_left_leg = trim_LL;
    trim_right_leg = trim_RL;
    trim_left_foot = trim_LF;
    trim_right_foot = trim_RF;

    if (initialized)
    {
        myOtto.setTrims(trim_left_leg, trim_right_leg, trim_left_foot, trim_right_foot);
    }

    ESP_LOGI(TAG, "Servo trims set: LL=%d, RL=%d, LF=%d, RF=%d",
             trim_LL, trim_RL, trim_LF, trim_RF);
}

void OttoRobotModule::save_trims_to_eeprom()
{
    EEPROM.put(TRIM_EEPROM_ADDRESS, trim_left_leg);
    EEPROM.put(TRIM_EEPROM_ADDRESS + 4, trim_right_leg);
    EEPROM.put(TRIM_EEPROM_ADDRESS + 8, trim_left_foot);
    EEPROM.put(TRIM_EEPROM_ADDRESS + 12, trim_right_foot);
    EEPROM.commit();

    ESP_LOGI(TAG, "Servo trims saved to EEPROM");
}

void OttoRobotModule::load_trims_from_eeprom()
{
    EEPROM.get(TRIM_EEPROM_ADDRESS, trim_left_leg);
    EEPROM.get(TRIM_EEPROM_ADDRESS + 4, trim_right_leg);
    EEPROM.get(TRIM_EEPROM_ADDRESS + 8, trim_left_foot);
    EEPROM.get(TRIM_EEPROM_ADDRESS + 12, trim_right_foot);

    // 验证读取的值是否合理 (修整值通常在-30到+30之间)
    if (trim_left_leg < -50 || trim_left_leg > 50)
        trim_left_leg = 0;
    if (trim_right_leg < -50 || trim_right_leg > 50)
        trim_right_leg = 0;
    if (trim_left_foot < -50 || trim_left_foot > 50)
        trim_left_foot = 0;
    if (trim_right_foot < -50 || trim_right_foot > 50)
        trim_right_foot = 0;

    ESP_LOGI(TAG, "Servo trims loaded from EEPROM: LL=%d, RL=%d, LF=%d, RF=%d",
             trim_left_leg, trim_right_leg, trim_left_foot, trim_right_foot);
}

void OttoRobotModule::clear_trims_from_eeprom()
{
    // 将所有trim值设为0
    trim_left_leg = 0;
    trim_right_leg = 0;
    trim_left_foot = 0;
    trim_right_foot = 0;

    // 保存到EEPROM
    EEPROM.put(TRIM_EEPROM_ADDRESS, trim_left_leg);
    EEPROM.put(TRIM_EEPROM_ADDRESS + 4, trim_right_leg);
    EEPROM.put(TRIM_EEPROM_ADDRESS + 8, trim_left_foot);
    EEPROM.put(TRIM_EEPROM_ADDRESS + 12, trim_right_foot);
    EEPROM.commit();

    // 如果Otto已初始化，应用新的trim值
    if (initialized)
    {
        myOtto.setTrims(trim_left_leg, trim_right_leg, trim_left_foot, trim_right_foot);
    }

    ESP_LOGI(TAG, "All servo trims cleared and saved to EEPROM (all set to 0)");
}

void OttoRobotModule::all_actions_test()
{
    // 测试所有动作
    ESP_LOGI(TAG, "开始执行Otto所有动作测试...");
    // 前进5步
    walk_forward(5, 1000);
    // 后退5步
    walk_backward(5, 1000);
    // 左转90度
    turn_left(5, 1000);
    // 右转90度
    turn_right(5, 1000);
    // 左侧弯腰
    bend_left(1, 1000);
    // 右侧弯腰
    bend_right(1, 1000);
    // 左腿摇晃
    shake_left(1, 1000);
    // 右腿摇晃
    shake_right(1, 1000);
    // 上下运动
    up_down(1, 1000);
    // 摆动
    swing(1, 1000);
    // 踮脚摆动
    tiptoe_swing(1, 1000);
    // 颤抖
    jitter(1, 1000);
    // 上升转圈
    ascendingTurn(1, 1000);
    ESP_LOGI(TAG, "Otto所有动作测试完成");
}

void OttoRobotModule::home()
{
    if (!initialized)
    {
        ESP_LOGE(TAG, "Otto未初始化，无法执行home()");
        return;
    }

    ESP_LOGI(TAG, "开始执行home()命令...");
    ESP_LOGI(TAG, "当前trim值: LL=%d, RL=%d, LF=%d, RF=%d",
             trim_left_leg, trim_right_leg, trim_left_foot, trim_right_foot);

    // 使用_moveServos直接移动到home位置，保持舵机连接和trim值
    int home_positions[4] = {90, 90, 90, 90};
    myOtto._moveServos(1000, home_positions);
    ESP_LOGI(TAG, "Otto moved to home position with trim values applied");
}

void OttoRobotModule::set_speed(uint16_t speed)
{
    move_speed = speed;
    ESP_LOGI(TAG, "Move speed set to %d ms", speed);
}

void OttoRobotModule::set_size(uint16_t size)
{
    move_size = size;
    ESP_LOGI(TAG, "Move size set to %d", size);
}

void OttoRobotModule::move_servos(int time, int servo_positions[4])
{
    if (!initialized)
        return;
    // OttoDIYLib 提供的低级函数名为 _moveServos
    myOtto._moveServos(time, servo_positions);
}

void OttoRobotModule::oscillate_servos(int A[4], int O[4], int T, double phase_diff_arr[4], float cycle)
{
    if (!initialized)
        return;
    // Otto::oscillateServos 期望传入 double phase_diff[4]
    myOtto.oscillateServos(A, O, T, phase_diff_arr, cycle);
}

void OttoRobotModule::stop()
{
    ESP_LOGI(TAG, "Stopping Otto...");
    home();
}

void OttoRobotModule::walk(int steps, int T, int dir)
{
    if (!initialized)
        return;
    ESP_LOGI(TAG, "Walking %d steps, T=%d, dir=%d", steps, T, dir);
    myOtto.walk(steps, T, dir);
}

void OttoRobotModule::walk_forward(int steps, int T)
{
    if (!initialized)
        return;
    ESP_LOGI(TAG, "Walking forward %d steps", steps);
    myOtto.walk(steps, T > 0 ? T : move_speed, FORWARD);
}

void OttoRobotModule::walk_backward(int steps, int T)
{
    if (!initialized)
        return;
    ESP_LOGI(TAG, "Walking backward %d steps", steps);
    myOtto.walk(steps, T > 0 ? T : move_speed, BACKWARD);
}

void OttoRobotModule::turn_left(int steps, int T)
{
    if (!initialized)
        return;
    ESP_LOGI(TAG, "Turning left %d steps", steps);
    myOtto.turn(steps, T > 0 ? T : move_speed, LEFT);
}

void OttoRobotModule::turn_right(int steps, int T)
{
    if (!initialized)
        return;
    ESP_LOGI(TAG, "Turning right %d steps", steps);
    myOtto.turn(steps, T > 0 ? T : move_speed, RIGHT);
}

void OttoRobotModule::bend_left(int steps, int T)
{
    if (!initialized)
        return;
    ESP_LOGI(TAG, "Bending left %d steps", steps);
    myOtto.bend(steps, T > 0 ? T : move_speed, LEFT);
}

void OttoRobotModule::bend_right(int steps, int T)
{
    if (!initialized)
        return;
    ESP_LOGI(TAG, "Bending right %d steps", steps);
    myOtto.bend(steps, T > 0 ? T : move_speed, RIGHT);
}

void OttoRobotModule::shake_left(int steps, int T)
{
    if (!initialized)
        return;
    ESP_LOGI(TAG, "Shaking left %d steps", steps);
    myOtto.shakeLeg(steps, T > 0 ? T : move_speed, LEFT);
}

void OttoRobotModule::shake_right(int steps, int T)
{
    if (!initialized)
        return;
    ESP_LOGI(TAG, "Shaking right %d steps", steps);
    myOtto.shakeLeg(steps, T > 0 ? T : move_speed, RIGHT);
}

void OttoRobotModule::up_down(int steps, int T)
{
    if (!initialized)
        return;
    ESP_LOGI(TAG, "Up down movement %d steps", steps);
    myOtto.updown(steps, T > 0 ? T : move_speed, move_size);
}

void OttoRobotModule::swing(int steps, int T)
{
    if (!initialized)
        return;
    ESP_LOGI(TAG, "Swinging %d steps", steps);
    myOtto.swing(steps, T > 0 ? T : move_speed, move_size);
}

void OttoRobotModule::tiptoe_swing(int steps, int T)
{
    if (!initialized)
        return;
    ESP_LOGI(TAG, "Tiptoe swinging %d steps", steps);
    myOtto.tiptoeSwing(steps, T > 0 ? T : move_speed, move_size);
}

void OttoRobotModule::jitter(int steps, int T)
{
    if (!initialized)
        return;
    ESP_LOGI(TAG, "Jittering %d steps", steps);
    myOtto.jitter(steps, T > 0 ? T : move_speed, move_size);
}

void OttoRobotModule::ascendingTurn(int steps, int T)
{
    if (!initialized)
        return;
    ESP_LOGI(TAG, "Ascending turn %d steps", steps);
    myOtto.ascendingTurn(steps, T > 0 ? T : move_speed, move_size);
}

void OttoRobotModule::moonwalker_left(int steps, int T)
{
    if (!initialized)
        return;
    ESP_LOGI(TAG, "Moonwalking left %d steps", steps);
    myOtto.moonwalker(steps, T > 0 ? T : move_speed, move_size, LEFT);
}

void OttoRobotModule::moonwalker_right(int steps, int T)
{
    if (!initialized)
        return;
    ESP_LOGI(TAG, "Moonwalking right %d steps", steps);
    myOtto.moonwalker(steps, T > 0 ? T : move_speed, move_size, RIGHT);
}

void OttoRobotModule::crusaito(int steps, int T)
{
    if (!initialized)
        return;
    ESP_LOGI(TAG, "Crusaito movement %d steps", steps);
    myOtto.crusaito(steps, T > 0 ? T : move_speed, move_size, LEFT);
}

void OttoRobotModule::flapping(int steps, int T)
{
    if (!initialized)
        return;
    ESP_LOGI(TAG, "Flapping %d steps", steps);
    myOtto.flapping(steps, T > 0 ? T : move_speed, move_size, LEFT);
}

// 手势和表情函数
void OttoRobotModule::playGesture(int gesture)
{
    if (!initialized)
        return;
    ESP_LOGI(TAG, "Playing gesture %d", gesture);
    myOtto.playGesture(gesture);
}

void OttoRobotModule::happy_face()
{
    playGesture(OttoHappy);
}

void OttoRobotModule::super_happy_face()
{
    playGesture(OttoSuperHappy);
}

void OttoRobotModule::sad_face()
{
    playGesture(OttoSad);
}

void OttoRobotModule::sleeping_face()
{
    playGesture(OttoSleeping);
}

void OttoRobotModule::fart_face()
{
    playGesture(OttoFart);
}

void OttoRobotModule::confused_face()
{
    playGesture(OttoConfused);
}

void OttoRobotModule::love_face()
{
    playGesture(OttoLove);
}

void OttoRobotModule::angry_face()
{
    playGesture(OttoAngry);
}

void OttoRobotModule::fretful_face()
{
    playGesture(OttoFretful);
}

void OttoRobotModule::magic_face()
{
    playGesture(OttoMagic);
}

void OttoRobotModule::wave_gesture()
{
    playGesture(OttoWave);
}

void OttoRobotModule::victory_gesture()
{
    playGesture(OttoVictory);
}

void OttoRobotModule::fail_gesture()
{
    playGesture(OttoFail);
}

void OttoRobotModule::perform_action(otto_action_t action)
{
    switch (action)
    {
    case OTTO_ACTION_STOP:
        stop();
        break;
    case OTTO_ACTION_FORWARD:
        walk_forward(2);
        break;
    case OTTO_ACTION_BACKWARD:
        walk_backward(2);
        break;
    case OTTO_ACTION_LEFT:
        turn_left(2);
        break;
    case OTTO_ACTION_RIGHT:
        turn_right(2);
        break;
    case OTTO_ACTION_DANCE:
        dance_routine();
        break;
    case OTTO_ACTION_MOONWALK_LEFT:
        moonwalker_left(2);
        break;
    case OTTO_ACTION_MOONWALK_RIGHT:
        moonwalker_right(2);
        break;
    case OTTO_ACTION_CRUSAITO_1:
        crusaito(2);
        break;
    case OTTO_ACTION_FLAPPING_1:
        flapping(2);
        break;
    case OTTO_ACTION_SWING:
        swing(2);
        break;
    case OTTO_ACTION_TIPTOE_SWING:
        tiptoe_swing(2);
        break;
    case OTTO_ACTION_BEND_LEFT:
        bend_left(2);
        break;
    case OTTO_ACTION_BEND_RIGHT:
        bend_right(2);
        break;
    case OTTO_ACTION_SHAKE_LEFT:
        shake_left(2);
        break;
    case OTTO_ACTION_SHAKE_RIGHT:
        shake_right(2);
        break;
    case OTTO_ACTION_UP_DOWN:
        up_down(2);
        break;
    case OTTO_ACTION_HAPPY:
        happy_face();
        break;
    case OTTO_ACTION_SUPER_HAPPY:
        super_happy_face();
        break;
    case OTTO_ACTION_SAD:
        sad_face();
        break;
    case OTTO_ACTION_SLEEPING:
        sleeping_face();
        break;
    case OTTO_ACTION_CONFUSED:
        confused_face();
        break;
    case OTTO_ACTION_LOVE:
        love_face();
        break;
    case OTTO_ACTION_ANGRY:
        angry_face();
        break;
    case OTTO_ACTION_WAVE:
        wave_gesture();
        break;
    case OTTO_ACTION_VICTORY:
        victory_gesture();
        break;
    case OTTO_ACTION_FAIL:
        fail_gesture();
        break;
    default:
        ESP_LOGW(TAG, "Unknown action: %d", action);
        break;
    }
}

void OttoRobotModule::dance_routine()
{
    ESP_LOGI(TAG, "Performing dance routine...");

    if (!initialized)
        return;

    // 使用OttoDIY库的各种动作创建舞蹈
    happy_face();
    delay(500);

    swing(4, 800);
    moonwalker_left(2, 1000);
    moonwalker_right(2, 1000);

    crusaito(2, 1000);
    flapping(2, 1000);

    up_down(4, 500);
    tiptoe_swing(4, 600);

    victory_gesture();
    delay(1000);

    home();
}

void OttoRobotModule::demo_all_actions()
{
    ESP_LOGI(TAG, "Demonstrating all Otto actions...");

    if (!initialized)
        return;

    // 基本移动
    walk_forward(2);
    delay(500);
    walk_backward(2);
    delay(500);
    turn_left(2);
    delay(500);
    turn_right(2);
    delay(500);

    // 高级动作
    moonwalker_left(2);
    delay(500);
    moonwalker_right(2);
    delay(500);

    swing(2);
    delay(500);
    up_down(2);
    delay(500);

    // 表情和手势
    happy_face();
    delay(1000);
    wave_gesture();
    delay(1000);
    victory_gesture();
    delay(1000);

    // 舞蹈
    dance_routine();

    home();
    ESP_LOGI(TAG, "Demo completed");
}

void OttoRobotModule::test_all_servos()
{
    ESP_LOGI(TAG, "Testing all servos...");

    if (!initialized)
        return;

    // 测试各个舵机的移动范围
    int test_positions[4];

    // 左腿测试
    ESP_LOGI(TAG, "Testing left leg servo...");
    test_positions[0] = 45;
    test_positions[1] = 90;
    test_positions[2] = 90;
    test_positions[3] = 90;
    myOtto._moveServos(1000, test_positions);
    delay(1000);

    test_positions[0] = 135;
    myOtto._moveServos(1000, test_positions);
    delay(1000);

    // 右腿测试
    ESP_LOGI(TAG, "Testing right leg servo...");
    test_positions[0] = 90;
    test_positions[1] = 45;
    myOtto._moveServos(1000, test_positions);
    delay(1000);

    test_positions[1] = 135;
    myOtto._moveServos(1000, test_positions);
    delay(1000);

    // 左脚测试
    ESP_LOGI(TAG, "Testing left foot servo...");
    test_positions[1] = 90;
    test_positions[2] = 45;
    myOtto._moveServos(1000, test_positions);
    delay(1000);

    test_positions[2] = 135;
    myOtto._moveServos(1000, test_positions);
    delay(1000);

    // 右脚测试
    ESP_LOGI(TAG, "Testing right foot servo...");
    test_positions[2] = 90;
    test_positions[3] = 45;
    myOtto._moveServos(1000, test_positions);
    delay(1000);

    test_positions[3] = 135;
    myOtto._moveServos(1000, test_positions);
    delay(1000);

    // 回到中心位置
    home();
    ESP_LOGI(TAG, "All servo tests completed");
}

void OttoRobotModule::test_basic_movements()
{
    ESP_LOGI(TAG, "Testing basic movements...");

    walk_forward(2);
    delay(1000);

    walk_backward(2);
    delay(1000);

    turn_left(2);
    delay(1000);

    turn_right(2);
    delay(1000);

    ESP_LOGI(TAG, "Basic movement tests completed");
}

void OttoRobotModule::test_gestures()
{
    ESP_LOGI(TAG, "Testing gestures...");

    happy_face();
    delay(2000);

    sad_face();
    delay(2000);

    wave_gesture();
    delay(2000);

    victory_gesture();
    delay(2000);

    ESP_LOGI(TAG, "Gesture tests completed");
}

void OttoRobotModule::test_dance_routines()
{
    ESP_LOGI(TAG, "Testing dance routines...");

    dance_routine();

    ESP_LOGI(TAG, "Dance routine tests completed");
}

void OttoRobotModule::test_all()
{
    ESP_LOGI(TAG, "Running all Otto robot tests...");

    test_all_servos();
    delay(1000);

    test_basic_movements();
    delay(1000);

    test_gestures();
    delay(1000);

    test_dance_routines();

    ESP_LOGI(TAG, "All Otto robot tests completed");
}

void OttoRobotModule::emergency_stop()
{
    ESP_LOGI(TAG, "Emergency stop activated!");

    if (initialized)
    {
        // 使用我们自己的home()函数，保持trim值
        home();
        initialized = false;
    }
}

void OttoRobotModule::print_otto_info()
{
    ESP_LOGI(TAG, "=== Otto Robot Information ===");
    ESP_LOGI(TAG, "Library: OttoDIY Library v13.0.0");
    ESP_LOGI(TAG, "Initialized: %s", initialized ? "Yes" : "No");
    ESP_LOGI(TAG, "Move Speed: %dms", move_speed);
    ESP_LOGI(TAG, "Move Size: %d", move_size);
    ESP_LOGI(TAG, "Servo Pins: LL=%d, RL=%d, LF=%d, RF=%d",
             pin_left_leg, pin_right_leg, pin_left_foot, pin_right_foot);
    ESP_LOGI(TAG, "Servo Trims: LL=%d, RL=%d, LF=%d, RF=%d",
             trim_left_leg, trim_right_leg, trim_left_foot, trim_right_foot);
    ESP_LOGI(TAG, "==============================");
}

void OttoRobotModule::print_servo_positions()
{
    // 注意: OttoDIY库没有直接获取当前位置的函数
    // 这里我们只能打印配置信息
    ESP_LOGI(TAG, "Current servo configuration:");
    ESP_LOGI(TAG, "Left Leg Pin: %d, Trim: %d", pin_left_leg, trim_left_leg);
    ESP_LOGI(TAG, "Right Leg Pin: %d, Trim: %d", pin_right_leg, trim_right_leg);
    ESP_LOGI(TAG, "Left Foot Pin: %d, Trim: %d", pin_left_foot, trim_left_foot);
    ESP_LOGI(TAG, "Right Foot Pin: %d, Trim: %d", pin_right_foot, trim_right_foot);
}

void OttoRobotModule::calibration_mode()
{
    ESP_LOGI(TAG, "=== 进入舵机校准模式 ===");
    print_calibration_help();

    if (!initialized)
    {
        ESP_LOGE(TAG, "Otto未初始化，无法进行校准");
        return;
    }

    // 先回到home位置
    home();
    delay(1000);

    ESP_LOGI(TAG, "当前Trim值: LL=%d, RL=%d, LF=%d, RF=%d",
             trim_left_leg, trim_right_leg, trim_left_foot, trim_right_foot);
    ESP_LOGI(TAG, "请观察Otto的姿态是否标准：");
    ESP_LOGI(TAG, "- 左右腿应该垂直向下");
    ESP_LOGI(TAG, "- 左右脚应该平行向前");
    ESP_LOGI(TAG, "- 整体应该保持平衡");
}

void OttoRobotModule::get_current_trims(int &trim_LL, int &trim_RL, int &trim_LF, int &trim_RF)
{
    trim_LL = trim_left_leg;
    trim_RL = trim_right_leg;
    trim_LF = trim_left_foot;
    trim_RF = trim_right_foot;
}

void OttoRobotModule::print_calibration_help()
{
    ESP_LOGI(TAG, "=== Otto舵机校准指南 ===");
    ESP_LOGI(TAG, "校准目标：确保Otto在home位置时姿态标准");
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "1. 标准姿态要求：");
    ESP_LOGI(TAG, "   - 左腿(LL)和右腿(RL)：垂直向下，平行");
    ESP_LOGI(TAG, "   - 左脚(LF)和右脚(RF)：平行向前，水平");
    ESP_LOGI(TAG, "   - 整体平衡，无倾斜");
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "2. Trim调整规则：");
    ESP_LOGI(TAG, "   - 舵机偏左(逆时针)：Trim值为正数(+1到+30)");
    ESP_LOGI(TAG, "   - 舵机偏右(顺时针)：Trim值为负数(-1到-30)");
    ESP_LOGI(TAG, "   - 每次调整1-5度，逐步微调");
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "3. 调用示例：");
    ESP_LOGI(TAG, "   ottoRobot.set_servo_trims(0, 5, -3, 2);");
    ESP_LOGI(TAG, "   ottoRobot.save_trims_to_eeprom();");
    ESP_LOGI(TAG, "=========================");
}

void OttoRobotModule::test_individual_servos()
{
    ESP_LOGI(TAG, "=== 单独测试每个舵机 ===");

    if (!initialized)
    {
        ESP_LOGE(TAG, "Otto未初始化，无法测试舵机");
        return;
    }

    int home_positions[4] = {90, 90, 90, 90}; // 标准home位置

    ESP_LOGI(TAG, "测试各舵机回到home位置...");

    // 显示当前trim值
    ESP_LOGI(TAG, "当前Trim值: LL=%d, RL=%d, LF=%d, RF=%d",
             trim_left_leg, trim_right_leg, trim_left_foot, trim_right_foot);

    // 设置home位置
    myOtto._moveServos(1000, home_positions);
    delay(2000);

    ESP_LOGI(TAG, "请观察每个舵机的位置:");
    ESP_LOGI(TAG, "- 左腿(Pin %d): 应该垂直向下", pin_left_leg);
    ESP_LOGI(TAG, "- 右腿(Pin %d): 应该垂直向下", pin_right_leg);
    ESP_LOGI(TAG, "- 左脚(Pin %d): 应该平行向前", pin_left_foot);
    ESP_LOGI(TAG, "- 右脚(Pin %d): 应该平行向前", pin_right_foot);
}

void OttoRobotModule::adjust_left_leg_trim(int adjustment)
{
    ESP_LOGI(TAG, "调整前 - 左腿Trim值: %d", trim_left_leg);

    trim_left_leg += adjustment;

    // 限制trim值在合理范围内
    if (trim_left_leg > 30)
        trim_left_leg = 30;
    if (trim_left_leg < -30)
        trim_left_leg = -30;

    ESP_LOGI(TAG, "调整后 - 左腿Trim值: %d", trim_left_leg);
    ESP_LOGI(TAG, "应用trim值: LL=%d, RL=%d, LF=%d, RF=%d",
             trim_left_leg, trim_right_leg, trim_left_foot, trim_right_foot);

    // 应用新的trim值
    myOtto.setTrims(trim_left_leg, trim_right_leg, trim_left_foot, trim_right_foot);

    ESP_LOGI(TAG, "左腿Trim调整: %+d, 新值: %d", adjustment, trim_left_leg);

    // 使用_moveServos直接移动到home位置，保持舵机连接
    ESP_LOGI(TAG, "移动到home位置并保持舵机连接...");
    int home_positions[4] = {90, 90, 90, 90};
    myOtto._moveServos(1000, home_positions);
    ESP_LOGI(TAG, "移动完成，trim效果应该可见");

    // 自动保存trim值到EEPROM
    save_trims_to_eeprom();
    ESP_LOGI(TAG, "Trim值已自动保存到EEPROM");
    delay(500);
}

void OttoRobotModule::adjust_left_foot_trim(int adjustment)
{
    trim_left_foot += adjustment;

    // 限制trim值在合理范围内
    if (trim_left_foot > 30)
        trim_left_foot = 30;
    if (trim_left_foot < -30)
        trim_left_foot = -30;

    // 应用新的trim值
    myOtto.setTrims(trim_left_leg, trim_right_leg, trim_left_foot, trim_right_foot);

    ESP_LOGI(TAG, "左脚Trim调整: %+d, 新值: %d", adjustment, trim_left_foot);

    // 使用_moveServos直接移动到home位置，保持舵机连接
    int home_positions[4] = {90, 90, 90, 90};
    myOtto._moveServos(1000, home_positions);

    // 自动保存trim值到EEPROM
    save_trims_to_eeprom();
    ESP_LOGI(TAG, "Trim值已自动保存到EEPROM");
    delay(500);
}

void OttoRobotModule::adjust_right_leg_trim(int adjustment)
{
    trim_right_leg += adjustment;

    // 限制trim值在合理范围内
    if (trim_right_leg > 30)
        trim_right_leg = 30;
    if (trim_right_leg < -30)
        trim_right_leg = -30;

    // 应用新的trim值
    myOtto.setTrims(trim_left_leg, trim_right_leg, trim_left_foot, trim_right_foot);

    ESP_LOGI(TAG, "右腿Trim调整: %+d, 新值: %d", adjustment, trim_right_leg);

    // 使用_moveServos直接移动到home位置，保持舵机连接
    int home_positions[4] = {90, 90, 90, 90};
    myOtto._moveServos(1000, home_positions);

    // 自动保存trim值到EEPROM
    save_trims_to_eeprom();
    ESP_LOGI(TAG, "Trim值已自动保存到EEPROM");
    delay(500);
}

void OttoRobotModule::adjust_right_foot_trim(int adjustment)
{
    trim_right_foot += adjustment;

    // 限制trim值在合理范围内
    if (trim_right_foot > 30)
        trim_right_foot = 30;
    if (trim_right_foot < -30)
        trim_right_foot = -30;

    // 应用新的trim值
    myOtto.setTrims(trim_left_leg, trim_right_leg, trim_left_foot, trim_right_foot);

    ESP_LOGI(TAG, "右脚Trim调整: %+d, 新值: %d", adjustment, trim_right_foot);

    // 使用_moveServos直接移动到home位置，保持舵机连接
    int home_positions[4] = {90, 90, 90, 90};
    myOtto._moveServos(1000, home_positions);

    // 自动保存trim值到EEPROM
    save_trims_to_eeprom();
    ESP_LOGI(TAG, "Trim值已自动保存到EEPROM");
    delay(500);
}