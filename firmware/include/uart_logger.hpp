#pragma once

#include "app/logger.h"
#include "stm32f4xx_hal.h"

namespace firmware {

/// Thin wrapper around blocking UART transmit, used for firmware log and
/// telemetry output.
///
/// Deliberately does *not* retarget the C library's stdout/printf: that
/// would require a full set of newlib syscall stubs. Instead callers format
/// into a local buffer with snprintf() (which needs no syscalls) and hand
/// the result to WriteLine().
class UartLogger : app::Logger {
public:
    explicit UartLogger(UART_HandleTypeDef& huart, uint32_t timeout_ms = 100);

    /// Writes `text` followed by "\r\n".
    void WriteLine(const char* text) const override;

private:
    UART_HandleTypeDef& huart_;
    uint32_t timeout_ms_;
};

}  // namespace firmware
