#include "Dron.h"

static void FlyTask(void *param)
{
    Dron *dronParam = static_cast<Dron *>(param);
    TickType_t tick = xTaskGetTickCount();
    constexpr TickType_t PERIOD = pdMS_TO_TICKS(4);

    while (true)
    {
        dronParam->Fly();
        vTaskDelayUntil(&tick, PERIOD);
    }
}

extern "C" void app_main(void)
{
    static Dron dron;
    dron.Init();

    xTaskCreatePinnedToCore(FlyTask, "FlyTask", 4096, &dron, 5, nullptr, 1);
}