//
// Created by Dylan Temple on 2026-09-01.
//

#pragma once

#include <format>
#include <vector>

#include "goertzel.h"
#include "logger.h"

namespace app {

enum class AudioProcessingAlgorithm {
    Goertzel,
    FFT,
};

/// Config for audio signal processing.
///
/// @note If you change the target frequency, you may need to adjust the sample_rate and num_samples
/// as otherwise the frequency might smear across bins.
struct AudioProcessingConfig {
    double sample_rate     = 44100.0;
    int    num_samples       = 4096; // N
    double target_frequency    = 261.63;   // middle C (C4)
    double minimum_magnitude = 50000.0;
    Logger* logger = nullptr;
};

class AudioSignalProcessor {
public:
    virtual ~AudioSignalProcessor() = default;
    virtual void set_target_frequency(double target_frequency) = 0;
    virtual void set_sample_rate(double sample_rate) = 0;
    virtual void set_num_samples(int num_samples) = 0;
    virtual void set_minimum_magnitude(double minimum_magnitude) = 0;
    virtual bool target_found(const float* samples) = 0;
    virtual std::array<char, 64> heartbeat() = 0;

protected:
    virtual double process_samples(const float* samples, double frequency) const = 0;
};

class GoertzelAudioSignalProcessor : public AudioSignalProcessor {
public:
    GoertzelAudioSignalProcessor(const AudioProcessingConfig& config)
        : sample_rate_(config.sample_rate)
        , num_samples_(config.num_samples)
        , target_frequency_(config.target_frequency)
        , minimum_magnitude_(config.minimum_magnitude)
        , logger_(config.logger) // TODO: Refactor out into fluent method with_logging()
    {
        set_target_frequency(target_frequency_);
    };

    void set_target_frequency(const double target_frequency) override {
        target_frequency_ = target_frequency;
        compute_neighbor_frequencies(target_frequency);
        compute_harmonic_frequencies();
    }

    void set_sample_rate(const double sample_rate) override { sample_rate_ = sample_rate; }
    void set_num_samples(const int num_samples) override { num_samples_ = num_samples; }
    void set_minimum_magnitude(const double minimum_magnitude) override { minimum_magnitude_ = minimum_magnitude; }

    bool target_found(const float* samples) override {
        auto target_magnitude = process_samples(samples, target_frequency_);

        // Early exit if the target isn't found in the samples.
        if (target_magnitude < minimum_magnitude_) {
            log("Target magnitude {} is below minimum magnitude {}", target_magnitude, minimum_magnitude_);
            return false;
        }

        // neighbors
        std::array<double, N> neighbor_magnitudes = {};
        for (auto i = 0; i < neighbor_frequencies_.size(); i++) {
            const auto val = process_samples(samples, neighbor_frequencies_[i]);
            neighbor_magnitudes[i] = val < minimum_magnitude_ ? 0.0 : val;
        }

        // harmonics
        std::array<double, N> harmonic_magnitudes = {};
        for (auto i = 0; i < harmonic_frequencies_.size(); i++) {
            const auto val = process_samples(samples, harmonic_frequencies_[i]);
            harmonic_magnitudes[i] = val < minimum_magnitude_ ? 0.0 : val;
        }

        // Use the neighbor magnitudes to ensure that we're dealing with an actual tone, not
        // just some random noise that happens to overlap in the target frequency.
        if (is_neighbor_smeared(target_magnitude, neighbor_magnitudes)) return false;

        // Use the harmonic magnitudes to ensure that we're not dealing with a note being played
        // from some sort of instrument or voice. Probably overkill, but can't hurt.
        if (is_harmonic_smeared(target_magnitude, harmonic_magnitudes)) return false;

        return true;
    }

    std::array<char, 64> heartbeat() override {
        const std::array<char, 64> arr = {"from GoertzelAudioSignalProcessor. "};
        return arr;
    }

protected:
    double process_samples(const float* samples, double frequency) const override {
        return goertzel::goertzel(samples, num_samples_, frequency, sample_rate_);
    }

private:
    /// This cannot be easily made into a template parameter because of computing neighbor/harmonic frequencies
    static constexpr size_t N = 4;

    double sample_rate_;
    int num_samples_;
    double minimum_magnitude_;
    const Logger* logger_ = nullptr;

    double target_frequency_;
    std::array<double, N> neighbor_frequencies_ = {};
    std::array<double, N> harmonic_frequencies_ = {};

    void compute_neighbor_frequencies(const double starting_frequency) {
        constexpr double difference_percent = 0.06; // about a semitone, doesn't need to be exact.

        const auto higher_1 = starting_frequency * (1 + difference_percent);
        const auto higher_2 = higher_1 * (1 + difference_percent);
        const auto lower_1 = starting_frequency * (1 - difference_percent);
        const auto lower_2 = lower_1 * (1 - difference_percent);

        neighbor_frequencies_[0] = higher_1;
        neighbor_frequencies_[1] = higher_2;
        neighbor_frequencies_[2] = lower_1;
        neighbor_frequencies_[3] = lower_2;
    }

    void compute_harmonic_frequencies() {
        harmonic_frequencies_[0] = target_frequency_ * 2;
        harmonic_frequencies_[1] = target_frequency_ * 3;
        harmonic_frequencies_[2] = target_frequency_ * 4;
        harmonic_frequencies_[3] = target_frequency_ * 5;
    }

    template <typename... Args>
    void log(std::format_string<Args...> fmt, Args&&... args) const {
        if (logger_ == nullptr) return;

        char buf[64]; // Reminder: the last char will be '\0', so this is only 63 characters.
        auto res = std::format_to_n(buf, sizeof(buf) - 1, fmt, std::forward<Args>(args)...);
        *res.out = '\0';
        logger_->WriteLine(buf);
    }

    // Put in a separate function because this calculation is going to require a lot of fine-tuning.
    bool is_neighbor_smeared(const double target_magnitude, const std::array<double, N>& neighbor_magnitudes) const {
        // The smear factor is the ratio of the target magnitude to any neighbor magnitude.
        // The higher the ratio, the more "pure" the sound is in the target bin.
        // The lower, then the more smeared. Sub-zero values mean the sound is stronger in a neighbor.
        const double SMEAR_FACTOR = 1.5; // TODO: Put in config? Or hardcode with preprocessor
        double total_ratio = 0.0;
        for (auto i = 0; i < neighbor_magnitudes.size(); i++) {
            // Reminder that any magnitudes that didn't reach the threshold will be 0
            total_ratio += neighbor_magnitudes[i] / target_magnitude;
        }

        log("total neighbor ratio of {}", total_ratio);

        // If the target is by far the strongest, then the ratios will be small and therefore
        // not add up to a significant value.
        // If it's smeared, though, then the ratios will be closer to or greater than 1, and be
        // pretty significant.
        return total_ratio > SMEAR_FACTOR;
    }

    // Put in a separate function because this calculation is going to require a lot of fine-tuning.
    // TODO: Combine with is_neighbor_smeared to a single function?
    bool is_harmonic_smeared(const double target_magnitude, const std::array<double, N>& harmonic_magnitudes) const {
        // The smear factor is the ratio of the target magnitude to any harmonic magnitude.
        // The higher the ratio, the more "pure" the sound is in the target bin.
        // The lower, then the more smeared. Sub-zero values mean the sound is stronger in a harmonic.
        const double SMEAR_FACTOR = 1.5; // TODO: Put in config? Or hardcode with preprocessor
        double total_ratio = 0.0;
        for (auto i = 0; i < harmonic_magnitudes.size(); i++) {
            // Reminder that any magnitudes that didn't reach the threshold will be 0
            total_ratio += harmonic_magnitudes[i] / target_magnitude;
        }

        log("total harmonic ratio of {}", total_ratio);

        // If the target is by far the strongest, then the ratios will be small and therefore
        // not add up to a significant value.
        // If it's smeared, though, then the ratios will be closer to or greater than 1, and be
        // pretty significant.
        return total_ratio > SMEAR_FACTOR;
    }
};

} // app
