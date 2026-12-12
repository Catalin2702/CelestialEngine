//
// Module: CelestialEngine/Engine/Tests/Runtime/IO/Async
// File: AsyncFileReaderTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

// What is the reader's own: the file system behind the work, and the result's type. The queue, the priorities, the
// cancellation and the main-thread delivery are the job system's, tested in CE_TestsAsync

#include <CelestialEngine/Async/Chain/Chain.hpp>
#include <CelestialEngine/Async/Coroutine/Task.hpp>
#include <CelestialEngine/Async/Job/JobSystem.hpp>
#include <CelestialEngine/IO/Async/AsyncFileReader.hpp>
#include <CelestialEngine/IO/FileSystem/FileSystem.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <expected>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

using CE::Async::JobHandle;
using CE::Async::JobSystem;
using CE::Async::JobPriority;
using CE::Async::MainThreadQueue;
using CE::Async::Task;
using CE::IO::AsyncFileReader;
using CE::IO::FileSystem;
using CE::IO::FileSystemError;
using CE::IO::MountAccess;
using CE::IO::ReadBytesResult;
using CE::IO::ReadTextResult;

namespace fs = std::filesystem;

namespace {

/// Long enough for a loaded CI machine, short enough that a hang fails the test instead of the job
constexpr auto Timeout = std::chrono::seconds(5);

/**
 * @brief Test fixture for AsyncFileReader
 * @details Every test gets its own temporary directory, mounted read-only as "asynctest" and holding a few small files,
 *			and the MainThreadQueue the completions go to. Each test builds the reader it needs
 */
class AsyncFileReaderTest: public ::testing::Test {
protected:
	/**
	 * @brief Mounts an empty temporary directory of the test's own
	 */
	void SetUp() override {
		const auto* const test = ::testing::UnitTest::GetInstance()->current_test_info();
		_directory = fs::temp_directory_path() / std::format("CE_AsyncFileReaderTests_{}", test->name());
		fs::remove_all(_directory);
		fs::create_directories(_directory);

		for (const auto* const name: {"A.txt", "B.txt", "C.txt"})
			WriteToDisk(name, name);

		ASSERT_TRUE(FileSystem::Mount("asynctest", _directory, MountAccess::ReadOnly).has_value());
	}

	/**
	 * @brief Unmounts the directory and removes it
	 */
	void TearDown() override {
		FileSystem::Unmount("asynctest");
		fs::remove_all(_directory);
	}

	/**
	 * @brief Writes a file straight to the directory, bypassing the file system
	 * @param name The file name
	 * @param content The content
	 */
	void WriteToDisk(const std::string& name, const std::string& content) const {
		std::ofstream stream(_directory / name, std::ios::binary);
		stream << content;
	}

	/**
	 * @brief The bytes of a read as text, to compare with what was written
	 */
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

// The coroutines take references to the test's own locals, which outlive them; real code takes its parameters by value

/**
 * @brief Awaits a byte read and stores its result
 */
Task ReadInto(AsyncFileReader& reader, const std::string path, std::optional<ReadBytesResult>& received) {
	received = co_await reader.AsyncReadBytes(path, JobPriority::Normal);
}

/**
 * @brief Awaits a text read and stores its result
 */
Task ReadTextInto(AsyncFileReader& reader, const std::string path, std::optional<ReadTextResult>& received) {
	received = co_await reader.AsyncReadText(path, JobPriority::Normal);
}

/// What a read chain makes of the file on the job system: its size, as a stand-in for a decode
using SizeResult = std::expected<std::size_t, FileSystemError>;

/**
 * @brief Reads, then measures on the job system: the engine's read -> decode, in one co_await
 */
Task ReadAndMeasure(AsyncFileReader& reader, JobSystem& jobs, const std::string path, std::optional<SizeResult>& received) {
	received = co_await reader.DeferReadBytes(path, JobPriority::Normal)
		.Then(jobs, [](const std::vector<std::byte>& bytes) { return bytes.size(); });
}

/**
 * @brief Makes the read, then overwrites the string it was made from, and only then awaits it
 */
Task ReadAfterOverwritingThePath(AsyncFileReader& reader, std::optional<ReadBytesResult>& received) {
	std::string path = "asynctest://B.txt";
	auto read = reader.AsyncReadBytes(path, JobPriority::Normal);
	path.assign(path.size(), 'x');

	received = co_await read;
}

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
 * @details Paused, so the worker gets to the read only after the string the view pointed at has been overwritten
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
 * @brief Test that a canceled read is not delivered
 */
TEST_F(AsyncFileReaderTest, Cancel_SkipsTheCompletion) {
	AsyncFileReader reader{1, _queue};
	reader.Pause();

	bool canceledCalled = false;
	bool otherCalled = false;
	auto canceled = reader.ReadBytes("asynctest://A.txt", JobPriority::High, [&](ReadBytesResult) { canceledCalled = true; });
	const auto other = reader.ReadBytes("asynctest://B.txt", JobPriority::Low, [&](ReadBytesResult) { otherCalled = true; });

	canceled.Cancel();
	reader.Resume();

	ASSERT_TRUE(DrainUntil([&] { return otherCalled; }));
	EXPECT_FALSE(canceledCalled);
}

/**
 * @brief Test that a text read delivers the file as a string, on the thread that drains
 */
TEST_F(AsyncFileReaderTest, ReadText_DeliversTheText) {
	AsyncFileReader reader{1, _queue};

	std::optional<ReadTextResult> received;
	const auto handle = reader.ReadText("asynctest://A.txt", JobPriority::Normal, [&](ReadTextResult result) {
		received = std::move(result);
	});

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_TRUE(received->has_value());
	EXPECT_EQ(**received, "A.txt");
}

/**
 * @brief Test that a text read of a missing file gives FileSystem's own error
 */
TEST_F(AsyncFileReaderTest, ReadText_MissingFile_DeliversNotFound) {
	AsyncFileReader reader{1, _queue};

	std::optional<ReadTextResult> received;
	const auto handle = reader.ReadText("asynctest://Missing.txt", JobPriority::Normal, [&](ReadTextResult result) {
		received = std::move(result);
	});

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_FALSE(received->has_value());
	EXPECT_EQ(received->error(), FileSystemError::NotFound);
}

/**
 * @brief Test that co_await on a read gives the whole file, back on the thread that drains
 */
TEST_F(AsyncFileReaderTest, AwaitRead_DeliversTheBytes) {
	AsyncFileReader reader{1, _queue};

	std::optional<ReadBytesResult> received;
	const Task task = ReadInto(reader, "asynctest://A.txt", received);

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_TRUE(received->has_value());
	EXPECT_EQ(AsText(*received), "A.txt");
	EXPECT_TRUE(task.IsDone());
}

/**
 * @brief Test that co_await on a read of a missing file gives FileSystem's own error, as the completion does
 */
TEST_F(AsyncFileReaderTest, AwaitRead_MissingFile_GivesNotFound) {
	AsyncFileReader reader{1, _queue};

	std::optional<ReadBytesResult> received;
	const Task task = ReadInto(reader, "asynctest://Missing.txt", received);

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_FALSE(received->has_value());
	EXPECT_EQ(received->error(), FileSystemError::NotFound);
}

/**
 * @brief Test that the awaitable read keeps its own copy of the path, from when it is made to when it starts
 */
TEST_F(AsyncFileReaderTest, AwaitRead_CopiesThePath) {
	AsyncFileReader reader{1, _queue};

	std::optional<ReadBytesResult> received;
	const Task task = ReadAfterOverwritingThePath(reader, received);

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_TRUE(received->has_value());
	EXPECT_EQ(AsText(*received), "B.txt");
}

/**
 * @brief Test that destroying the task while it waits cancels the read: nothing is delivered
 * @details Paused, so the read is still waiting when the task goes
 */
TEST_F(AsyncFileReaderTest, AwaitRead_CanceledTask_CancelsTheRead) {
	AsyncFileReader reader{1, _queue};
	reader.Pause();

	std::optional<ReadBytesResult> received;
	Task task = ReadInto(reader, "asynctest://A.txt", received);
	task.Cancel();

	bool otherCalled = false;
	const auto other = reader.ReadBytes("asynctest://B.txt", JobPriority::Low, [&](ReadBytesResult) { otherCalled = true; });
	reader.Resume();

	ASSERT_TRUE(DrainUntil([&] { return otherCalled; }));
	EXPECT_FALSE(received.has_value());
}

/**
 * @brief Test that co_await on a text read gives the whole file as a string
 */
TEST_F(AsyncFileReaderTest, AwaitReadText_DeliversTheText) {
	AsyncFileReader reader{1, _queue};

	std::optional<ReadTextResult> received;
	const Task task = ReadTextInto(reader, "asynctest://A.txt", received);

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_TRUE(received->has_value());
	EXPECT_EQ(**received, "A.txt");
	EXPECT_TRUE(task.IsDone());
}

/**
 * @brief Test that a read chain hands the bytes to the next step on the job system, and only the result comes back
 */
TEST_F(AsyncFileReaderTest, DeferRead_ThenStep_DeliversItsResult) {
	AsyncFileReader reader{1, _queue};
	JobSystem jobs{1, _queue};

	std::optional<SizeResult> received;
	const Task task = ReadAndMeasure(reader, jobs, "asynctest://C.txt", received);

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_TRUE(received->has_value());
	EXPECT_EQ(**received, std::string_view{"C.txt"}.size());
}

/**
 * @brief Test that a read that fails skips the steps after it: the chain gives FileSystem's own error
 */
TEST_F(AsyncFileReaderTest, DeferRead_MissingFile_SkipsTheSteps) {
	AsyncFileReader reader{1, _queue};
	JobSystem jobs{1, _queue};

	std::optional<SizeResult> received;
	const Task task = ReadAndMeasure(reader, jobs, "asynctest://Missing.txt", received);

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_FALSE(received->has_value());
	EXPECT_EQ(received->error(), FileSystemError::NotFound);
}

/**
 * @brief Test that the chain keeps its own copy of the path, from when it is built to when it starts
 */
TEST_F(AsyncFileReaderTest, DeferRead_CopiesThePath) {
	AsyncFileReader reader{1, _queue};

	std::string path = "asynctest://B.txt";
	auto chain = reader.DeferReadBytes(path, JobPriority::Normal);
	path.assign(path.size(), 'x');

	std::optional<ReadBytesResult> received;
	const JobHandle handle = std::move(chain).Start([&](ReadBytesResult result) { received = std::move(result); });

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_TRUE(received->has_value());
	EXPECT_EQ(AsText(*received), "B.txt");
}

/**
 * @brief Test that a text read chain gives the whole file as a string
 */
TEST_F(AsyncFileReaderTest, DeferReadText_DeliversTheText) {
	AsyncFileReader reader{1, _queue};

	std::optional<ReadTextResult> received;
	const JobHandle handle = reader.DeferReadText("asynctest://A.txt", JobPriority::Normal)
		.Start([&](ReadTextResult result) { received = std::move(result); });

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_TRUE(received->has_value());
	EXPECT_EQ(**received, "A.txt");
}

/**
 * @brief Test that a range read chain gives the bytes from the offset on, at most the count asked for
 */
TEST_F(AsyncFileReaderTest, DeferReadByteRange_DeliversThoseBytes) {
	AsyncFileReader reader{1, _queue};

	std::string path = "asynctest://C.txt";
	auto chain = reader.DeferReadByteRange(path, 2, 2, JobPriority::Normal);
	path.assign(path.size(), 'x');

	std::optional<ReadBytesResult> received;
	const JobHandle handle = std::move(chain).Start([&](ReadBytesResult result) { received = std::move(result); });

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_TRUE(received->has_value());
	EXPECT_EQ(AsText(*received), "tx");
}

/**
 * @brief Test that a range read of a missing file gives FileSystem's own error
 */
TEST_F(AsyncFileReaderTest, DeferReadByteRange_MissingFile_DeliversNotFound) {
	AsyncFileReader reader{1, _queue};

	std::optional<ReadBytesResult> received;
	const JobHandle handle = reader.DeferReadByteRange("asynctest://Missing.txt", 0, 4, JobPriority::Normal)
		.Start([&](ReadBytesResult result) { received = std::move(result); });

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_FALSE(received->has_value());
	EXPECT_EQ(received->error(), FileSystemError::NotFound);
}
