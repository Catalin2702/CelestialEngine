//
// Module: CelestialEngine/Engine/Source/Runtime/Utility/Hash
// File: Fnv1a.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-18
// Updated by: Catalin Chirosca
// Updated: 2026-12-18
//

#pragma once

#ifndef CE_UTILITY_HASH_FNV1A_HPP
#define CE_UTILITY_HASH_FNV1A_HPP

#include "CelestialEngine/Types/Var/Vars.hpp"

#include <cstddef>
#include <span>

#include <assert.h>

namespace CE::Utility {

/// What the 64-bit FNV-1a starts from, and so the hash of no bytes at all
inline constexpr u64 FNV1A_OFFSET_BASIS = 0xcbf29ce484222325_u64;

/// What the 64-bit FNV-1a multiplies by after every byte
inline constexpr u64 FNV1A_PRIME = 0x00000100000001b3_u64;

/**
 * @brief The 64-bit FNV-1a hash of some bytes: the same bytes give the same number on every run, machine and compiler
 * @param bytes The bytes
 * @return u64 Their hash
 * @details For what is written to disk and compared by a later run - std::hash promises nothing past the end of the
 *			process. It tells contents apart, it does not protect them: anyone can build two inputs with one hash
 */
[[nodiscard]] constexpr u64 Fnv1a(const std::span<const std::byte> bytes) {
	u64 hash{FNV1A_OFFSET_BASIS};
	for (const auto byte: bytes) {
		hash ^= std::to_integer<u64>(byte);
		hash *= FNV1A_PRIME;
	}

	return hash;
}

}

#endif //CE_UTILITY_HASH_FNV1A_HPP
