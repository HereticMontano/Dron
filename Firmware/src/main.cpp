#include "Dron.h"

//This task is us just to link all the events created on cascade to the core 1 
static void Init(void* arg)
{
    static_cast<Dron*>(arg)->Init();
    vTaskDelete(nullptr);
}

extern "C" void app_main(void)
{
    static Dron dron;    
    xTaskCreatePinnedToCore(Init, "Init", 4096, &dron, 1, nullptr, 1);
}