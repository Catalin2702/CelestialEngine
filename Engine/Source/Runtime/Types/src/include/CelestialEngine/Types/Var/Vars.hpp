//
// Module: CelestialEngine/Engine/Source/Runtime/Types/Var
// File: Vars.hpp
// Created by: Catalin Chirosca
// Created: 2026-08-29
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_TYPES_VAR_VARS_HPP
#define CE_TYPES_VAR_VARS_HPP

// Integer and floating point aliases, their literals and the float comparisons. Deliberately free of glm: the math
// types live in CelestialEngine/Types/Math/Glm.hpp, so a file that only wants u8 does not parse glm

#include <algorithm>
#include <concepts>
#include <cstdint>
#include <type_traits>

/**
 * @def BIT(x)
 * @brief Creates a bit mask by shifting 1 left by x positions
 * @param x The bit position (0-based)
 * @details BIT(0) = 1, BIT(1) = 2, BIT(2) = 4. Used for flag enums (event categories, graphics/window APIs, texture
 *			usages). A macro rather than a constexpr function because it appears in enumerator initialisers of every
 *			underlying type, where it takes the type of the expression it sits in. It lives with the integer aliases it
 *			is used next to; it used to be Define/Types.hpp, a name easily mistaken for this module
 */
#define BIT(x) (1 << (x))

using u8 = uint8_t;
using i8 = int8_t;

using u16 = uint16_t;
using i16 = int16_t;

using u32 = uint32_t;
using i32 = int32_t;

using u64 = uint64_t;
using i64 = int64_t;

using byte = unsigned char;

using f32 = float;
using f64 = double;
using f128 = long double;

/**
 * @brief The literal as an unsigned 32-bit integer: 4_u32
 * @param x The literal
 * @return auto The value, as u32
 */
constexpr auto operator ""_u32 (const u64 x) { return static_cast<u32>(x); }

/**
 * @brief The literal as a signed 32-bit integer: 4_i32
 * @param x The literal
 * @return auto The value, as i32
 */
constexpr auto operator ""_i32 (const u64 x) { return static_cast<i32>(x); }

/**
 * @brief The literal as an unsigned 64-bit integer: 4_u64
 * @param x The literal
 * @return auto The value, as u64
 */
constexpr auto operator ""_u64 (const u64 x) { return static_cast<u64>(x); }

/**
 * @brief The literal as a signed 64-bit integer: 4_i64
 * @param x The literal
 * @return auto The value, as i64
 */
constexpr auto operator ""_i64 (const u64 x) { return static_cast<i64>(x); }

/**
 * @brief The literal as a byte: 4_b
 * @param x The literal
 * @return auto The value, as b
 */
constexpr auto operator ""_b (const u64 x) { return static_cast<byte>(x); }

/**
 * @brief The literal as a 32-bit float: 4_f32
 * @param x The literal
 * @return auto The value, as f32
 */
constexpr auto operator ""_f32 (const f128 x) { return static_cast<f32>(x); }

/**
 * @brief The literal as a 64-bit float: 4_f64
 * @param x The literal
 * @return auto The value, as f64
 */
constexpr auto operator ""_f64 (const f128 x) { return static_cast<f64>(x); }

/**
 * @brief The literal as a long double: 4_f128
 * @param x The literal
 * @return auto The value, as f128
 */
constexpr auto operator ""_f128 (const f128 x) { return static_cast<f128>(x); }

/**
 * @brief Default tolerance for the float comparisons below, per floating point type
 * @details Sized for values around 1 (unit vectors, quaternions, dot products). It is deliberately not
 *			std::numeric_limits<T>::epsilon(): that is only the gap after 1.0, far smaller than the error real math
 *			accumulates, so a result that should be 0 would almost never pass. Pass a bigger tolerance where the noise
 *			is bigger (e.g. input deltas)
 */
template <std::floating_point T>
constexpr T CE_EPSILON = std::same_as<T, f32> ? static_cast<T>(1.0e-6L) : static_cast<T>(1.0e-12L);

/**
 * @brief Absolute value usable in constant expressions
 * @details libc++ does not mark std::abs constexpr yet (C++23 asks for it), so the comparisons below could not be
 *			used in a static_assert with it. The compiler still turns this ternary into a single fabs instruction
 */
template <std::floating_point T>
[[nodiscard]] constexpr T Abs(const T value) {
	return value < static_cast<T>(0) ? -value : value;
}

/**
 * @brief Checks whether a floating point value is zero within an absolute tolerance
 * @details The tolerance is a std::type_identity_t so that it never takes part in deducing T: IsNearlyZero(x, 1.0e-3)
 *			with an f32 x stays an f32 comparison instead of failing on a double literal
 */
template <std::floating_point T>
[[nodiscard]] constexpr bool IsNearlyZero(const T value, const std::type_identity_t<T> tolerance = CE_EPSILON<T>) {
	return Abs(value) <= tolerance;
}

/**
 * @brief Checks whether two floating point values are equal within a tolerance
 * @details The tolerance is absolute while both values are below 1 and relative to the larger one above it: a fixed
 *			absolute tolerance would be too strict for large values (the gap between two consecutive f32 near 1000 is
 *			already ~6e-5), and a purely relative one would never accept anything compared against exactly 0.
 *			Both arguments must have the same type: mixing f32 and f64 is a compile error rather than a silent widening
 */
template <std::floating_point T>
[[nodiscard]] constexpr bool IsNearlyEqual(const T a, const T b, const std::type_identity_t<T> tolerance = CE_EPSILON<T>) {
	const T scale = std::max({static_cast<T>(1), Abs(a), Abs(b)});
	return Abs(a - b) <= tolerance * scale;
}

#endif //CE_TYPES_VAR_VARS_HPP
