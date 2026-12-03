//
// Module: CelestialEngine/Engine/Tests/Runtime/IO/Async
// File: AsyncFileReaderTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-03
//

// What is the reader's own: the file system behind the work, and the result's type. The queue, the priorities, the
// cancellation and the main-thread delivery are the job system's, tested in CE_TestsAsync.

#include <CelestialEngine/IO/Async/AsyncFileReader.hpp>
#include <CelestialEngine/IO/FileSystem/FileSystem.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

using CE::Async::JobHandle;
using CE::Async::JobPriority;
using CE::Async::MainThreadQueue;
using CE::IO::AsyncFileReader;
using CE::IO::FileSystem;
using CE::IO::FileSystemError;
using CE::IO::MountAccess;
using CE::IO::ReadBytesResult;

namespace fs = std::filesystem;

namespace {

/// Long enough for a loaded CI machine, short enough that a hang fails the test instead of the job.
constexpr auto Timeout = std::chrono::seconds(5);

/**
 * @brief Test fixture for AsyncFileReader
 * @details Every test gets its own temporary directory, mounted read-only as "asynctest" and holding a few small files,
 *			and the MainThreadQueue the completions go to. Each test builds the reader it needs.
 */
class AsyncFileReaderTest: public ::testing::Test {
protected:
	void SetUp() override {
		const auto* const test = ::testing::UnitTest::GetInstance()->current_test_info();
		_directory = fs::temp_directory_path() / std::format("CE_AsyncFileReaderTests_{}", test->name());
		fs::remove_all(_directory);
		fs::create_directories(_directory);

		for (const auto* const name: {"A.txt", "B.txt", "C.txt"})
			WriteToDisk(name, name);

		ASSERT_TRUE(FileSystem::Mount("asynctest", _directory, MountAccess::ReadOnly).has_value());
	}

	void TearDown() override {
		FileSystem::Unmount("asynctest");
		fs::remove_all(_directory);
	}

	void WriteToDisk(const std::string& name, const std::string& content) const {
		std::ofstream stream(_directory / name, std::ios::binary);
		stream << content;
	}

	/// The bytes of a read as text, to compare with what was written.
	static std::string AsText(const ReadBytesResult& result) {
		return {reinterpret_cast<const char*>(result->data()), result->size()};
	}

	/**
	 * @brief Drains until the condition holds, as the main loop would once a frame
	 * @return bool False when it did not hold within the timeout
	 */
	bool DrainUntil(const std::function<bool()>& condition) {
		const auto deadline = std::chrono::steady_clock::now() + Timeout;
		while (not condition()) {
			if (std::chrono::steady_clock::now() > deadline)
				return false;
			_queue.Drain();
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		return true;
	}

protected:
	fs::path _directory;
	MainThreadQueue _queue;
};

}

/**
 * @brief Test that a read hands the whole file to its completion
 */
TEST_F(AsyncFileReaderTest, Read_DeliversTheBytes) {
	AsyncFileReader reader{1, _queue};

	std::optional<ReadBytesResult> received;
	const auto handle = reader.ReadBytes("asynctest://A.txt", JobPriority::Normal, [&](ReadBytesResult result) {
		received = std::move(result);
	});

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_TRUE(received.has_value());
	ASSERT_TRUE(received->has_value());
	EXPECT_EQ(AsText(*received), "A.txt");
}

/**
 * @brief Test that a file which cannot be read reaches the completion as FileSystem's own error
 */
TEST_F(AsyncFileReaderTest, Read_MissingFile_DeliversNotFound) {
	AsyncFileReader reader{1, _queue};

	std::optional<ReadBytesResult> received;
	const auto handle = reader.ReadBytes("asynctest://Missing.txt", JobPriority::Normal, [&](ReadBytesResult result) {
		received = std::move(result);
	});

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_TRUE(received.has_value());
	ASSERT_FALSE(received->has_value());
	EXPECT_EQ(received->error(), FileSystemError::NotFound);
}

/**
 * @brief Test that the reader keeps its own copy of the path: the caller's string may be gone before a worker reads
 * @details Paused, so the worker gets to the read only after the string the view pointed at has been overwritten.
 */
TEST_F(AsyncFileReaderTest, Read_CopiesThePath) {
	AsyncFileReader reader{1, _queue};
	reader.Pause();

	std::optional<ReadBytesResult> received;
	JobHandle handle;
	{
		std::string path = "asynctest://B.txt";
		handle = reader.ReadBytes(path, JobPriority::Normal, [&](ReadBytesResult result) { received = std::move(result); });
		path.assign(path.size(), 'x');
	}
	reader.Resume();

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_TRUE(received.has_value());
	ASSERT_TRUE(received->has_value());
	EXPECT_EQ(AsText(*received), "B.txt");
}

/**
 * @brief Test that the reads keep the job system's order: the reader passes the priority on
 */
TEST_F(AsyncFileReaderTest, Read_HonoursThePriority) {
	AsyncFileReader reader{1, _queue};
	reader.Pause();

	std::vector<std::string> order;
	const auto record = [&](const ReadBytesResult& result) { order.push_back(AsText(result)); };

	std::vector<JobHandle> handles;
	handles.push_back(reader.ReadBytes("asynctest://A.txt", JobPriority::Low, record));
	handles.push_back(reader.ReadBytes("asynctest://B.txt", JobPriority::High, record));
	handles.push_back(reader.ReadBytes("asynctest://C.txt", JobPriority::Normal, record));

	EXPECT_EQ(reader.GetPendingCount(), 3u);
	reader.Resume();

	ASSERT_TRUE(DrainUntil([&] { return order.size() == 3; }));
	EXPECT_EQ(order, (std::vector<std::string>{"B.txt", "C.txt", "A.txt"}));
}

/**
 * @brief Test that a cancelled read is not delivered
 */
TEST_F(AsyncFileReaderTest, Cancel_SkipsTheCompletion) {
	AsyncFileReader reader{1, _queue};
	reader.Pause();

	bool cancelledCalled = false;
	bool otherCalled = false;
	auto cancelled = reader.ReadBytes("asynctest://A.txt", JobPriority::High, [&](ReadBytesResult) { cancelledCalled = true; });
	const auto other = reader.ReadBytes("asynctest://B.txt", JobPriority::Low, [&](ReadBytesResult) { otherCalled = true; });

	cancelled.Cancel();
	reader.Resume();

	ASSERT_TRUE(DrainUntil([&] { return otherCalled; }));
	EXPECT_FALSE(cancelledCalled);
}
