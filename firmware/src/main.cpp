#include <cstdio>

#include "app/audio_signal_processor.h"
#include "app/fuel_level_controller.h"
#include "app/si7021.hpp"
#include "stm32_i2c_bus.hpp"
#include "stm32f4xx_hal.h"
#include "uart_logger.hpp"

// Board wiring (Nucleo-F401RE, Arduino-Uno-compatible header):
//   PA5        LD2, the green user LED, toggled once per loop as a heartbeat.
//   PA2 / PA3  USART2 TX/RX, routed through the on-board ST-LINK to the host
//              PC as a USB virtual COM port (115200 8N1).
//   PB8 / PB9  I2C1 SCL/SDA (Arduino header D15/D14), wired to a Si7021
//              temperature & humidity breakout at its default address 0x40.

namespace {

I2C_HandleTypeDef hi2c1{};
UART_HandleTypeDef huart2{};
ADC_HandleTypeDef hadc1{};

void SystemClock_Config();
void GPIO_Init();
void USART2_Init();
void I2C1_Init();
void ADC1_Init();
[[noreturn]] void Error_Handler();

}  // namespace

int main() {
    HAL_Init();
    SystemClock_Config();
    GPIO_Init();
    USART2_Init();
    I2C1_Init();
    ADC1_Init();

    firmware::UartLogger logger(huart2);
    firmware::Stm32I2cBus i2c_bus(hi2c1);
    app::Si7021 sensor(i2c_bus);

    constexpr auto target_frequency = 261.63;
    constexpr auto num_samples = 4096;
    constexpr auto sample_rate = 44100.0;

    // build processor
    app::AudioProcessingConfig asp_config;
    asp_config.target_frequency = target_frequency;
    asp_config.num_samples = num_samples;
    asp_config.sample_rate = sample_rate;
    asp_config.minimum_magnitude = 50000.0;

    app::GoertzelAudioSignalProcessor processor(asp_config);

    // build controller
    constexpr auto controller_config = app::FuelLevelControllerConfig{
        .num_samples = num_samples,
        .sample_rate = sample_rate,
        .batch_duration_ms = 300,
    };
    auto controller = app::FuelLevelController<controller_config>{processor};

    logger.WriteLine("pellets-sensor firmware booted");

    while (true) {
        HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);

        const auto temperature = sensor.ReadTemperatureCelsius();
        const auto humidity = sensor.ReadHumidityPercent();

        auto heartbeat = controller.heartbeat();
        logger.WriteLine(heartbeat.data());

        // char line[64];
        // if (temperature.has_value() && humidity.has_value()) {
        //     std::snprintf(line, sizeof(line), "Temp: %.1f C, Humidity: %.1f %%",
        //                   static_cast<double>(*temperature), static_cast<double>(*humidity));
        // } else {
        //     std::snprintf(line, sizeof(line), "Si7021 read failed");
        // }
        // logger.WriteLine(line);

        HAL_Delay(1000);
    }
}

namespace {

// Configures SYSCLK = 84 MHz from the internal 16 MHz HSI oscillator via the
// main PLL (M=16, N=336, P=4 -> VCO=336 MHz, SYSCLK=84 MHz), matching
// STM32CubeMX's default "84 MHz from HSI" clock tree for this board. Using
// HSI (rather than the ST-LINK-supplied HSE) means the firmware boots
// identically on real hardware and under Renode, which does not model the
// external MCO clock feed.
void SystemClock_Config() {
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    RCC_OscInitTypeDef osc_init{};
    osc_init.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    osc_init.HSIState = RCC_HSI_ON;
    osc_init.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    osc_init.PLL.PLLState = RCC_PLL_ON;
    osc_init.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    osc_init.PLL.PLLM = 16;
    osc_init.PLL.PLLN = 336;
    osc_init.PLL.PLLP = RCC_PLLP_DIV4;
    osc_init.PLL.PLLQ = 7;
    if (HAL_RCC_OscConfig(&osc_init) != HAL_OK) {
        Error_Handler();
    }

    RCC_ClkInitTypeDef clk_init{};
    clk_init.ClockType =
        RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk_init.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk_init.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk_init.APB1CLKDivider = RCC_HCLK_DIV2;  // APB1 max 42 MHz
    clk_init.APB2CLKDivider = RCC_HCLK_DIV1;  // APB2 max 84 MHz
    if (HAL_RCC_ClockConfig(&clk_init, FLASH_LATENCY_2) != HAL_OK) {
        Error_Handler();
    }
}

void GPIO_Init() {
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitTypeDef gpio_init{};
    gpio_init.Pin = GPIO_PIN_5;  // LD2, the green user LED
    gpio_init.Mode = GPIO_MODE_OUTPUT_PP;
    gpio_init.Pull = GPIO_NOPULL;
    gpio_init.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &gpio_init);
}

void USART2_Init() {
    huart2.Instance = USART2;
    huart2.Init.BaudRate = 115200;
    huart2.Init.WordLength = UART_WORDLENGTH_8B;
    huart2.Init.StopBits = UART_STOPBITS_1;
    huart2.Init.Parity = UART_PARITY_NONE;
    huart2.Init.Mode = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart2) != HAL_OK) {
        Error_Handler();
    }
}

void I2C1_Init() {
    hi2c1.Instance = I2C1;
    hi2c1.Init.ClockSpeed = 100000;  // standard mode
    hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1 = 0;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2 = 0;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    if (HAL_I2C_Init(&hi2c1) != HAL_OK) {
        Error_Handler();
    }
}

void ADC1_Init() {
    hadc1.Instance = ADC1;
    hadc1.Init.Resolution = ADC_RESOLUTION_12B;
    hadc1.Init.ContinuousConvMode = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ScanConvMode = DISABLE;
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc1.Init.NbrOfConversion = 1;

    if (HAL_ADC_Init(&hadc1) != HAL_OK) {
        Error_Handler();
    }

    ADC_ChannelConfTypeDef channel_config{};
    channel_config.Channel = ADC_CHANNEL_0;  // PA0
    channel_config.Rank = 1;
    channel_config.SamplingTime = ADC_SAMPLETIME_15CYCLES;
    if (HAL_ADC_ConfigChannel(&hadc1, &channel_config) != HAL_OK) {
        Error_Handler();
    }
}

void Error_Handler() {
    __disable_irq();
    while (true) {
        // A blinking LED here would help on real hardware; kept minimal
        // since this is boilerplate for a specific peripheral's happy path.
    }
}

}  // namespace
