# Host-native unit tests for the hardware-independent app/ library.
# Configure and run with:
#   cmake --preset unit-tests
#   ctest --preset unit-tests

include(FetchContent)

set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.15.2
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(googletest)

include(GoogleTest)

add_executable(pellets_app_tests
    test_si7021.cpp
    test_goertzel.cpp
    adc_sample_generator.h
    test_fuel_level_controller.cpp
        ../app/include/app/array_helper.h
)

target_link_libraries(pellets_app_tests PRIVATE
    pellets_app
    GTest::gtest_main
)

target_compile_options(pellets_app_tests PRIVATE -Wall -Wextra -Wpedantic)

gtest_discover_tests(pellets_app_tests)
