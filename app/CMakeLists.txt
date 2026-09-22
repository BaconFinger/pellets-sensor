# Hardware-independent application logic.
#
# Everything here depends only on the app::I2cBus interface, never on the
# STM32 HAL or any register access, so it compiles unmodified for both the
# ARM firmware target and the host unit tests.

add_library(pellets_app STATIC
    src/si7021.cpp
        include/app/goertzel.h
        include/app/audio_signal_processor.h
        include/app/logger.h
        include/app/fuel_level_controller.h
        include/app/array_helper.h
        include/app/analog_input.h
)

target_include_directories(pellets_app PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(pellets_app PUBLIC cxx_std_20)

if(NOT PELLETS_BUILD_FIRMWARE)
    target_compile_options(pellets_app PRIVATE -Wall -Wextra -Wpedantic)
endif()
