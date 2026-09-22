//
// Created by Dylan Temple on 2026-09-18.
//

#include "stm32_adc_input.hpp"

#include <cstdint>

namespace firmware {

Stm32AdcInput::Stm32AdcInput(ADC_HandleTypeDef& hadc1) : adc1_handle_(hadc1) {}

float Stm32AdcInput::ReadVoltage() {
    HAL_ADC_Start(&adc1_handle_);
    uint32_t adc_value = HAL_ADC_GetValue(&adc1_handle_);
    HAL_ADC_Stop(&adc1_handle_);
    return static_cast<float>(adc_value) / 4095.0f * 3.3f;
}

} // firmware