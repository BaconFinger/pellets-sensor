//
// Created by Dylan Temple on 2026-09-18.
//

#pragma once
#include "app/analog_input.h"
#include "stm32f4xx_hal.h"

namespace firmware {

class Stm32AdcInput final : public app::AnalogInput {
public:
    explicit Stm32AdcInput(ADC_HandleTypeDef& hadc1);

    float ReadVoltage() override;

private:
    ADC_HandleTypeDef& adc1_handle_;
};

} // firmware