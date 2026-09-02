#include "stm32f4xx_hal.h"

extern "C" {

void NMI_Handler(void) {
    while (true) {
    }
}

void HardFault_Handler(void) {
    while (true) {
    }
}

void MemManage_Handler(void) {
    while (true) {
    }
}

void BusFault_Handler(void) {
    while (true) {
    }
}

void UsageFault_Handler(void) {
    while (true) {
    }
}

void SVC_Handler(void) {}

void DebugMon_Handler(void) {}

void PendSV_Handler(void) {}

void SysTick_Handler(void) {
    HAL_IncTick();
}

}  // extern "C"
