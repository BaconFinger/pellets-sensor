#include "stm32_i2c_bus.hpp"

namespace firmware {

Stm32I2cBus::Stm32I2cBus(I2C_HandleTypeDef& hi2c, uint32_t timeout_ms)
    : hi2c_(hi2c), timeout_ms_(timeout_ms) {}

bool Stm32I2cBus::Write(uint8_t address, const uint8_t* data, size_t length) {
    // The STM32 HAL I2C API takes the address already shifted into the
    // upper 7 bits of the byte (i.e. the same byte that goes out on the
    // wire), while app::I2cBus uses the plain 7-bit address.
    const auto address_on_wire = static_cast<uint16_t>(address << 1);
    return HAL_I2C_Master_Transmit(&hi2c_, address_on_wire, const_cast<uint8_t*>(data),
                                    static_cast<uint16_t>(length), timeout_ms_) == HAL_OK;
}

bool Stm32I2cBus::Read(uint8_t address, uint8_t* data, size_t length) {
    const auto address_on_wire = static_cast<uint16_t>(address << 1);
    return HAL_I2C_Master_Receive(&hi2c_, address_on_wire, data, static_cast<uint16_t>(length),
                                   timeout_ms_) == HAL_OK;
}

}  // namespace firmware
