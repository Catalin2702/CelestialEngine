//
// Module: CelestialEngine/Engine/Source/Runtime/Utility/Range
// File: Enumerate.hpp
// Created by: Catalin Chirosca
// Created: 2026-08-25
// Updated by: Catalin Chirosca
// Updated: 2026-12-08
//

#pragma once

#ifndef CE_UTILITY_RANGE_ENUMERATE_HPP
#define CE_UTILITY_RANGE_ENUMERATE_HPP

#include <tuple>

namespace CE::Utility {

/**
 * @brief Iterates a range with each element's index: for (auto [index, value]: Enumerate(range))
 * @param iterable The range
 * @return auto A range of (index, element) pairs
 */
template <typename T, typename Iter = decltype(std::begin(std::declval<T>())), typename = decltype(std::end(std::declval<T>()))>
constexpr auto Enumerate(T&& iterable) {
	struct Iterator {
		std::size_t index = 0;
		Iter iter;

		bool operator != (const Iterator& other) const { return iter != other.iter; }
		void operator ++ () {
			++index;
			++iter;
		}
		auto operator * () const { return std::tie(index, *iter); }
	};

	struct IterableWrapper {
		// T is a reference for an lvalue argument (the range is borrowed) and a value for an rvalue one (the
		// temporary is kept alive): that choice is the point of the forwarding reference
		T iterable; // NOLINT(cppcoreguidelines-avoid-const-or-ref-data-members)

		auto begin() { return Iterator{.index = 0, .iter = std::begin(iterable)}; }
		auto end() { return Iterator{.index = 0, .iter = std::end(iterable)}; }
	};
	return IterableWrapper{std::forward<T>(iterable)};
}

}

#endif //CE_UTILITY_RANGE_ENUMERATE_HPP
