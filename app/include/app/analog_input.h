//
// Created by Dylan Temple on 2026-09-18.
//

#pragma once

namespace app {

    class AnalogInput {
    public:
        virtual ~AnalogInput() = default;
        virtual float ReadVoltage() = 0;   // volts, already converted from raw counts
    };

} // app
