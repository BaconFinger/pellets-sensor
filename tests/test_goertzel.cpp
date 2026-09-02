//
// Created by Dylan Temple on 2026-09-01.
//

#include <gtest/gtest.h>

#include <algorithm>
#include <random>
#include <vector>

#include "app/audio_signal_processor.h"
#include "adc_sample_generator.h"

TEST(GoertzelTest, FrequencyMatch) {
    // Arrange
    // generate test samples
    ADCSampleConfig cfg;
    auto positive = generate_adc_samples(cfg);
    auto positive_f = to_raw_float(positive);
    auto positive_array = &positive_f[0]; // this is the raw array the vector is using
    auto target = 261.63;

    // create the processor
    TestLogger logger{};
    app::AudioProcessingConfig asp_config;
    asp_config.target_frequency = target;
    asp_config.num_samples = 4096;
    asp_config.sample_rate = 44100.0;
    asp_config.minimum_magnitude = 50000.0;
    asp_config.logger = &logger;

    app::GoertzelAudioSignalProcessor processor(asp_config);

    // Act
    auto output = processor.target_found(positive_array);

    ASSERT_TRUE(output);
}

TEST(GoertzelTest, FrequencyMatchHarmonics) {
    // Arrange
    // generate test samples
    ADCSampleConfig cfg;
    cfg.harmonics = {{2.0, 0.5}, {3.0, 0.25}, {4.0, 0.1}};
    auto positive = generate_adc_samples(cfg);
    auto positive_f = to_raw_float(positive);
    auto positive_array = &positive_f[0]; // this is the raw array the vector is using
    auto target = 261.63;

    // create the processor
    TestLogger logger{};
    app::AudioProcessingConfig asp_config;
    asp_config.target_frequency = target;
    asp_config.num_samples = 4096;
    asp_config.sample_rate = 44100.0;
    asp_config.minimum_magnitude = 50000.0;
    asp_config.logger = &logger;

    app::GoertzelAudioSignalProcessor processor(asp_config);

    // Act
    auto output = processor.target_found(positive_array);

    ASSERT_TRUE(output);
}

TEST(GoertzelTest, OtherFrequencyHarmonics) {
    // Arrange
    // generate test samples
    ADCSampleConfig cfg;
    cfg.harmonics = {{2.0, 0.5}, {3.0, 0.25}, {4.0, 0.1}};
    auto positive = generate_adc_samples(cfg);
    auto positive_f = to_raw_float(positive);
    auto positive_array = &positive_f[0]; // this is the raw array the vector is using
    auto target = 440.00;

    // create the processor
    TestLogger logger{};
    app::AudioProcessingConfig asp_config;
    asp_config.target_frequency = target;
    asp_config.num_samples = 4096;
    asp_config.sample_rate = 44100.0;
    asp_config.minimum_magnitude = 50000.0;
    asp_config.logger = &logger;

    app::GoertzelAudioSignalProcessor processor(asp_config);

    // Act
    auto output = processor.target_found(positive_array);

    // Assert
    ASSERT_FALSE(output);
}