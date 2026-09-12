//
// Created by Dylan Temple on 2026-09-01.
//

#pragma once

#include <cmath>

// TODO: is it okay that I had to define this manually to build the firmware?
#ifndef M_PI
#define M_PI 3.14159265358979323846264338327950288
#endif


namespace goertzel {

/// Computes the magnitude of the Goertzel filter at a given frequency.
inline double goertzel(const float* samples, int N, double targetFreq, double sampleRate) {
    double k = 0.5 + (N * targetFreq / sampleRate);
    double omega = (2.0 * M_PI * k) / N;
    double coeff = 2.0 * std::cos(omega);
    double s0 = 0, s1 = 0, s2 = 0;
    for (int n = 0; n < N; n++) {
        s0 = samples[n] + coeff * s1 - s2;
        s2 = s1;
        s1 = s0;
    }
    double real = s1 - s2 * std::cos(omega);
    double imag = s2 * std::sin(omega);
    return std::sqrt(real*real + imag*imag); // magnitude at targetFreq
}

} // namespace goertzel
