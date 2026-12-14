#pragma once
#include <GY-87.h>
#include <array>
#include "Motor.h"
#include "Control.h"

class Dron
{
private:
    static constexpr uint8_t NUMBER_OF_MOTORS = 4;
    static constexpr float MAX_TILT_DEG = 25.0f / 100;
    static constexpr float MAX_YAW_RATE = 120.0f / 100;

    struct PID
    {
        float Proportonial = 0.0f;
        float Derivation = 0.0f;
        float Integral = 0.0f;
        float IntegralSum = 0.0f;
        float MaxIntegral = 15.0f;
    };

    Gy87 _gy87 = Gy87(GPIO_NUM_7, GPIO_NUM_6, GPIO_NUM_5);
    
    Control _control;
    PID _pidRoll = {.Proportonial = 1.0f, .Derivation = 0.0f, .Integral = 0.0f};
    PID _pidPitch = {.Proportonial = 1.0f, .Derivation = 0.0f, .Integral = 0.0f};
    PID _pidYaw = {.Proportonial = 0.5f, .Derivation = 0.0f, .Integral = 0.0f};

    Motor _motors[NUMBER_OF_MOTORS] = {
        Motor(GPIO_NUM_8, LEDC_CHANNEL_0),
        Motor(GPIO_NUM_9, LEDC_CHANNEL_1),
        Motor(GPIO_NUM_10, LEDC_CHANNEL_2),
        Motor(GPIO_NUM_11, LEDC_CHANNEL_3),
    };
    bool _started = false;
    bool _lastStart = false;

    static void FlyTask(void *param);
    std::array<uint8_t, NUMBER_OF_MOTORS> CalculatePower(Control::ControlDirection direction);
    std::array<uint8_t, NUMBER_OF_MOTORS> Clamp(const std::array<float, NUMBER_OF_MOTORS> &raw);
    float ComputePid(PID &pid, float error, float gyroRate);
    bool ArmDrone(Control::ControlDirection direction);

public:
    void Init();
    void Fly();
};
