//
// Module: CelestialEngine/Engine/Tests/Runtime/Define
// File: CompilationTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-03-03
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

// Include the macros we want to test
#include <CelestialEngine/Define/Define.hpp>

#include <functional>
#include <type_traits>
#include <gtest/gtest.h>

namespace {

// Mock class for testing BIND_FN macros
class TestCallbackClass {
public:
	int value = 0;

	/**
	 * @brief Sets value to 42
	 */
	void NoParamCallback() {
		value = 42;
	}

	/**
	 * @brief Stores x in value
	 * @param x The value
	 * @return bool Always true
	 */
	bool OneParamCallback(const int x) {
		value = x;
		return true;
	}

	/**
	 * @brief Stores the string's length in value
	 * @param str The string
	 */
	void OneParamCallbackVoid(const std::string& str) {
		value = static_cast<int>(str.length());
	}

	// Methods that use BIND_FN macros (as they're intended to be used)
	/**
	 * @brief Binds NoParamCallback with BIND_FN_NO_PARAMS
	 * @return auto The bound callable
	 */
	auto GetNoParamBoundCallback() {
		return BIND_FN_NO_PARAMS(NoParamCallback);
	}

	/**
	 * @brief Binds OneParamCallback with BIND_FN_ONE_PARAM
	 * @return auto The bound callable
	 */
	auto GetOneParamBoundCallback() {
		return BIND_FN_ONE_PARAM(OneParamCallback);
	}

	/**
	 * @brief Binds OneParamCallbackVoid with BIND_FN_ONE_PARAM
	 * @return auto The bound callable
	 */
	auto GetOneParamVoidBoundCallback() {
		return BIND_FN_ONE_PARAM(OneParamCallbackVoid);
	}

	/**
	 * @brief BIND_FN_NO_PARAMS stored in a std::function
	 * @return std::function<void()> The function
	 */
	std::function<void()> GetNoParamStdFunction() {
		return BIND_FN_NO_PARAMS(NoParamCallback);
	}

	/**
	 * @brief BIND_FN_ONE_PARAM stored in a std::function
	 * @return std::function<bool(int)> The function
	 */
	std::function<bool(int)> GetOneParamStdFunction() {
		return BIND_FN_ONE_PARAM(OneParamCallback);
	}
};

}

/**
 * @brief Compilation Tests for Define Module Macros
 * @details These tests verify that macros expand correctly at compile-time
 *			and produce the expected behavior at runtime
 */
namespace CompilationTests {

// ============================================================================
// BIND_FN_NO_PARAMS Macro Compilation Tests
// ============================================================================

/**
 * @brief Test that BIND_FN_NO_PARAMS makes a callable that calls the method on the object
 */
TEST(DefineCompilationTests, BIND_FN_NO_PARAMS_Macro_CreatesLambda) {
	TestCallbackClass obj;
	const auto callback = obj.GetNoParamBoundCallback();

	// Verify it's callable
	static_assert(std::is_invocable_v<decltype(callback)>, "Lambda should be invocable with no params");

	// Verify it calls the correct method
	EXPECT_EQ(obj.value, 0);
	callback();
	EXPECT_EQ(obj.value, 42);
}

/**
 * @brief Test that BIND_FN_NO_PARAMS can be stored in a std::function
 */
TEST(DefineCompilationTests, BIND_FN_NO_PARAMS_Macro_WorksWithStdFunction) {
	TestCallbackClass obj;
	const auto callback = obj.GetNoParamStdFunction();

	EXPECT_EQ(obj.value, 0);
	callback();
	EXPECT_EQ(obj.value, 42);
}

// ============================================================================
// BIND_FN_ONE_PARAM Macro Compilation Tests
// ============================================================================

/**
 * @brief Test that BIND_FN_ONE_PARAM makes a callable taking the method's parameter and returning its result
 */
TEST(DefineCompilationTests, BIND_FN_ONE_PARAM_Macro_CreatesLambda) {
	TestCallbackClass obj;
	const auto callback = obj.GetOneParamBoundCallback();

	// Verify it's callable with one parameter
	static_assert(std::is_invocable_v<decltype(callback), int>, "Lambda should be invocable with one param");

	// Verify it calls the correct method
	EXPECT_EQ(obj.value, 0);
	const auto result = callback(99);
	EXPECT_TRUE(result);
	EXPECT_EQ(obj.value, 99);
}

/**
 * @brief Test that BIND_FN_ONE_PARAM forwards lvalues and rvalues alike
 */
TEST(DefineCompilationTests, BIND_FN_ONE_PARAM_Macro_PerfectForwarding) {
	TestCallbackClass obj;
	const auto callback = obj.GetOneParamVoidBoundCallback();

	// Test with lvalue
	const auto* str = "Hello";
	callback(str);
	EXPECT_EQ(obj.value, 5);

	// Test with rvalue
	callback("World!");
	EXPECT_EQ(obj.value, 6);
}

/**
 * @brief Test that BIND_FN_ONE_PARAM can be stored in a std::function
 */
TEST(DefineCompilationTests, BIND_FN_ONE_PARAM_Macro_WorksWithStdFunction) {
	TestCallbackClass obj;
	const auto callback = obj.GetOneParamStdFunction();

	const auto result = callback(123);
	EXPECT_TRUE(result);
	EXPECT_EQ(obj.value, 123);
}

// ============================================================================
// BIND_FN_ANY_PARAMS / BIND_FN_*_ON Macro Compilation Tests
// ============================================================================

/**
 * @brief Test that BIND_FN_ANY_PARAMS forwards every argument to the method
 */
TEST(DefineCompilationTests, BIND_FN_ANY_PARAMS_Macro_ForwardsEveryArgument) {
	class MultiParamClass {
	public:
		int sum = 0;

		void Add(const int a, const int b, const int c) { sum = a + b + c; }

		auto GetBoundCallback() { return BIND_FN_ANY_PARAMS(Add); }
	};

	MultiParamClass obj;
	const auto callback = obj.GetBoundCallback();

	callback(1, 2, 3);
	EXPECT_EQ(obj.sum, 6);
}

/**
 * @brief Test that BIND_FN_ONE_PARAM_ON binds the method to another object than this
 */
TEST(DefineCompilationTests, BIND_FN_ONE_PARAM_ON_Macro_BindsToForeignInstance) {
	TestCallbackClass obj;
	const auto callback = BIND_FN_ONE_PARAM_ON(&obj, &TestCallbackClass::OneParamCallback);

	EXPECT_EQ(obj.value, 0);
	EXPECT_TRUE(callback(7));
	EXPECT_EQ(obj.value, 7);
}

/**
 * @brief Test that BIND_FN_ANY_PARAMS_ON binds the method to another object than this
 */
TEST(DefineCompilationTests, BIND_FN_ANY_PARAMS_ON_Macro_BindsToForeignInstance) {
	TestCallbackClass obj;
	const auto callback = BIND_FN_ANY_PARAMS_ON(&obj, &TestCallbackClass::OneParamCallback);

	EXPECT_TRUE(callback(15));
	EXPECT_EQ(obj.value, 15);
}

}
