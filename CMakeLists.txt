cmake_minimum_required(VERSION 3.22)

project(pellets_sensor LANGUAGES C CXX ASM)

# This top-level file is shared by two very different configurations, picked
# via CMakePresets.json:
#
#   * `firmware`    - cross-compiles for the STM32F401RE target (Cortex-M4F).
#                     Configured with cmake/arm-none-eabi-gcc.cmake.
#   * `unit-tests`  - builds and runs the host-native GoogleTest suite for the
#                     hardware-independent application logic.
#
# `app/` contains the hardware-independent C++ that both configurations
# compile: it depends only on the app::I2cBus interface, never on the STM32
# HAL, so it can be exercised on the host with a fake bus in unit tests.
option(PELLETS_BUILD_FIRMWARE "Build the cross-compiled STM32 firmware" OFF)
option(PELLETS_BUILD_TESTS "Build the host-native unit test suite" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory(app)

if(PELLETS_BUILD_FIRMWARE)
    add_subdirectory(firmware)
endif()

if(PELLETS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
