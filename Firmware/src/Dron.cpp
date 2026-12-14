#include "Dron.h"
#include "Control.h"
#include <algorithm>

void Dron::Init()
{
    for (Motor &i : _motors)
    {
        i.Init();
    };
    _control.Init();
    
    TaskHandle_t taskHandleFly;
    xTaskCreatePinnedToCore(FlyTask, "FlyTask", 4096, this, 5, &taskHandleFly, 1);
    _gy87.Initialice(taskHandleFly);
}

void Dron::FlyTask(void *param)
{
    Dron *dronParam = static_cast<Dron *>(param);

    while (true)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        dronParam->Fly();
    }
}

std::array<uint8_t, Dron::NUMBER_OF_MOTORS> Dron::CalculatePower(Control::ControlDirection direction)
{
    float throttle = static_cast<float>(direction.ThrottleRT);
    float pitch = static_cast<float>(direction.Pitch) * MAX_TILT_DEG;
    float roll = static_cast<float>(direction.Roll) * MAX_TILT_DEG;
    float yaw = static_cast<float>(direction.Yaw) * MAX_YAW_RATE;

    if (throttle < 10.0f)
    {
        _pidRoll.IntegralSum = 0.0f;
        _pidPitch.IntegralSum = 0.0f;
        _pidYaw.IntegralSum = 0.0f;
    }

    float currentRoll = _gy87.GetRoll();
    float currentPitch = _gy87.GetPitch();
    Vector3F gyro = _gy87.GetGyro();

    float errorRoll = roll - currentRoll;
    float errorPitch = pitch - currentPitch;
    float errorYaw = yaw - gyro.Z;

    float rollOut = ComputePid(_pidRoll, errorRoll, gyro.X);
    float pitchOut = ComputePid(_pidPitch, errorPitch, gyro.Y);
    float yawOut = ComputePid(_pidYaw, errorYaw, 0.0f);

    std::array<float, NUMBER_OF_MOTORS> raw = {
        throttle - pitchOut + rollOut - yawOut, // 0: FL (CW)
        throttle - pitchOut - rollOut + yawOut, // 1: FR (CCW)
        throttle + pitchOut + rollOut + yawOut, // 2: RL (CCW)
        throttle + pitchOut - rollOut - yawOut  // 3: RR (CW)
    };

    return Clamp(raw);
}

std::array<uint8_t, Dron::NUMBER_OF_MOTORS> Dron::Clamp(const std::array<float, NUMBER_OF_MOTORS> &raw)
{
    constexpr float MIN_PERCENT = 5.0f;
    constexpr float MAX_PERCENT = 100.0f;

    std::array<uint8_t, NUMBER_OF_MOTORS> power{};
    for (std::size_t i = 0; i < NUMBER_OF_MOTORS; ++i)
    {
        power[i] = static_cast<uint8_t>(std::clamp(raw[i], MIN_PERCENT, MAX_PERCENT));
    }

    return power;
}

float Dron::ComputePid(PID &pid, float error, float gyroRate)
{
    float p = pid.Proportonial * error;

    pid.IntegralSum += error * _gy87.GetDt();
    pid.IntegralSum = std::clamp(pid.IntegralSum, -pid.MaxIntegral, pid.MaxIntegral);
    float i = pid.Integral * pid.IntegralSum;

    float d = -pid.Derivation * gyroRate;

    return p + i + d;
}

bool Dron::ArmDrone(Control::ControlDirection direction)
{

    if (direction.Start != 0 && !_lastStart)
    {
        _started = !_started;
    }
    _lastStart = (direction.Start != 0);

    if (!_started)
    {
        _pidRoll.IntegralSum = 0.0f;
        _pidPitch.IntegralSum = 0.0f;
        _pidYaw.IntegralSum = 0.0f;
    }

    return _started;
}

void Dron::Fly()
{

    Control::ControlDirection direcction = _control.GetDirecction();
    std::array<uint8_t, NUMBER_OF_MOTORS> powerToEngines = {};
    if (ArmDrone(direcction))
    {
        _gy87.UpdateAcceleration();
        powerToEngines = CalculatePower(direcction);
    }

    for (size_t i = 0; i < powerToEngines.size(); i++)
    {
        _motors[i].Power(powerToEngines[i]);
    }
}
