//
// Module: CelestialEngine/Engine/Source/Runtime/Async/Job
// File: JobPriority.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_ASYNC_JOB_JOBPRIORITY_HPP
#define CE_ASYNC_JOB_JOBPRIORITY_HPP

#include "CelestialEngine/Types/Var/Vars.hpp"

#include <format>
#include <string_view>


namespace CE::Async {

/**
 * @enum JobPriority
 * @brief Which waiting job a worker takes first
 * @details Only jobs that are waiting together are ordered: one a worker has already started finishes, whatever
 *			arrives after it. Within one priority the oldest goes first
 */
enum class JobPriority: u8 {
	Low, ///< Prefetching: what may be needed soon
	Normal, ///< What the next frames are waiting for
	High, ///< What the current frame cannot be drawn without
};

/**
 * @brief The priority's name, for std::format and the logs
 * @param priority The priority to name
 * @return std::string_view Low, Normal or High
 */
constexpr std::string_view format_as(const JobPriority priority) {
	switch (priority) {
		case JobPriority::Low: return "Low";
		case JobPriority::Normal: return "Normal";
		case JobPriority::High: return "High";
	}
	return "Invalid"; // Only a value cast from outside the enum gets here
}

}

template <>
struct std::formatter<CE::Async::JobPriority>: std::formatter<std::string_view> {
	/**
	 * @brief Formats the JobPriority as format_as writes it
	 * @param value The value to format
	 * @param ctx The format context
	 * @return auto The output iterator past what was written
	 */
	auto format(const CE::Async::JobPriority value, std::format_context& ctx) const {
		return std::formatter<std::string_view>::format(format_as(value), ctx);
	}
};

#endif //CE_ASYNC_JOB_JOBPRIORITY_HPP
