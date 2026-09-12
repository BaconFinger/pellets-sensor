//
// Created by Dylan Temple on 2026-09-02.
//

#include <gtest/gtest.h>

#include <chrono>
#include <thread>
#include <expected>

#include "adc_sample_generator.h"
#include "app/fuel_level_controller.h"

// TODO: Test for dangling pointers and the like.

namespace {

app::GoertzelAudioSignalProcessor default_processor(double target) {
    app::AudioProcessingConfig asp_config;
    asp_config.target_frequency = target;
    asp_config.num_samples = 4096;
    asp_config.sample_rate = 44100.0;
    asp_config.minimum_magnitude = 50000.0;

    app::GoertzelAudioSignalProcessor processor(asp_config);

    return processor;
}

std::vector<float> generate_samples(const ADCSampleConfig* cfg) {
    auto positive = generate_adc_samples(*cfg);
    auto positive_f = to_raw_float(positive);
    return positive_f;
}

float random_target_frequency(uint64_t seed) {
    std::mt19937 rng(seed);
    auto freq = std::uniform_real_distribution<float>(80.0, 1000.0)(rng);
    return freq;
}

float random_target_frequency(uint64_t seed, float original_target) {
    std::mt19937 rng(seed);
    auto freq = std::uniform_real_distribution<float>(80.0, 1000.0)(rng);

    // Don't return anything too close to the target frequency.
    if (freq >= original_target && freq <= (original_target + 1.1)) return random_target_frequency(seed, original_target);
    return freq;
}

} // namespace

/// If all the processed samples are the target frequency, then there is no fuel.
TEST(FuelLevelControllerTest, HappyPath_AllMatchingFrequency) {
    // Arrange
    constexpr auto num_samples = 4096;
    auto target_frequency = 261.63;

    // base sample generation config
    constexpr ADCSampleConfig base_cfg {.num_samples = num_samples};
    auto other_cfg = base_cfg;
    other_cfg.fundamental_hz = random_target_frequency(other_cfg.random_seed, target_frequency);

    // create the controller
    constexpr auto controller_config = app::FuelLevelControllerConfig{
        .num_samples = num_samples,
        .sample_rate = base_cfg.sample_rate_hz,
        .batch_duration_ms = 300,
    };
    auto processor = default_processor(target_frequency);
    auto controller = app::FuelLevelController<controller_config>{processor};
    auto target_samples = generate_samples(&base_cfg);
    auto other_samples = generate_samples(&other_cfg);

    // Act
    for (auto i = 0; i < controller.TOTAL_BATCHES; ++i) {
        controller.update(1, &target_samples[0]);
    }
    auto results = controller.no_fuel();

    // Assert
    ASSERT_TRUE(results) << "controller should have detected no fuel";
}

/// If none of the processed samples are the target frequency, then there is fuel.
TEST(FuelLevelControllerTest, HappyPath_NoMatchingFrequencies) {
    // Arrange
    constexpr auto num_samples = 4096;
    auto target_frequency = 261.63;

    // base sample generation config
    constexpr ADCSampleConfig base_cfg {.num_samples = num_samples};
    auto other_cfg = base_cfg;
    other_cfg.fundamental_hz = random_target_frequency(other_cfg.random_seed, target_frequency);

    // create the controller
    constexpr auto controller_config = app::FuelLevelControllerConfig{
        .num_samples = num_samples,
        .sample_rate = base_cfg.sample_rate_hz,
        .batch_duration_ms = 300,
    };
    auto processor = default_processor(target_frequency);
    auto controller = app::FuelLevelController<controller_config>{processor};
    auto other_samples = generate_samples(&other_cfg);

    // Act
    for (auto i = 0; i < controller.TOTAL_BATCHES; ++i) {
        controller.update(1, &other_samples[0]);
    }
    auto results = controller.no_fuel();

    // Assert
    ASSERT_TRUE(results) << "controller should have detected fuel";
}

/// If GTE half of the samples are the target frequency, then there is no fuel.
TEST(FuelLevelControllerTest, HappyPath_AlternatingFrequencies) {
    // Arrange
    constexpr auto num_samples = 4096;
    auto target_frequency = 261.63;

    // base sample generation config
    constexpr ADCSampleConfig base_cfg {.num_samples = num_samples};
    auto other_cfg = base_cfg;
    other_cfg.fundamental_hz = random_target_frequency(other_cfg.random_seed, target_frequency);

    // create the controller
    constexpr auto controller_config = app::FuelLevelControllerConfig{
        .num_samples = num_samples,
        .sample_rate = base_cfg.sample_rate_hz,
        .batch_duration_ms = 300,
    };
    auto processor = default_processor(target_frequency);
    auto controller = app::FuelLevelController<controller_config>{processor};
    auto target_samples = generate_samples(&base_cfg);
    auto other_samples = generate_samples(&other_cfg);

    // Act
    for (auto i = 0; i < controller.TOTAL_BATCHES; ++i) {
        if (i % 2 == 0) {
            controller.update(1, &target_samples[0]);
        } else {
            controller.update(1, &other_samples[0]);
        }
    }
    auto results = controller.no_fuel();

    // Assert
    ASSERT_TRUE(results) << "controller should have detected no fuel";
}

/// If LT half of the samples are the target frequency, then there is fuel.
TEST(FuelLevelControllerTest, HappyPath_FewMatchingFrequencies) {
    // Arrange
    constexpr auto num_samples = 4096;
    auto target_frequency = 261.63;

    // base sample generation config
    constexpr ADCSampleConfig base_cfg {.num_samples = num_samples};
    auto other_cfg = base_cfg;
    other_cfg.fundamental_hz = random_target_frequency(other_cfg.random_seed, target_frequency);

    // create the controller
    constexpr auto controller_config = app::FuelLevelControllerConfig{
        .num_samples = num_samples,
        .sample_rate = base_cfg.sample_rate_hz,
        .batch_duration_ms = 300,
    };
    auto processor = default_processor(target_frequency);
    auto controller = app::FuelLevelController<controller_config>{processor};
    auto target_samples = generate_samples(&base_cfg);
    auto other_samples = generate_samples(&other_cfg);

    // Act
    for (auto i = 0; i < controller.TOTAL_BATCHES; ++i) {
        if (i % 5 == 0) {
            controller.update(1, &target_samples[0]);
        } else {
            controller.update(1, &other_samples[0]);
        }
    }
    auto results = controller.no_fuel();

    // Assert
    ASSERT_FALSE(results) << "controller should have detected fuel";
}

/// Unprocessed batches shouldn't influence the result.
///
/// Explanation:
///  There should be a lot of batches in the processor; it's a few thousand under normal parameters.
///  Batch results are stored in an array as std::optional<bool> as otherwise batches that haven't
///  been processed yet would be set to false and influence the result.
TEST(FuelLevelControllerTest, UnprocessedBatchesArentIncluded) {
    // Arrange
    constexpr auto num_samples = 4096;
    auto target_frequency = 261.63;

    // base sample generation config
    constexpr ADCSampleConfig base_cfg {.num_samples = num_samples};
    auto other_cfg = base_cfg;
    other_cfg.fundamental_hz = random_target_frequency(other_cfg.random_seed, target_frequency);

    // create the controller
    constexpr auto controller_config = app::FuelLevelControllerConfig{
        .num_samples = num_samples,
        .sample_rate = base_cfg.sample_rate_hz,
        .batch_duration_ms = 300,
    };
    auto processor = default_processor(target_frequency);
    auto controller = app::FuelLevelController<controller_config>{processor};
    auto target_samples = generate_samples(&base_cfg);
    auto other_samples = generate_samples(&other_cfg);

    // Act
    controller.update(1, &target_samples[0]);
    controller.update(1, &target_samples[0]);
    controller.update(1, &target_samples[0]);
    controller.update(1, &other_samples[0]);
    controller.update(1, &other_samples[0]);
    auto results = controller.no_fuel();

    // Assert
    ASSERT_TRUE(controller.TOTAL_BATCHES > 10) << "controller config must allow for more than 10 batches";
    ASSERT_TRUE(results) << "controller should have detected no fuel";
}

/// The controller should store the tick interval since the last update call.
/// This information is used, for example, for display or debugging purposes.
TEST(FuelLevelControllerTest, BatchIntervals_HappyPath) {
    // Arrange
    constexpr auto num_samples = 4096;
    auto target_frequency = 261.63;

    // base sample generation config
    constexpr ADCSampleConfig base_cfg {.num_samples = num_samples};
    auto other_cfg = base_cfg;
    other_cfg.fundamental_hz = random_target_frequency(other_cfg.random_seed, target_frequency);

    // create the controller
    constexpr auto controller_config = app::FuelLevelControllerConfig{
        .num_samples = num_samples,
        .sample_rate = base_cfg.sample_rate_hz,
        .batch_duration_ms = 300,
    };
    auto processor = default_processor(target_frequency);
    auto controller = app::FuelLevelController<controller_config>{processor};
    auto target_samples = generate_samples(&base_cfg);
    auto other_samples = generate_samples(&other_cfg);

    // Act
    for (auto i = 0; i < controller.TOTAL_BATCHES; ++i) {
        controller.update(i, &target_samples[0]);
    }

    // Assert
    constexpr auto last_batch = controller.TOTAL_BATCHES - 1;
    ASSERT_EQ(1, std::get<1>(controller.get_batch(1)));
    ASSERT_EQ(36, std::get<1>(controller.get_batch(36)));
    ASSERT_EQ(last_batch, std::get<1>(controller.get_batch(last_batch)));
}

/// Asking for the batch should return std::nullopt if the batch is uninitialized.
TEST(FuelLevelControllerTest, GetBatch_Uninitialized) {
    // Arrange
    constexpr auto num_samples = 4096;
    auto target_frequency = 261.63;

    // base sample generation config
    constexpr ADCSampleConfig base_cfg {.num_samples = num_samples};
    auto other_cfg = base_cfg;
    other_cfg.fundamental_hz = random_target_frequency(other_cfg.random_seed, target_frequency);

    // create the controller
    constexpr auto controller_config = app::FuelLevelControllerConfig{
        .num_samples = num_samples,
        .sample_rate = base_cfg.sample_rate_hz,
        .batch_duration_ms = 300,
    };
    auto processor = default_processor(target_frequency);
    auto controller = app::FuelLevelController<controller_config>{processor};
    auto target_samples = generate_samples(&base_cfg);
    auto other_samples = generate_samples(&other_cfg);

    // Act
    constexpr auto last_batch = controller.TOTAL_BATCHES - 1;
    for (auto i = 0; i < 5; ++i) {
        controller.update(i, &target_samples[0]);
    }
    auto first = controller.get_batch(0);
    auto last = controller.get_batch(last_batch);

    // Assert
    ASSERT_EQ(true, std::get<0>(first));
    ASSERT_EQ(0, std::get<1>(first));

    ASSERT_EQ(std::nullopt, std::get<0>(last));
    ASSERT_EQ(std::nullopt, std::get<1>(last));
}

/// Asking for an index that is out of bounds should return std::nullopt.
TEST(FuelLevelControllerTest, GetBatch_BoundsChecked) {
    // Arrange
    constexpr auto num_samples = 4096;
    auto target_frequency = 261.63;

    // base sample generation config
    constexpr ADCSampleConfig base_cfg {.num_samples = num_samples};
    auto other_cfg = base_cfg;
    other_cfg.fundamental_hz = random_target_frequency(other_cfg.random_seed, target_frequency);

    // create the controller
    constexpr auto controller_config = app::FuelLevelControllerConfig{
        .num_samples = num_samples,
        .sample_rate = base_cfg.sample_rate_hz,
        .batch_duration_ms = 300,
    };
    auto processor = default_processor(target_frequency);
    auto controller = app::FuelLevelController<controller_config>{processor};
    auto target_samples = generate_samples(&base_cfg);
    auto other_samples = generate_samples(&other_cfg);

    // Act
    for (auto i = 0; i < 5; ++i) {
        controller.update(i, &target_samples[0]);
    }
    auto oob = controller.get_batch(controller.TOTAL_BATCHES + 1);

    // Assert
    ASSERT_EQ(std::nullopt, std::get<0>(oob));
    ASSERT_EQ(std::nullopt, std::get<1>(oob));
}

/// There should be a heartbeat method on the controller which can be used for debugging purposes.
TEST(FuelLevelControllerTest, Heartbeat) {
    // Arrange
    constexpr auto num_samples = 4096;
    auto target_frequency = 261.63;

    // base sample generation config
    constexpr ADCSampleConfig base_cfg {.num_samples = num_samples};
    auto other_cfg = base_cfg;
    other_cfg.fundamental_hz = random_target_frequency(other_cfg.random_seed, target_frequency);

    // create the controller
    constexpr auto controller_config = app::FuelLevelControllerConfig{
        .num_samples = num_samples,
        .sample_rate = base_cfg.sample_rate_hz,
        .batch_duration_ms = 300,
    };
    auto processor = default_processor(target_frequency);
    auto controller = app::FuelLevelController<controller_config>{processor};

    // Act
    auto results = controller.heartbeat();

    // Assert
    std::string_view first = "from FuelLevelController";
    std::string_view second = "from GoertzelAudioSignalProcessor";
    auto first_search = std::ranges::search(results, first).begin();
    auto second_search = std::ranges::search(results, second).begin();
    ASSERT_TRUE(first_search != results.end());
    ASSERT_TRUE(second_search != results.end());
}

