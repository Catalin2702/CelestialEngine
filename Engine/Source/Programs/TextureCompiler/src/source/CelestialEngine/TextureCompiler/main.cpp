//
// Module: CelestialEngine/Engine/Source/Programs/TextureCompiler
// File: main.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-08
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#include "CelestialEngine/TextureCompiler/Ktx2Writer.hpp"
#include "CelestialEngine/TextureCompiler/MipChain.hpp"

#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <span>
#include <string_view>
#include <unordered_map>


namespace fs = std::filesystem;
using namespace CE::TextureCompiler;

namespace {

/// What one run is asked to do: one image in, one texture out
struct Arguments {
	fs::path input;
	fs::path output;
	ColorSpace colorSpace = ColorSpace::Srgb;
	Encoding encoding = Encoding::Uastc;
};

const std::unordered_map<std::string_view, ColorSpace> validColorSpaces = {
	{"srgb", ColorSpace::Srgb},
	{"linear", ColorSpace::Linear}
};

const std::unordered_map<std::string_view, Encoding> validEncodings = {
	{"uastc", Encoding::Uastc},
	{"raw", Encoding::Raw},
	{"astc", Encoding::Astc},
	{"bc7", Encoding::Bc7},
};

constexpr auto Usage = "usage: CE_TextureCompiler --input <image.png> --output <texture.ktx2> [--color-space srgb|linear] [--encoding uastc|raw|astc|bc7]\n";

/**
 * @brief Reports a failure the way compilers do, so IDEs and build logs show it as an error line
 */
int Fail(const fs::path& file, const std::string_view message) {
	std::cerr << file.string() << ": error: " << message << "\n";
	return EXIT_FAILURE;
}

/**
 * @brief Parses the command line
 * @param args The arguments, program name included
 * @return std::optional<Arguments> The arguments, or nothing when they are wrong
 */
std::optional<Arguments> ParseArguments(const std::span<char*> args) {
	Arguments arguments;

	// Every option takes a value, so they are read in pairs; an option in last position has none and is an error
	for (std::size_t i = 1; i < args.size(); i += 2) {
		const std::string_view option = args[i];
		if (i + 1 >= args.size())
			return std::nullopt;
		const std::string_view value = args[i + 1];

		if (option == "--input")
			arguments.input = value;
		else if (option == "--output")
			arguments.output = value;
		else if (option == "--color-space") {
			if (const auto it = validColorSpaces.find(value); it != validColorSpaces.end())
				arguments.colorSpace = it->second;
			else
				return std::nullopt;
		}
		else if (option == "--encoding") {
			if (const auto it = validEncodings.find(value); it != validEncodings.end())
				arguments.encoding = it->second;
			else
				return std::nullopt;
		}
		else
			return std::nullopt;
	}

	if (arguments.input.empty() or arguments.output.empty())
		return std::nullopt;

	return arguments;
}

/**
 * @brief Bakes one image into a KTX 2.0 texture with its whole mip chain, UASTC unless --encoding raw|astc|bc7
 * @param args The command line, program name included
 * @return int 0 on success, 1 on any error
 */
int Run(const std::span<char*> args) {
	const auto arguments = ParseArguments(args);
	if (not arguments) {
		std::cerr << Usage;
		return EXIT_FAILURE;
	}

	const auto level0 = LoadSourceImage(arguments->input);
	if (not level0)
		return Fail(arguments->input, level0.error());

	// 0: one thread per core. The levels of one image are independent, so a large texture is computed on every core;
	// a small one has fewer levels than cores and starts only as many threads as it has levels to compute
	const auto chain = BuildMipChain(*level0, arguments->colorSpace, 0);
	if (not chain)
		return Fail(arguments->input, chain.error());

	if (const auto written = WriteKtx2(arguments->output, *chain, arguments->colorSpace, arguments->encoding); not written)
		return Fail(arguments->output, written.error());

	return EXIT_SUCCESS;
}

}

/**
 * @brief Runs the tool, turning an exception into an error line and a failed exit code
 * @return int 0 on success, 1 on any error
 * @details An image too large for memory ends in std::bad_alloc: the build must see a failed step, not a crash
 */
int main(const int argc, char* argv[]) {
	try {
		return Run(std::span(argv, static_cast<std::size_t>(argc)));
	}
	catch (const std::exception& exception) {
		std::cerr << "CE_TextureCompiler: error: " << exception.what() << "\n";
		return EXIT_FAILURE;
	}
}
