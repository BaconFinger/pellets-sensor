#include "app/si7021.hpp"

#include <array>
#include <cstdint>

#include <gtest/gtest.h>

namespace {

class FakeI2cBus : public app::I2cBus {
public:
    bool Write(uint8_t address, const uint8_t* data, size_t length) override {
        last_address = address;
        last_command = (length > 0) ? data[0] : 0;
        write_count++;
        return write_ok;
    }

    bool Read(uint8_t address, uint8_t* data, size_t length) override {
        last_address = address;
        read_count++;
        if (!read_ok) {
            return false;
        }
        for (size_t i = 0; i < length && i < response.size(); ++i) {
            data[i] = response[i];
        }
        return true;
    }

    uint8_t last_address = 0;
    uint8_t last_command = 0;
    int write_count = 0;
    int read_count = 0;
    bool write_ok = true;
    bool read_ok = true;
    std::array<uint8_t, 2> response{0, 0};
};

constexpr uint8_t kMeasureTemperatureHoldMaster = 0xE3;
constexpr uint8_t kMeasureRelativeHumidityHoldMaster = 0xE5;

}  // namespace

TEST(Si7021Test, ReadTemperatureConvertsRawValueUsingDatasheetFormula) {
    FakeI2cBus bus;
    bus.response = {0x6A, 0x26};  // raw = 0x6A26

    app::Si7021 sensor(bus);
    const auto temperature = sensor.ReadTemperatureCelsius();

    ASSERT_TRUE(temperature.has_value());
    EXPECT_NEAR(*temperature, 26.011F, 0.01F);
}

TEST(Si7021Test, ReadHumidityConvertsRawValueUsingDatasheetFormula) {
    FakeI2cBus bus;
    bus.response = {0x4E, 0x85};  // raw = 0x4E85

    app::Si7021 sensor(bus);
    const auto humidity = sensor.ReadHumidityPercent();

    ASSERT_TRUE(humidity.has_value());
    EXPECT_NEAR(*humidity, 32.3396F, 0.01F);
}

TEST(Si7021Test, ReadTemperatureSendsHoldMasterCommandToConfiguredAddress) {
    FakeI2cBus bus;
    app::Si7021 sensor(bus, 0x40);

    sensor.ReadTemperatureCelsius();

    EXPECT_EQ(bus.last_command, kMeasureTemperatureHoldMaster);
    EXPECT_EQ(bus.last_address, 0x40);
}

TEST(Si7021Test, ReadHumiditySendsHoldMasterCommand) {
    FakeI2cBus bus;
    app::Si7021 sensor(bus);

    sensor.ReadHumidityPercent();

    EXPECT_EQ(bus.last_command, kMeasureRelativeHumidityHoldMaster);
}

TEST(Si7021Test, MasksOffTheTwoStatusBitsBeforeConverting) {
    FakeI2cBus bus_with_status_bits;
    bus_with_status_bits.response = {0x4E, 0x85};  // low bits = 01, status bits set

    FakeI2cBus bus_without_status_bits;
    bus_without_status_bits.response = {0x4E, 0x84};  // same raw value, bits already clear

    app::Si7021 sensor_a(bus_with_status_bits);
    app::Si7021 sensor_b(bus_without_status_bits);

    EXPECT_FLOAT_EQ(*sensor_a.ReadHumidityPercent(), *sensor_b.ReadHumidityPercent());
}

TEST(Si7021Test, ReadTemperatureFailsWhenWriteFails) {
    FakeI2cBus bus;
    bus.write_ok = false;

    app::Si7021 sensor(bus);

    EXPECT_FALSE(sensor.ReadTemperatureCelsius().has_value());
    EXPECT_EQ(bus.read_count, 0);  // no point reading if the command never went out
}

TEST(Si7021Test, ReadHumidityFailsWhenReadFails) {
    FakeI2cBus bus;
    bus.read_ok = false;

    app::Si7021 sensor(bus);

    EXPECT_FALSE(sensor.ReadHumidityPercent().has_value());
}

TEST(Si7021Test, HumidityIsClampedToZeroToHundredPercent) {
    FakeI2cBus bus;
    bus.response = {0x00, 0x00};  // raw = 0 -> formula would give a negative value

    app::Si7021 sensor(bus);
    const auto humidity = sensor.ReadHumidityPercent();

    ASSERT_TRUE(humidity.has_value());
    EXPECT_GE(*humidity, 0.0F);
}
