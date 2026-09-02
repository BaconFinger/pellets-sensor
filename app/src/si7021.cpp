#include "app/si7021.hpp"

namespace app {

namespace {

// Si7021 command set (see the "I2C Commands" table in the Si7021 datasheet).
constexpr uint8_t kMeasureRelativeHumidityHoldMaster = 0xE5;
constexpr uint8_t kMeasureTemperatureHoldMaster = 0xE3;

// The two least-significant bits of every raw reading are status bits, not
// part of the measurement, and must be masked off before conversion.
constexpr uint16_t kRawValueMask = 0xFFFC;

}  // namespace

Si7021::Si7021(I2cBus& bus, uint8_t address) : bus_(bus), address_(address) {}

std::optional<uint16_t> Si7021::MeasureRaw(uint8_t command) {
    if (!bus_.Write(address_, &command, 1)) {
        return std::nullopt;
    }

    uint8_t raw[2] = {0, 0};
    if (!bus_.Read(address_, raw, sizeof(raw))) {
        return std::nullopt;
    }

    const auto value = static_cast<uint16_t>((static_cast<uint16_t>(raw[0]) << 8) | raw[1]);
    return static_cast<uint16_t>(value & kRawValueMask);
}

std::optional<float> Si7021::ReadHumidityPercent() {
    const auto raw = MeasureRaw(kMeasureRelativeHumidityHoldMaster);
    if (!raw) {
        return std::nullopt;
    }

    // Datasheet conversion: RH% = 125 * rawRH / 65536 - 6, clamped to a
    // physically valid range.
    float humidity = (125.0F * static_cast<float>(*raw) / 65536.0F) - 6.0F;
    if (humidity < 0.0F) {
        humidity = 0.0F;
    } else if (humidity > 100.0F) {
        humidity = 100.0F;
    }
    return humidity;
}

std::optional<float> Si7021::ReadTemperatureCelsius() {
    const auto raw = MeasureRaw(kMeasureTemperatureHoldMaster);
    if (!raw) {
        return std::nullopt;
    }

    // Datasheet conversion: Temp(C) = 175.72 * rawTemp / 65536 - 46.85.
    return (175.72F * static_cast<float>(*raw) / 65536.0F) - 46.85F;
}

}  // namespace app
