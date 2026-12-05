#include "AppAudio.hpp"
#include "AppDriver.hpp"
#include "AppMem.hpp"
#include "AppRmaker.hpp"

namespace
{
    app::AppAudio app_audio;
    app::AppDriver app_driver;
    app::AppMem app_mem;
    app::AppRmaker app_rmaker;
}

extern "C" void app_main(void)
{
    app_mem.print();
    app_driver.init();
    app_rmaker.init();
    app_audio.init([](bool crying) { app_rmaker.update(crying); });

    app_mem.print();
    app_rmaker.start();
    app_driver.start();
    app_audio.start();

    app_mem.monitor();
}