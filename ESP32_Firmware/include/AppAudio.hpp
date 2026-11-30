#pragma once

#include <cstring>
#include <functional>
#include <mutex>

#include "sdkconfig.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "dl_lib_coefgetter_if.h"
#include "edge-impulse-sdk/classifier/ei_run_classifier.h"
#include "esp_afe_sr_models.h"
#include "esp_board_init.h"
#include "model_path.h"