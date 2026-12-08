//
// Module: CelestialEngine/Engine/Source/Runtime/Async/Chain
// File: WhenAll.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-06
// Updated by: Catalin Chirosca
// Updated: 2026-12-08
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
 *			zero is the last, and the only one to read them all
 */
template <typename Result>
struct WhenAllState {
	std::vector<std::optional<Result>> results;
	std::atomic<u32> remaining = 0;
	typename Chain<std::vector<Result>>::Next next;
};

}

/**
 * @brief One chain that starts every given chain at once and gives all their results, in the order given
 * @param chains What to run side by side - a material's textures - all ending in the same MainThreadQueue; not empty
 * @return Chain The results, one per chain, once the last one has finished: every chain runs to its end, an error
 *		   included, since each Result says for itself whether it failed. Lazy, like any chain, and cancelled as one:
 *		   every chain in it gets the same stop token
 * @details Waiting costs no thread: the chain that finishes last goes on with the next step, on the worker it ran on
 */
template <typename Result>
[[nodiscard]] Chain<std::vector<Result>> WhenAll(std::vector<Chain<Result>> chains) {
	assert(not chains.empty() and "Async::WhenAll: An empty list has nothing to finish, and no queue to deliver to!");
	using Results = std::vector<Result>;

	MainThreadQueue& mainThreadQueue = chains.front()._mainThreadQueue.get();
	const JobPriority priority = chains.front()._priority;

	return Chain<Results>{mainThreadQueue, priority,
		[chains = std::move(chains)](const std::stop_token& stopToken, typename Chain<Results>::Next next) mutable {
			const auto chainSize = chains.size();
			auto state = std::make_shared<Detail::WhenAllState<Result>>();
			state->results.resize(chainSize);
			state->remaining.store(chainSize, std::memory_order_relaxed);
			state->next = std::move(next);

			for (std::size_t index = 0; index < chainSize; ++index) {
				chains[index]._launch(stopToken, [state, index](Result result) {
					state->results[index].emplace(std::move(result));

					// acq_rel: this chain's write is published (release), and the last one sees every other's (acquire)
					if (state->remaining.fetch_sub(1, std::memory_order_acq_rel) != 1)
						return;

					Results all;
					all.reserve(state->results.size());
					for (auto& slot: state->results)
						all.push_back(std::move(*slot));

					state->next(std::move(all));
				});
			}
		}
	};
}

}

#endif //CE_ASYNC_CHAIN_WHENALL_HPP
