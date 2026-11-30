cmake_minimum_required(VERSION 3.16.0)

get_filename_component(COMMON_FILES "${CMAKE_CURRENT_LIST_DIR}/../common_files" ABSOLUTE)
set(ESP_RAINMAKER   "${COMMON_FILES}/esp-rainmaker")
set(ESP_SKAINET     "${COMMON_FILES}/esp-skainet/components")

set(EXTRA_COMPONENT_DIRS
     "${ESP_RAINMAKER}/components/esp-insights/components"
     "${ESP_RAINMAKER}/components"
     "${ESP_RAINMAKER}/examples/common"

     "${ESP_SKAINET}/espressif__esp-dsp"
     "${ESP_SKAINET}/espressif__esp-sr"
     "${ESP_SKAINET}/espressif__esp_codec_dev"
     "${ESP_SKAINET}/hardware_driver"
     "${ESP_SKAINET}/sr_ringbuf"
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(ESP32_Firmware)

idf_build_set_property(COMPILE_OPTIONS "-fdiagnostics-color=always" APPEND)
idf_build_set_property(COMPILE_OPTIONS "-DEI_PORTING_ESPRESSIF=1" APPEND)