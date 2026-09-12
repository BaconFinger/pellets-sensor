//
// Created by Dylan Temple on 2026-09-12.
//

#pragma once
#include <array>

namespace app {

/// @warning this will copy values from the provided arrays into a new array, so if you are providing a complex
/// type that contains external references, ensure they outlive the returned array.
template<typename T, size_t A1, size_t A2>
inline std::array<T, A1 + A2> array_concat(const std::array<T, A1>& arr1, const std::array<T, A2>& arr2) {
    std::array<T, A1 + A2> result;
    std::copy(arr1.begin(), arr1.end(), result.begin());
    std::copy(arr2.begin(), arr2.end(), result.begin() + A1);
    return result;
}

/// Concatenates two arrays and compresses out default values.
///
/// @warning this will copy values from the provided arrays into a new array, so if you are providing a complex
/// type that contains external references, ensure they outlive the returned array.
template<typename T, size_t A1, size_t A2>
inline std::array<T, A1 + A2> array_concat_and_compress(const std::array<T, A1>& arr1, const std::array<T, A2>& arr2) {
    std::array<T, A1 + A2> result = {};
    auto current_element = 0;
    for (auto i = 0; i < arr1.size(); ++i) {
        T default_value{};
        if (arr1[i] == default_value) continue; // skip default values
        result[current_element] = arr1[i];
        current_element++;
    }

    for (auto i = 0; i < arr2.size(); ++i) {
        T default_value{};
        if (arr2[i] == default_value) continue; // skip default values
        result[current_element] = arr2[i];
        current_element++;
    }

    return result;
}

} // app