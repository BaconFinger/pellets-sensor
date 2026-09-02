#pragma once

#include "app/i2c_bus.hpp"
#include "stm32f4xx_hal.h"

namespace firmware {

/// app::I2cBus backend built on the STM32 HAL's blocking I2C master API.
class Stm32I2cBus final : public app::I2cBus {
public:
    explicit Stm32I2cBus(I2C_HandleTypeDef& hi2c, uint32_t timeout_ms = 100);

    bool Write(uint8_t address, const uint8_t* data, size_t length) override;
    bool Read(uint8_t address, uint8_t* data, size_t length) override;

private:
    I2C_HandleTypeDef& hi2c_;
    uint32_t timeout_ms_;
};

}  // namespace firmware
