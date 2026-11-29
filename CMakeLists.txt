cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

set(ESP_RAINMAKER "common_files/esp-rainmaker")
set(ESP_SKAINET "common_files/esp-skainet/components")

set(COMPONENT_DIRS
     "${ESP_RAINMAKER}/components/esp-insights/components"
     "${ESP_RAINMAKER}/components"
     "${ESP_RAINMAKER}/examples/common"

     "${ESP_SKAINET}/espressif__esp-dsp"
     "${ESP_SKAINET}/espressif__esp-sr"
     "${ESP_SKAINET}/espressif__esp_codec_dev"
     "${ESP_SKAINET}/hardware_driver"
     "${ESP_SKAINET}/sr_ringbuf"
)

project(baby_monitor)

idf_build_set_property(COMPILE_OPTIONS "-fdiagnostics-color=always" APPEND)
idf_build_set_property(COMPILE_OPTIONS "-Wno-unused-variable" APPEND)
idf_build_set_property(COMPILE_OPTIONS "-Wno-maybe-uninitialized" APPEND)
idf_build_set_property(COMPILE_OPTIONS "-Wno-error=format=" APPEND)
idf_build_set_property(COMPILE_OPTIONS "-Wno-unused-but-set-parameter" APPEND)
idf_build_set_property(COMPILE_OPTIONS "-Wno-error=nonnull-compare" APPEND)
idf_build_set_property(COMPILE_OPTIONS "-Wno-error=stringop-truncation" APPEND)
idf_build_set_property(COMPILE_OPTIONS "-DEI_PORTING_ESPRESSIF=1" APPEND)