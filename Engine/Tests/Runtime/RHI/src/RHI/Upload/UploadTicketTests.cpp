//
// Module: CelestialEngine/Engine/Tests/Runtime/RHI/Upload
// File: UploadTicketTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-07
// Updated by: Catalin Chirosca
// Updated: 2026-12-07
//

#include <CelestialEngine/RHI/Upload/I_UploadQueue.hpp>

#include <gtest/gtest.h>

#include <type_traits>

using CE::RHI::TextureUpload;
using CE::RHI::UploadTicket;

namespace {

/**
 * @brief Test fixture for the upload ticket: a point on a timeline, compared by value
 * @details Pure value checks, no device: what every backend's IsComplete relies on
 */
class UploadTicketTest: public ::testing::Test {};

}

/**
 * @brief Test that a default ticket is 0, the point every queue has already reached
 */
TEST_F(UploadTicketTest, Default_IsZero) {
	constexpr UploadTicket ticket{};

	EXPECT_EQ(ticket.value, 0u);
}

/**
 * @brief Test that tickets order by their value, so a later one covers every earlier one
 */
TEST_F(UploadTicketTest, Comparison_FollowsTheValue) {
	constexpr UploadTicket first{1};
	constexpr UploadTicket second{2};

	EXPECT_LT(first, second);
	EXPECT_GT(second, first);
	EXPECT_EQ(first, UploadTicket{1});
	EXPECT_NE(first, second);
	EXPECT_LE(UploadTicket{}, first);
}

/**
 * @brief Test that an empty upload holds no texture and a ticket with nothing to wait for
 */
TEST_F(UploadTicketTest, TextureUpload_Default_HoldsNothing) {
	const TextureUpload upload{};

	EXPECT_EQ(upload.texture, nullptr);
	EXPECT_EQ(upload.ticket, UploadTicket{});
}

/**
 * @brief Test that a ticket is a plain value: copied freely, kept in any container, compared at compile time
 */
TEST_F(UploadTicketTest, Ticket_IsATrivialValue) {
	EXPECT_TRUE(std::is_trivially_copyable_v<UploadTicket>);
	static_assert(UploadTicket{3} > UploadTicket{2});
}
