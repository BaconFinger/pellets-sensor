#include "uart_logger.hpp"

#include <cstring>

namespace firmware {

UartLogger::UartLogger(UART_HandleTypeDef& huart, uint32_t timeout_ms)
    : huart_(huart), timeout_ms_(timeout_ms) {}

void UartLogger::WriteLine(const char* text) const {
    const auto length = static_cast<uint16_t>(std::strlen(text));
    HAL_UART_Transmit(&huart_, reinterpret_cast<const uint8_t*>(text), length, timeout_ms_);
    HAL_UART_Transmit(&huart_, reinterpret_cast<const uint8_t*>("\r\n"), 2, timeout_ms_);
}

}  // namespace firmware
