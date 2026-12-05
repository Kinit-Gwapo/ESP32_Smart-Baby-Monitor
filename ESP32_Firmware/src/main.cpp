#include "AppAudio.hpp"
#include "AppMem.hpp"
#include "AppRmaker.hpp"

namespace
{
    app::AppAudio app_audio;
    app::AppMem app_mem;
    app::AppRmaker app_rmaker;
}

extern "C" void app_main(void) {}