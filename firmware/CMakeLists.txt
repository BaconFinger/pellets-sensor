# STM32F401RE (Nucleo-64) firmware. Only processed under the `firmware`
# CMake preset, which applies cmake/arm-none-eabi-gcc.cmake as the toolchain.
#
# Vendors real ST-provided CMSIS/HAL sources via FetchContent, at pinned
# tags, instead of hand-written register code or a checked-in copy: this is
# the same CMSIS device pack + HAL driver STM32CubeMX would drop into a
# generated project, just fetched instead of vendored, which is the standard
# way modern CMake-based STM32 projects (e.g. the stm32-cmake ecosystem)
# consume them.

include(FetchContent)

set(FETCHCONTENT_QUIET OFF)

FetchContent_Declare(
    cmsis_core
    GIT_REPOSITORY https://github.com/STMicroelectronics/cmsis_core.git
    GIT_TAG        v5.9.0
    GIT_SHALLOW    TRUE
)
FetchContent_Declare(
    cmsis_device_f4
    GIT_REPOSITORY https://github.com/STMicroelectronics/cmsis_device_f4.git
    GIT_TAG        v2.6.11
    GIT_SHALLOW    TRUE
)
FetchContent_Declare(
    stm32f4xx_hal_driver
    GIT_REPOSITORY https://github.com/STMicroelectronics/stm32f4xx_hal_driver.git
    GIT_TAG        v1.8.5
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(cmsis_core cmsis_device_f4 stm32f4xx_hal_driver)

# --- CMSIS device support: startup file + system init for STM32F401xE -----
add_library(cmsis STATIC
    ${cmsis_device_f4_SOURCE_DIR}/Source/Templates/system_stm32f4xx.c
    ${cmsis_device_f4_SOURCE_DIR}/Source/Templates/gcc/startup_stm32f401xe.s
)
target_include_directories(cmsis PUBLIC
    ${cmsis_device_f4_SOURCE_DIR}/Include
    ${cmsis_core_SOURCE_DIR}/Core/Include
)
target_compile_definitions(cmsis PUBLIC STM32F401xE)

# --- STM32F4 HAL driver -----------------------------------------------------
# Compile the whole Src/ tree (minus the *_template.c files, which are meant
# to be copied and edited, not compiled directly): unused modules compile
# down to nothing because each source file no-ops itself via the
# HAL_xxx_MODULE_ENABLED guards in firmware/config/stm32f4xx_hal_conf.h.
file(GLOB HAL_SOURCES ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/*.c)
list(FILTER HAL_SOURCES EXCLUDE REGEX ".*_template\\.c$")

add_library(stm32f4xx_hal STATIC ${HAL_SOURCES})
target_include_directories(stm32f4xx_hal PUBLIC
    ${stm32f4xx_hal_driver_SOURCE_DIR}/Inc
    ${stm32f4xx_hal_driver_SOURCE_DIR}/Inc/Legacy
    ${CMAKE_CURRENT_SOURCE_DIR}/config  # stm32f4xx_hal_conf.h
)
target_link_libraries(stm32f4xx_hal PUBLIC cmsis)
target_compile_definitions(stm32f4xx_hal PUBLIC USE_HAL_DRIVER)

# --- Firmware executable ----------------------------------------------------
add_executable(pellets_sensor_firmware
    src/main.cpp
    src/stm32_i2c_bus.cpp
    src/stm32_adc_input.cpp
    src/uart_logger.cpp
    src/stm32f4xx_hal_msp.cpp
    src/stm32f4xx_it.cpp
)

target_include_directories(pellets_sensor_firmware PRIVATE include)

target_link_libraries(pellets_sensor_firmware PRIVATE
    pellets_app
    stm32f4xx_hal
    cmsis
)

target_compile_options(pellets_sensor_firmware PRIVATE
    -fno-exceptions
    -fno-rtti
    -fno-threadsafe-statics
    -Wall
    -Wextra
)

set(LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/linker/STM32F401XE_FLASH.ld)

target_link_options(pellets_sensor_firmware PRIVATE
    -T${LINKER_SCRIPT}
    -Wl,-Map=$<TARGET_FILE_DIR:pellets_sensor_firmware>/pellets_sensor_firmware.map
    -Wl,--gc-sections
    --specs=nano.specs
    --specs=nosys.specs
    # newlib-nano's snprintf() drops %f silently unless this is pulled in.
    -Wl,-u,_printf_float
)
set_target_properties(pellets_sensor_firmware PROPERTIES
    LINK_DEPENDS ${LINKER_SCRIPT}
    SUFFIX ".elf"
)

# --- Post-build: .hex/.bin + size report, standard for flashing/CI --------
find_program(ARM_OBJCOPY arm-none-eabi-objcopy REQUIRED)
find_program(ARM_SIZE arm-none-eabi-size REQUIRED)

add_custom_command(TARGET pellets_sensor_firmware POST_BUILD
    COMMAND ${ARM_OBJCOPY} -O ihex
            $<TARGET_FILE:pellets_sensor_firmware>
            $<TARGET_FILE_DIR:pellets_sensor_firmware>/pellets_sensor_firmware.hex
    COMMAND ${ARM_OBJCOPY} -O binary
            $<TARGET_FILE:pellets_sensor_firmware>
            $<TARGET_FILE_DIR:pellets_sensor_firmware>/pellets_sensor_firmware.bin
    COMMAND ${ARM_SIZE} $<TARGET_FILE:pellets_sensor_firmware>
    COMMENT "Generating pellets_sensor_firmware.hex/.bin and size report"
)
