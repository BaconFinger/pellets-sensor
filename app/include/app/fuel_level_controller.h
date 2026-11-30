//
// Created by Dylan Temple on 2026-09-02.
//

#pragma once
#include "array_helper.h"
#include "audio_signal_processor.h"

namespace app {

#ifndef BATCH_DURATION_MS
#define BATCH_DURATION_MS 300
#endif

struct FuelLevelControllerConfig {
    int32_t num_samples = 4096;
    double sample_rate = 44100;
    int32_t batch_duration_ms = BATCH_DURATION_MS;
};

template<FuelLevelControllerConfig Cfg = FuelLevelControllerConfig{}>
class FuelLevelController {
public:
    static constexpr uint32_t TOTAL_BATCHES = Cfg.batch_duration_ms / (Cfg.num_samples / Cfg.sample_rate);

    /// @param processor Must outlive the FuelLevelController (lifetime GTE FuelLevelController).
    FuelLevelController(AudioSignalProcessor& processor) : processor_(processor) {}

    FuelLevelController& with_logging(const Logger* logger) {
        logger_ = logger;
        return *this;
    }

    void update(uint32_t tick_ms, const float* sample) {
        const auto result = processor_.target_found(sample);
        batch_results_[current_batch_] = result;
        batch_intervals_[current_batch_] = tick_ms;

        if (current_batch_ == (TOTAL_BATCHES - 1)) {
            // Reset the current batch if we're at the end.
            current_batch_ = 0;
        } else {
            // Otherwise increment the batch
            current_batch_++;
        }
    }

    bool no_fuel() const {
        auto actual_batches = 0; // i.e. batches that are not std::nullopt
        auto total_matching = 0;
        for (auto i = 0; i < batch_results_.size(); ++i) {
            if (!batch_results_[i].has_value()) continue;
            actual_batches++;

            // I don't like auto-converting bool to int as it looks unclear
            total_matching += batch_results_[i].value() ? 1 : 0;
        }

        // It's okay to not do complex handling of odd numbers here;
        // I'd rather round a .5 down to be on the safe side anyway.
        return total_matching >= (actual_batches / 2);
    }

    /// Returns the result of the batch at the given index.
    /// Returns std::nullopt if that batch hasn't been processed yet,
    /// or if the index is out of bounds.
    std::tuple<std::optional<bool>, std::optional<uint32_t>> get_batch(size_t index) const {
        // Bounds check
        if (index >= batch_results_.size() || index >= batch_intervals_.size()) return {std::nullopt, std::nullopt};

        return {batch_results_[index], batch_intervals_[index]};
    }

    /// Returns the index of the current batch.
    /// Note that the batches wrap, so it is best practice to keep track when this happens.
    /// Once current_batch reaches (this.TOTAL_BATCHES - 1), it will wrap back to 0.
    size_t current_batch() const {
        return current_batch_;
    }

    std::array<char, 128> heartbeat() const {
        constexpr std::array<char, 64> message = {"from FuelLevelController. "};
        const auto inner = processor_.heartbeat();

        return array_concat_and_compress(message, inner);
    }

private:
    AudioSignalProcessor& processor_;
    uint32_t starting_tick_ms_ = 0;
    uint32_t elapsed_time_ms_ = 0;
    uint32_t last_update_ms_ = 0;
    size_t current_batch_ = 0;
    std::array<std::optional<bool>, TOTAL_BATCHES> batch_results_ = {};
    std::array<std::optional<uint32_t>, TOTAL_BATCHES> batch_intervals_ = {};

    const Logger* logger_ = nullptr;

    template <typename... Args>
    void log(std::format_string<Args...> fmt, Args&&... args) const {
        if (logger_ == nullptr) return;

        char buf[64]; // Reminder: the last char will be '\0', so this is only 63 characters.
        auto res = std::format_to_n(buf, sizeof(buf) - 1, fmt, std::forward<Args>(args)...);
        *res.out = '\0';
        logger_->WriteLine(buf);
    }
};

} // namespace app