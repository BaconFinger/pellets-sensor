#pragma once

#include <cstdint>
#include <optional>

#include "app/i2c_bus.hpp"

namespace app {

/// Driver for the Silicon Labs Si7021 I2C relative humidity and temperature
/// sensor. This is the example peripheral wired to I2C1 on the Nucleo-64
/// board (see firmware/src/main.cpp) and modeled in Renode by
/// Sensors.SI70xx (see renode/platforms/nucleo_f401re.repl).
///
/// Uses "hold master mode" commands, so each measurement is a single
/// write-then-read I2C transaction: the sensor stretches the clock while it
/// converts, which the STM32 I2C peripheral handles transparently.
class Si7021 {
public:
    static constexpr uint8_t kDefaultAddress = 0x40;

    explicit Si7021(I2cBus& bus, uint8_t address = kDefaultAddress);

    /// Reads relative humidity in %RH. std::nullopt on I2C failure.
    std::optional<float> ReadHumidityPercent();

    /// Reads temperature in degrees Celsius. std::nullopt on I2C failure.
    std::optional<float> ReadTemperatureCelsius();

private:
    std::optional<uint16_t> MeasureRaw(uint8_t command);

    I2cBus& bus_;
    uint8_t address_;
};

}  // namespace app
