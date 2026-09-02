#pragma once

namespace app {

class Logger {
public:
    virtual ~Logger() = default;
    virtual void WriteLine(const char* text) const = 0;
};

} // namespace app
