#pragma once

#include <cstddef>
#include <cstdint>

namespace app {

/// Minimal abstraction over a blocking I2C master, just enough to drive
/// simple register/command-based sensor ICs.
///
/// Hardware backends (see firmware/include/stm32_i2c_bus.hpp) implement this
/// on top of the STM32 HAL; host-side unit tests implement it with a fake
/// that returns canned bytes. Driver classes such as Si7021 depend only on
/// this interface, which is what makes them testable off-target.
class I2cBus {
public:
    virtual ~I2cBus() = default;

    /// Writes `length` bytes from `data` to the device at 7-bit `address`.
    /// Returns true on success.
    virtual bool Write(uint8_t address, const uint8_t* data, size_t length) = 0;

    /// Reads `length` bytes into `data` from the device at 7-bit `address`.
    /// Returns true on success.
    virtual bool Read(uint8_t address, uint8_t* data, size_t length) = 0;
};

}  // namespace app
