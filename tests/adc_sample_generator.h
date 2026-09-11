//
// Created by Dylan Temple on 2026-09-01.
//

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>
#include <vector>

#include "app/audio_signal_processor.h"
#include "app/goertzel.h"

/*
 * This is all AI generated, and will be replaced by actual test fixtures in the future.
 */
// TODO: Replace with actual test fixtures

struct HarmonicComponent {
    double multiple;    // e.g. 2.0 = second harmonic
    double relative_amp; // amplitude relative to the fundamental (0..1)
};

struct ADCSampleConfig {
    double sample_rate_hz     = 44100.0;
    int    num_samples       = 4096;
    double fundamental_hz    = 261.63;   // middle C (C4)
    double amplitude        = 0.3;      // fraction of ADC full-scale swing
    int    adc_bits          = 12;       // typical MCU SAR ADC resolution
    bool   signed_output     = true;     // true: centered int32_t; false: raw unsigned ADC codes
    double dc_offset_fraction = 0.0;      // bias-network imperfection, fraction of full scale
    double noise_std_dev      = 0.01;     // thermal/self-noise floor, fraction of full scale
    double num_freq_hz        = 60.0;     // mains hum pickup (50 in most of the world)
    double hum_amplitude     = 0.0;      // 0 disables
    double attack_ms         = 5.0;      // onset ramp — real notes don't start instantly
    double release_ms        = 5.0;      // offset ramp
    double clock_jitter_ppm   = 0.0;      // sample-clock jitter, 0 disables
    std::vector<HarmonicComponent> harmonics; // overtone content
    uint64_t random_seed     = 12345;    // fixed seed => reproducible test vectors
};

// Emulates the output of an N-bit SAR ADC sampling a mic front-end biased at
// mid-supply. Produces either raw unsigned ADC codes [0, 2^bits - 1] (what
// you'd actually read off a peripheral register) or DC-centered signed values.
inline std::vector<int32_t> generate_adc_samples(const ADCSampleConfig& cfg) {
    std::vector<int32_t> out(cfg.num_samples);

    const int32_t full_scale          = (1 << cfg.adc_bits) - 1;
    const double  full_scale_amplitude = full_scale / 2.0;
    const int32_t midpoint           = full_scale / 2;

    std::mt19937_64 rng(cfg.random_seed);
    std::normal_distribution<double> noise_dist(0.0, cfg.noise_std_dev * full_scale_amplitude);
    std::normal_distribution<double> jitter_dist(0.0, 1.0);

    const double dt             = 1.0 / cfg.sample_rate_hz;
    const double attack_samples  = cfg.attack_ms  * 0.001 * cfg.sample_rate_hz;
    const double release_samples = cfg.release_ms * 0.001 * cfg.sample_rate_hz;

    double t = 0.0;
    for (int n = 0; n < cfg.num_samples; n++) {
        // clock jitter perturbs *when* the ADC actually latched this sample
        double sample_time = t;
        if (cfg.clock_jitter_ppm > 0.0)
            sample_time += jitter_dist(rng) * cfg.clock_jitter_ppm * 1e-6 * dt;

        // linear attack/release envelope — a struck or voiced note, not an
        // infinite steady-state tone
        double env = 1.0;
        if (attack_samples > 0 && n < attack_samples)
            env = n / attack_samples;
        else if (release_samples > 0 && n > cfg.num_samples - release_samples)
            env = std::max(0.0, (cfg.num_samples - n) / release_samples);

        // fundamental + harmonics (real instruments/voice aren't pure tones)
        double signal = std::sin(2.0 * M_PI * cfg.fundamental_hz * sample_time);
        for (const auto& h : cfg.harmonics)
            signal += h.relative_amp * std::sin(2.0 * M_PI * cfg.fundamental_hz * h.multiple * sample_time);
        signal *= env * cfg.amplitude * full_scale_amplitude;

        // mains hum coupling into an unshielded analog front-end
        if (cfg.hum_amplitude > 0.0)
            signal += cfg.hum_amplitude * full_scale_amplitude * std::sin(2.0 * M_PI * cfg.num_freq_hz * sample_time);

        signal += noise_dist(rng);                          // thermal/self-noise
        signal += cfg.dc_offset_fraction * full_scale_amplitude; // bias imperfection

        // quantize to integer ADC codes and clip at rails (saturation)
        double raw = std::round(midpoint + signal);
        raw = std::clamp(raw, 0.0, static_cast<double>(full_scale));

        out[n] = cfg.signed_output ? static_cast<int32_t>(raw) - midpoint
                                   : static_cast<int32_t>(raw);
        t += dt;
    }

    return out;
}

// Convert raw ADC codes to normalized float for feeding the Goertzel routine.
inline std::vector<float> to_normalized_float(const std::vector<int32_t>& raw, int adcBits, bool wasSigned) {
    const double full_scale_amplitude = ((1 << adcBits) - 1) / 2.0;
    std::vector<float> out(raw.size());
    for (size_t i = 0; i < raw.size(); i++) {
        double centered = wasSigned ? raw[i] : raw[i] - full_scale_amplitude;
        out[i] = static_cast<float>(centered / full_scale_amplitude);
    }
    return out;
}

inline std::vector<float> to_raw_float(const std::vector<int32_t>& raw) {
    std::vector<float> out(raw.size());
    for (size_t i = 0; i < raw.size(); i++)
        out[i] = static_cast<float>(raw[i]);
    return out;
}

template <size_t N>
inline std::array<float, N> to_array(const std::vector<float>& in) {
    std::array<float, N> out = {};
    for (size_t i = 0; i < N; i++) {
        if (i >= in.size()) {
            out[i] = 0.0f;
            continue;
        }
        out[i] = in[i];
    }
    return out;
}

class TestLogger : public app::Logger {
public:
    void WriteLine(const char* text) const override {
        std::cout << text << std::endl;
    }
};