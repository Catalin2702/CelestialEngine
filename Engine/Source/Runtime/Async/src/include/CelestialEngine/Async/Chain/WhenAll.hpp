//
// Module: CelestialEngine/Engine/Source/Runtime/Async/Chain
// File: WhenAll.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-06
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_ASYNC_CHAIN_WHENALL_HPP
#define CE_ASYNC_CHAIN_WHENALL_HPP

#include "CelestialEngine/Async/Chain/Chain.hpp"
#include "CelestialEngine/Types/Var/Vars.hpp"

#include <atomic>
#include <cassert>
#include <memory>
#include <optional>
#include <stop_token>
#include <utility>
#include <vector>


namespace CE::Async {

namespace Detail {

/**
 * @struct WhenAllState
 * @brief What the chains of one WhenAll share: a slot for each result, and how many are still running
 * @details Each chain writes only its own slot, from whichever worker finishes it; the one that brings the count to
 *			zero is the last, and the only one to read them all.
 */
template <typename Result>
struct WhenAllState {
	std::vector<std::optional<Result>> results;
	std::atomic<u32> remaining = 0;
	typename Chain<std::vector<Result>>::Next next;
};

}

}

#endif //CE_ASYNC_CHAIN_WHENALL_HPP
