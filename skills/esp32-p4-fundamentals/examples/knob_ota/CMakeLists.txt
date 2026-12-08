cmake_minimum_required(VERSION 3.22)
set(SUPPORTED_TARGETS esp32p4)
set(PROJECT_VER "1.0.0")
set(KNOB_COMMON "$ENV{KNOB_COMMON}" CACHE PATH "Waveshare examples/esp-idf/common")
if(NOT EXISTS "${KNOB_COMMON}/knob_wireless/sdkconfig.defaults.wireless")
    message(FATAL_ERROR "Set KNOB_COMMON to the Waveshare examples/esp-idf/common directory")
endif()
include("${KNOB_COMMON}/knob_board/project.cmake")
list(APPEND EXTRA_COMPONENT_DIRS "${KNOB_COMMON}/knob_wireless")
set(SDKCONFIG_DEFAULTS
    "${KNOB_COMMON}/knob_board/sdkconfig.defaults"
    "${KNOB_COMMON}/knob_wireless/sdkconfig.defaults.wireless"
    "${CMAKE_CURRENT_LIST_DIR}/../sdkconfig.ota"
    "${CMAKE_CURRENT_LIST_DIR}/sdkconfig.defaults")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(p4_knob_ota)
