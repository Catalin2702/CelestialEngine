//
// Module: CelestialEngine/Engine/Tests/Runtime/Core/Render/Renderer
// File: ForwardRendererTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-09-06
// Updated by: Catalin Chirosca
// Updated: 2026-12-19
//

#include <CelestialEngine/Core/Render/Render.hpp>
#include <CelestialEngine/RHI/RHI.hpp>
#include <CelestialEngine/RHI/Pipeline/NullPipelineCache.hpp>
#include <CelestialEngine/Tools/Tools.hpp>
#include <CelestialEngine/Types/Render/ShaderConstants.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstring>
#include <iterator>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace CE;
using Core::DrawCommand;
using Core::ForwardRenderer;
using RHI::BufferLayout;
using RHI::I_CommandEncoder;
using RHI::I_GraphicDevice;
using RHI::I_IndexBuffer;
using RHI::I_PipelineState;
using RHI::I_Sampler;
using RHI::I_ShaderModule;
using RHI::I_Swapchain;
using RHI::I_Texture;
using RHI::I_UploadQueue;
using RHI::I_VertexBuffer;
using RHI::PipelineDescriptor;
using RHI::RenderPassDescriptor;
using RHI::SamplerDescriptor;
using RHI::ShaderModuleDescriptor;
using RHI::TextureDescriptor;
using RHI::TextureFileSource;
using RHI::TextureUpload;
using RHI::UploadTicket;
using RHI::Viewport;

namespace {

/// Vulkan on purpose, and it is not a hint about a future backend: the engine has no Vulkan implementation, so no
/// assertion anywhere can mistake one of these fakes for a real object. Which API it claims changes nothing else -
/// the renderer never asks, which is what these tests are here to keep true
constexpr auto FakeApi = Types::GraphicsApi::Vulkan;

constexpr u32 DefaultWidth = 1280;
constexpr u32 DefaultHeight = 720;
constexpr auto DefaultColorFormat = Types::PixelFormat::BGRA8Unorm;

/**
 * @struct TextureRequest
 * @brief A copy of what the renderer asked CreateTexture for
 * @details The descriptor's debugName is a string_view borrowed for the call, so it is copied rather than kept
 */
struct TextureRequest {
	u32 width = 0;
	u32 height = 0;
	[[maybe_unused]] Types::PixelFormat format = Types::PixelFormat::None;
	Types::TextureUsage usage = Types::TextureUsage::None;
	std::string debugName;
};

/**
 * @struct ShaderRequest
 * @brief A copy of what the renderer asked CreateShaderModule for
 * @details The descriptor's name is a string_view borrowed for the call, so it is copied rather than kept
 */
struct ShaderRequest {
	Types::ShaderType stage = Types::ShaderType::None;
	std::string name;
};

/**
 * @struct ConstantsRecord
 * @brief One constants upload, as the encoder was handed it
 * @details The bytes are copied because the span is only borrowed for the call - the renderer passes the address of
 *			a local, which is gone by the time a test looks
 */
struct ConstantsRecord {
	u32 slot = 0;
	std::vector<std::byte> bytes;

	/// How many draws the pass had encoded when this arrived, to tell an upload that precedes a draw from one after it
	u32 drawsBefore = 0;
};

/**
 * @struct PassRecord
 * @brief One render pass the renderer opened, and what it encoded into it
 */
struct PassRecord {
	RenderPassDescriptor descriptor{};

	std::vector<std::pair<u32, const I_Texture*>> fragmentTextures;
	std::vector<std::pair<u32, const I_Sampler*>> fragmentSamplers;
	std::vector<Viewport> viewports;
	std::vector<ConstantsRecord> vertexConstants;
	std::vector<ConstantsRecord> fragmentConstants;

	u32 drawIndexedCalls = 0;
	u32 indices = 0;

	bool ended = false;
};

/**
 * @struct Recorder
 * @brief What the fakes saw, kept alive independently of them
 * @details The renderer takes ownership of the device and the swapchain, so a test cannot hold either. It holds this
 *			instead, and the fakes only borrow it
 */
struct Recorder {
	std::vector<TextureRequest> textures;
	std::vector<PassRecord> passes;

	std::vector<PipelineDescriptor> pipelines;
	std::vector<ShaderRequest> shaderModules;
	u32 vertexBuffers = 0;
	u32 indexBuffers = 0;

	u32 prepares = 0;
	u32 acquires = 0;
	u32 presents = 0;
	u32 resizes = 0;

	/// How many times the renderer sent the device's upload batch
	u32 uploadSubmits = 0;

	/// Set before the renderer is built, to drive the failure paths
	bool failTextureCreation = false;
	bool failPipelineCreation = false;

	u32 width = DefaultWidth;
	u32 height = DefaultHeight;

	/// Answered by PrepareFrame, so a test can play a frame that has no drawable area at all
	bool prepareSucceeds = true;

	/// Answered by AcquireNextTarget, so a test can play a frame the swapchain refuses at the very end
	bool acquireSucceeds = true;
};

class FakeTexture final: public I_Texture {
public:
	/**
	 * @brief Keeps the descriptor's size, mip count, format and usage
	 * @param descriptor The texture's descriptor
	 */
	explicit FakeTexture(const TextureDescriptor& descriptor):
		_width(descriptor.width), _height(descriptor.height), _mipLevelCount(descriptor.mipLevelCount), _format(descriptor.format),
		_usage(descriptor.usage) {}

public:
	/**
	 * @brief The width
	 * @return u32 The descriptor's width
	 */
	[[nodiscard]] u32 GetWidth() const override { return _width; }
	/**
	 * @brief The height
	 * @return u32 The descriptor's height
	 */
	[[nodiscard]] u32 GetHeight() const override { return _height; }
	/**
	 * @brief The size
	 * @return std::pair<u32, u32> Width and height
	 */
	[[nodiscard]] std::pair<u32, u32> GetSize() const override { return {_width, _height}; }
	/**
	 * @brief The pixel format
	 * @return Types::PixelFormat The descriptor's format
	 */
	[[nodiscard]] Types::PixelFormat GetFormat() const override { return _format; }
	/**
	 * @brief The usage
	 * @return Types::TextureUsage The descriptor's usage
	 */
	[[nodiscard]] Types::TextureUsage GetUsage() const override { return _usage; }
	/**
	 * @brief The mip level count
	 * @return u32 The descriptor's count
	 */
	[[nodiscard]] u32 GetMipLevelCount() const override { return _mipLevelCount; }
	/**
	 * @brief The fake backend's API
	 * @return Types::GraphicsApi FakeApi
	 */
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() const override { return FakeApi; }

private:
	u32 _width;
	u32 _height;
	u32 _mipLevelCount;
	Types::PixelFormat _format;
	Types::TextureUsage _usage;
};

class FakeSampler final: public I_Sampler {
public:
	/**
	 * @brief The fake backend's API
	 * @return Types::GraphicsApi FakeApi
	 */
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() const override { return FakeApi; }
};

/// Resolves the descriptor's name into its entry point by keeping it as it is - a real backend maps it onto whatever
/// its own artifact calls the function, and the renderer is never told which
class FakeShaderModule final: public I_ShaderModule {
public:
	/**
	 * @brief Keeps the stage and the name
	 * @param descriptor The module's descriptor
	 */
	explicit FakeShaderModule(const ShaderModuleDescriptor& descriptor):
		_stage(descriptor.stage), _entryPoint(descriptor.name) {}

public:
	/**
	 * @brief The stage
	 * @return Types::ShaderType The descriptor's stage
	 */
	[[nodiscard]] Types::ShaderType GetStage() const override { return _stage; }
	/**
	 * @brief The entry point
	 * @return std::string_view The descriptor's name
	 */
	[[nodiscard]] std::string_view GetEntryPoint() const override { return _entryPoint; }
	/**
	 * @brief A fake module is always valid
	 * @return bool True
	 */
	[[nodiscard]] bool IsValid() const override { return true; }
	/**
	 * @brief The fake backend's API
	 * @return Types::GraphicsApi FakeApi
	 */
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() const override { return FakeApi; }

private:
	Types::ShaderType _stage;
	std::string _entryPoint;
};

class FakePipelineState final: public I_PipelineState {
public:
	/**
	 * @brief Keeps the descriptor
	 * @param descriptor The pipeline's descriptor
	 */
	explicit FakePipelineState(PipelineDescriptor descriptor): _descriptor(std::move(descriptor)) {}

public:
	/**
	 * @brief The descriptor
	 * @return const PipelineDescriptor& The descriptor it was made with
	 */
	[[nodiscard]] const PipelineDescriptor& GetDescriptor() const override { return _descriptor; }
	/**
	 * @brief The fake backend's API
	 * @return Types::GraphicsApi FakeApi
	 */
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() const override { return FakeApi; }

private:
	PipelineDescriptor _descriptor;
};

class FakeVertexBuffer final: public I_VertexBuffer {
public:
	/**
	 * @brief Keeps the layout
	 * @param layout The layout
	 */
	explicit FakeVertexBuffer(BufferLayout layout): _layout(std::move(layout)) {}

public:
	/**
	 * @brief Stores the layout
	 * @param layout The layout
	 */
	void SetLayout(const BufferLayout& layout) override { _layout = layout; }
	/**
	 * @brief Stores the layout, taking it over
	 * @param layout The layout
	 */
	void SetLayout(BufferLayout&& layout) override { _layout = std::move(layout); }

	/**
	 * @brief The layout
	 * @return const BufferLayout& The layout
	 */
	[[nodiscard]] const BufferLayout& GetLayout() const override { return _layout; }
	/**
	 * @brief The fake backend's API
	 * @return Types::GraphicsApi FakeApi
	 */
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() const override { return FakeApi; }

	/**
	 * @brief Takes no attribute slots: there is no GL state to set
	 * @param firstAttributeIndex The first free index
	 * @return u32 The same index
	 */
	[[nodiscard]] u32 BindLayout(const u32 firstAttributeIndex) const override { return firstAttributeIndex; }

private:
	BufferLayout _layout;
};

class FakeIndexBuffer final: public I_IndexBuffer {
public:
	/**
	 * @brief Keeps the count
	 * @param count The index count
	 */
	explicit FakeIndexBuffer(const std::size_t count): _count(count) {}

public:
	/**
	 * @brief The index count
	 * @return std::size_t The count
	 */
	[[nodiscard]] std::size_t GetCount() const override { return _count; }
	/**
	 * @brief The fake backend's API
	 * @return Types::GraphicsApi FakeApi
	 */
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() const override { return FakeApi; }

private:
	std::size_t _count;
};

/// Writes into the pass its device opened. The index rather than a reference, because the recorder's vector grows
class FakeCommandEncoder final: public I_CommandEncoder {
public:
	/**
	 * @brief Records into the pass at passIndex of the recorder
	 * @param recorder The recorder
	 * @param passIndex The pass this encoder records
	 */
	FakeCommandEncoder(Recorder& recorder, const std::size_t passIndex): _recorder(&recorder), _passIndex(passIndex) {}

public:
	/**
	 * @brief Counts the draw and its indices
	 * @param indexCount The index count
	 */
	void DrawIndexed(const u32 indexCount, u32, u32) override {
		auto& pass = _recorder->passes[_passIndex];
		++pass.drawIndexedCalls;
		pass.indices += indexCount;
	}

	/**
	 * @brief Marks the pass ended
	 */
	void End() override { _recorder->passes[_passIndex].ended = true; }

	/**
	 * @brief Nothing to record
	 */
	void SetPipelineState(const I_PipelineState&) override {}
	/**
	 * @brief Nothing to record
	 */
	void SetIndexBuffer(const I_IndexBuffer&) override {}
	/**
	 * @brief Nothing to record
	 */
	void SetVertexBuffer(const I_VertexBuffer&) override {}

	/**
	 * @brief Records the viewport
	 * @param viewport The viewport
	 */
	void SetViewport(const Viewport& viewport) override { _recorder->passes[_passIndex].viewports.push_back(viewport); }

	/**
	 * @brief Records the texture and its slot
	 * @param slot The slot
	 * @param texture The texture
	 */
	void SetFragmentTexture(const u32 slot, const I_Texture& texture) override {
		_recorder->passes[_passIndex].fragmentTextures.emplace_back(slot, &texture);
	}

	/**
	 * @brief Records the sampler and its slot
	 * @param slot The slot
	 * @param sampler The sampler
	 */
	void SetFragmentSampler(const u32 slot, const I_Sampler& sampler) override {
		_recorder->passes[_passIndex].fragmentSamplers.emplace_back(slot, &sampler);
	}

	/**
	 * @brief Records the vertex constants, with how many draws came before them
	 * @param slot The slot
	 * @param data The bytes
	 */
	void SetVertexConstants(u32 slot, std::span<const std::byte> data) override {
		auto& pass = _recorder->passes[_passIndex];
		pass.vertexConstants.push_back({.slot = slot, .bytes = {data.begin(), data.end()}, .drawsBefore = pass.drawIndexedCalls});
	}

	/**
	 * @brief Records the fragment constants, with how many draws came before them
	 * @param slot The slot
	 * @param data The bytes
	 */
	void SetFragmentConstants(u32 slot, std::span<const std::byte> data) override {
		auto& pass = _recorder->passes[_passIndex];
		pass.fragmentConstants.push_back({.slot = slot, .bytes = {data.begin(), data.end()}, .drawsBefore = pass.drawIndexedCalls});
	}

	/**
	 * @brief The fake backend's API
	 * @return Types::GraphicsApi FakeApi
	 */
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() const override { return FakeApi; }

private:
	Recorder* _recorder;
	std::size_t _passIndex;
};

class FakeUploadQueue final: public I_UploadQueue {
public:
	/**
	 * @brief Records into the given recorder
	 * @param recorder The recorder
	 */
	explicit FakeUploadQueue(Recorder& recorder): _recorder(&recorder) {}

public:
	/**
	 * @brief Makes a fake texture with a ticket that is already complete
	 * @param descriptor The texture's descriptor
	 * @return TextureUpload The fake texture and the default ticket
	 */
	[[nodiscard]] TextureUpload UploadTexture(const TextureDescriptor& descriptor) override {
		return {.texture = std::make_shared<FakeTexture>(descriptor), .ticket = {}};
	}

	/**
	 * @brief The fake loads no file
	 * @return bool False
	 */
	[[nodiscard]] bool SupportsFileUploads() const override { return false; }

	/**
	 * @brief Unreachable: SupportsFileUploads says no
	 * @return std::optional<TextureUpload> Never returns
	 */
	[[nodiscard]] std::optional<TextureUpload> UploadTextureFromFile(const TextureDescriptor&, const TextureFileSource&) override {
		throw std::logic_error("FakeUploadQueue has no file uploads");
	}

	/**
	 * @brief Counts the batch
	 */
	void Submit() override { ++_recorder->uploadSubmits; }

	/**
	 * @brief Every ticket is complete: the fake copies nothing
	 * @return bool True
	 */
	[[nodiscard]] bool IsComplete(UploadTicket) const override { return true; }

	/**
	 * @brief The fake backend's API
	 * @return Types::GraphicsApi FakeApi
	 */
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() const override { return FakeApi; }

private:
	Recorder* _recorder;
};

class FakeGraphicDevice final: public I_GraphicDevice {
public:
	/**
	 * @brief Records into the given recorder
	 * @param recorder The recorder
	 */
	explicit FakeGraphicDevice(Recorder& recorder): _recorder(&recorder), _uploadQueue(recorder) {}

public:
	/**
	 * @brief Records the module and makes a fake one
	 * @param descriptor The module's descriptor
	 * @return std::shared_ptr<I_ShaderModule> The fake module
	 */
	[[nodiscard]] std::shared_ptr<I_ShaderModule> CreateShaderModule(const ShaderModuleDescriptor& descriptor) override {
		_recorder->shaderModules.push_back({.stage = descriptor.stage, .name = std::string(descriptor.name)});
		return std::make_shared<FakeShaderModule>(descriptor);
	}

	/**
	 * @brief Records the pipeline and makes a fake one, or none when the test asks creation to fail
	 * @param descriptor The pipeline's descriptor
	 * @return std::shared_ptr<I_PipelineState> The fake pipeline, or null
	 */
	[[nodiscard]] std::shared_ptr<I_PipelineState> CreatePipelineState(const PipelineDescriptor& descriptor) override {
		_recorder->pipelines.push_back(descriptor);
		if (_recorder->failPipelineCreation)
			return nullptr;

		return std::make_shared<FakePipelineState>(descriptor);
	}

	/**
	 * @brief Counts the buffer and makes a fake one
	 * @param indices The indices
	 * @return std::shared_ptr<I_IndexBuffer> The fake buffer
	 */
	[[nodiscard]] std::shared_ptr<I_IndexBuffer> CreateIndexBuffer(const std::span<const u32> indices) override {
		++_recorder->indexBuffers;
		return std::make_shared<FakeIndexBuffer>(indices.size());
	}

	/**
	 * @brief Counts the buffer and makes a fake one
	 * @param layout The layout
	 * @return std::shared_ptr<I_VertexBuffer> The fake buffer
	 */
	[[nodiscard]] std::shared_ptr<I_VertexBuffer> CreateVertexBuffer(std::span<const f32>, const BufferLayout& layout) override {
		++_recorder->vertexBuffers;
		return std::make_shared<FakeVertexBuffer>(layout);
	}

	/**
	 * @brief Records the texture and makes a fake one
	 * @param descriptor The texture's descriptor
	 * @return std::shared_ptr<I_Texture> The fake texture
	 */
	[[nodiscard]] std::shared_ptr<I_Texture> CreateTexture(const TextureDescriptor& descriptor) override {
		_recorder->textures.push_back({.width = descriptor.width, .height = descriptor.height, .format = descriptor.format, .usage = descriptor.usage, .debugName = std::string(descriptor.debugName)});

		// Thrown, not returned null: it is what MetalTexture does when the allocation fails, and _EnsureSceneTarget
		// is written around catching it
		if (_recorder->failTextureCreation)
			throw std::runtime_error("FakeGraphicDevice::CreateTexture: refused by the test.");

		return std::make_shared<FakeTexture>(descriptor);
	}

	/**
	 * @brief Makes a fake sampler
	 * @return std::shared_ptr<I_Sampler> The fake sampler
	 */
	[[nodiscard]] std::shared_ptr<I_Sampler> CreateSampler(const SamplerDescriptor&) override {
		return std::make_shared<FakeSampler>();
	}

	/**
	 * @brief The queue that counts the renderer's submits
	 * @return I_UploadQueue& The fake queue
	 */
	[[nodiscard]] I_UploadQueue& GetUploadQueue() override { return _uploadQueue; }

	/**
	 * @brief A cache that keeps nothing: the fake compiles no pipeline
	 * @return I_PipelineCache& The null cache
	 */
	[[nodiscard]] RHI::I_PipelineCache& GetPipelineCache() override { return _pipelineCache; }

	/**
	 * @brief Every format: the fake allocates nothing, so nothing is beyond it
	 * @return bool True
	 */
	[[nodiscard]] bool SupportsTextureFormat(Types::PixelFormat) const override { return true; }

	/**
	 * @brief Records a new pass and returns an encoder that records into it
	 * @param descriptor The pass's descriptor
	 * @return std::unique_ptr<I_CommandEncoder> The fake encoder
	 */
	[[nodiscard]] std::unique_ptr<I_CommandEncoder> BeginRenderPass(const RenderPassDescriptor& descriptor) override {
		PassRecord record{};
		record.descriptor = descriptor;
		_recorder->passes.push_back(std::move(record));
		return std::make_unique<FakeCommandEncoder>(*_recorder, _recorder->passes.size() - 1);
	}

	/**
	 * @brief The fake backend's API
	 * @return Types::GraphicsApi FakeApi
	 */
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() override { return FakeApi; }

	/**
	 * @brief The fake's clip convention
	 * @return Types::ClipConvention ZeroToOne
	 */
	[[nodiscard]] Types::ClipConvention GetClipConvention() const override { return Types::ClipConvention::ZeroToOne; }

private:
	Recorder* _recorder;
	FakeUploadQueue _uploadQueue;
	RHI::NullPipelineCache _pipelineCache;
};

class FakeSwapchain final: public I_Swapchain {
public:
	/**
	 * @brief Records into the given recorder
	 * @param recorder The recorder
	 */
	explicit FakeSwapchain(Recorder& recorder): _recorder(&recorder) {}

public:
	/**
	 * @brief Counts the call
	 * @return bool What the test set in prepareSucceeds
	 */
	[[nodiscard]] bool PrepareFrame() override {
		++_recorder->prepares;
		return _recorder->prepareSucceeds;
	}

	/**
	 * @brief Counts the call
	 * @return bool What the test set in acquireSucceeds
	 */
	[[nodiscard]] bool AcquireNextTarget() override {
		++_recorder->acquires;
		return _recorder->acquireSucceeds;
	}

	/**
	 * @brief Counts the present
	 */
	void Present() override { ++_recorder->presents; }

	/**
	 * @brief Counts the resize and stores the size
	 * @param width The new width
	 * @param height The new height
	 */
	void Resize(const u32 width, const u32 height) override {
		++_recorder->resizes;
		_recorder->width = width;
		_recorder->height = height;
	}

	/**
	 * @brief Stores the flag
	 * @param enabled Whether VSync is on
	 */
	void SetVSync(const bool enabled) override { _vsync = enabled; }
	/**
	 * @brief The flag
	 * @return bool The last value set
	 */
	[[nodiscard]] bool IsVSyncEnabled() const override { return _vsync; }

	/**
	 * @brief The color format
	 * @return Types::PixelFormat DefaultColorFormat
	 */
	[[nodiscard]] Types::PixelFormat GetColorFormat() const override { return DefaultColorFormat; }
	/**
	 * @brief The buffer count
	 * @return u32 3, as triple buffering
	 */
	[[nodiscard]] u32 GetBufferCount() const override { return 3; }
	/**
	 * @brief The size
	 * @return std::pair<u32, u32> Width and height
	 */
	[[nodiscard]] std::pair<u32, u32> GetSize() const override { return {_recorder->width, _recorder->height}; }
	/**
	 * @brief The fake backend's API
	 * @return Types::GraphicsApi FakeApi
	 */
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() const override { return FakeApi; }

private:
	Recorder* _recorder;
	bool _vsync = false;
};

/**
 * @brief Test fixture for the renderer's frame structure
 * @details The recorder outlives the renderer, which is what lets a test read back what the fakes saw after the
 *			renderer has taken ownership of them
 */
class ForwardRendererTest: public ::testing::Test {
protected:
	/**
	 * @brief The renderer reports its failure paths through CE_CORE_ERROR, which asserts the logger exists
	 * @details Init is idempotent, so a fixture that brings it up per test costs nothing and keeps the pairing
	 *			symmetric
	 */
	void SetUp() override { Tools::Log::Init(); }
	/**
	 * @brief Shuts the logger down
	 */
	void TearDown() override { Tools::Log::Shutdown(); }

	/**
	 * @brief A renderer on a fake device and swapchain that record into the fixture's recorder
	 * @return std::unique_ptr<ForwardRenderer> The renderer
	 */
	[[nodiscard]] std::unique_ptr<ForwardRenderer> MakeRenderer() {
		return std::make_unique<ForwardRenderer>(
			std::make_unique<FakeGraphicDevice>(recorder),
			std::make_unique<FakeSwapchain>(recorder));
	}

	/**
	 * @brief The pass every frame ends with: the composite. Named so the assertions read as what they mean
	 */
	[[nodiscard]] const PassRecord& CompositePass() const { return recorder.passes.back(); }

	Recorder recorder{};
};

/**
 * @brief Reads an upload back as the struct the renderer sent
 * @details Checks the size first: reading a 64-byte struct out of fewer bytes would be reading past the vector
 */
template <typename T>
[[nodiscard]] T ReadConstants(const ConstantsRecord& record) {
	T value{};
	EXPECT_EQ(record.bytes.size(), sizeof(T));
	if (record.bytes.size() == sizeof(T))
		std::memcpy(&value, record.bytes.data(), sizeof(T));

	return value;
}

/**
 * @brief Every upload the pass received at one slot, in the order it received them
 */
[[nodiscard]] std::vector<ConstantsRecord> AtSlot(const std::vector<ConstantsRecord>& records, const u32 slot) {
	std::vector<ConstantsRecord> found;
	std::ranges::copy_if(records, std::back_inserter(found), [slot](const ConstantsRecord& record) {
		return record.slot == slot;
	});

	return found;
}

}

/**
 * @brief Test that the composite pipeline is built before the first frame rather than inside it
 * @details It is built once, from shaders in the bundle and a format known at construction, so it either works for
 *			the whole run or for none of it. Building it lazily turned a permanent failure into a warning per frame
 */
TEST_F(ForwardRendererTest, Construction_BuildsTheCompositeUpFront) {
	const auto renderer = MakeRenderer();

	EXPECT_EQ(recorder.pipelines.size(), 1u);
	EXPECT_EQ(recorder.vertexBuffers, 1u);
	EXPECT_EQ(recorder.indexBuffers, 1u);

	// Nothing has been drawn: the resources exist before any frame does
	EXPECT_TRUE(recorder.passes.empty());
	EXPECT_EQ(recorder.prepares, 0u);
	EXPECT_EQ(recorder.acquires, 0u);
}

/**
 * @brief Test that the composite shaders are asked for by name, with nothing the device could not work out itself
 * @details The renderer states which two shaders it wants and which stage each is for. Where they live, whether they
 *			are compiled here or were built ahead of time, and what the artifact calls them are all the device's, so
 *			this asks for the same two things whatever runs underneath - which is why a fake device that resolves
 *			nothing at all can still build the composite
 */
TEST_F(ForwardRendererTest, Construction_AsksForTheCompositeShadersByName) {
	const auto renderer = MakeRenderer();

	ASSERT_EQ(recorder.shaderModules.size(), 2u);

	EXPECT_EQ(recorder.shaderModules[0].stage, Types::ShaderType::Vertex);
	EXPECT_EQ(recorder.shaderModules[0].name, "CompositeVertex");

	EXPECT_EQ(recorder.shaderModules[1].stage, Types::ShaderType::Fragment);
	EXPECT_EQ(recorder.shaderModules[1].name, "CompositeFragment");
}

/**
 * @brief Test that a renderer that cannot composite refuses to exist
 * @details What a package without the composite's shaders gives. The composite is the only pass that writes the back
 *			buffer, so there is nothing to fall back to: the application logs it and exits at startup
 */
TEST_F(ForwardRendererTest, Construction_ThrowsWhenTheCompositePipelineCannotBeBuilt) {
	recorder.failPipelineCreation = true;

	EXPECT_THROW(static_cast<void>(MakeRenderer()), std::runtime_error);
}

/**
 * @brief Test that the composite pipeline declares the swapchain's format, not the scene's
 * @details It is the one pipeline that draws into the back buffer, so it is the one that has to match the swapchain
 *			the day the scene target becomes RGBA16Float for HDR
 */
TEST_F(ForwardRendererTest, Construction_CompositeTargetsTheSwapchainFormat) {
	const auto renderer = MakeRenderer();

	ASSERT_EQ(recorder.pipelines.size(), 1u);
	const auto& composite = recorder.pipelines.front();

	EXPECT_EQ(composite.formats.colorCount, 1u);
	EXPECT_EQ(composite.formats.colors[0], DefaultColorFormat);

	// No depth anywhere: a full-screen quad has nothing to test against, and asking for one would make the swapchain
	// own a depth buffer again
	EXPECT_EQ(composite.formats.depth, Types::PixelFormat::None);
	EXPECT_FALSE(composite.depthState.testEnabled);
	EXPECT_FALSE(composite.depthState.writeEnabled);
}

/**
 * @brief Test that the scene color is sized from the swapchain and reports the format pipelines must declare
 * @details The format is the swapchain's sRGB twin (BGRA8UnormSrgb under BGRA8Unorm): the scene is shaded in linear
 *			light and stored through the sRGB curve, and the composite encodes once for the plain swapchain
 */
TEST_F(ForwardRendererTest, BeginFrame_SizesTheSceneTargetToTheSwapchain) {
	const auto renderer = MakeRenderer();

	ASSERT_TRUE(renderer->BeginFrame());

	const auto* const sceneColor = renderer->GetSceneColorTarget();
	ASSERT_NE(sceneColor, nullptr);

	EXPECT_EQ(sceneColor->GetWidth(), DefaultWidth);
	EXPECT_EQ(sceneColor->GetHeight(), DefaultHeight);
	EXPECT_EQ(sceneColor->GetFormat(), renderer->GetSceneColorFormat());
	EXPECT_EQ(renderer->GetSceneColorFormat(), Types::PixelFormat::BGRA8UnormSrgb);
	EXPECT_EQ(Types::WithoutSrgb(renderer->GetSceneColorFormat()), DefaultColorFormat);
}

/**
 * @brief Test that the scene color is readable by the composite and the depth buffer deliberately is not
 * @details ShaderRead on the color is what the composite's texture fetch needs. Leaving it off the depth buffer is
 *			what lets a tile-based GPU keep it in tile memory and never write a byte of it to RAM
 */
TEST_F(ForwardRendererTest, BeginFrame_AsksForASceneColorTheCompositeCanRead) {
	const auto renderer = MakeRenderer();

	ASSERT_TRUE(renderer->BeginFrame());
	ASSERT_EQ(recorder.textures.size(), 2u);

	const auto& color = recorder.textures[0];
	EXPECT_EQ(color.debugName, "SceneColor");
	EXPECT_NE(color.usage & Types::TextureUsage::RenderTarget, Types::TextureUsage::None);
	EXPECT_NE(color.usage & Types::TextureUsage::ShaderRead, Types::TextureUsage::None);

	const auto& depth = recorder.textures[1];
	EXPECT_EQ(depth.debugName, "SceneDepth");
	EXPECT_NE(depth.usage & Types::TextureUsage::RenderTarget, Types::TextureUsage::None);
	EXPECT_EQ(depth.usage & Types::TextureUsage::ShaderRead, Types::TextureUsage::None);
}

/**
 * @brief Test that a frame that cannot allocate its scene target takes no back buffer at all
 * @details BeginFrame asks the swapchain for its geometry and nothing else, so a frame that dies here has nothing to
 *			hand back. This used to acquire first and then present an untouched drawable purely to release it, which
 *			is the bookkeeping the split removed: there is no buffer held, so there is no buffer to leak
 */
TEST_F(ForwardRendererTest, BeginFrame_TakesNoBackBufferWhenTheSceneTargetCannotBeAllocated) {
	const auto renderer = MakeRenderer();
	recorder.failTextureCreation = true;

	EXPECT_FALSE(renderer->BeginFrame());

	EXPECT_EQ(recorder.prepares, 1u);
	EXPECT_EQ(recorder.acquires, 0u);
	EXPECT_EQ(recorder.presents, 0u);
	EXPECT_EQ(renderer->GetSceneColorTarget(), nullptr);
}

/**
 * @brief Test that a frame the swapchain cannot even size is refused before anything is taken
 * @details A minimised window: PrepareFrame answers false, and the frame never opens
 */
TEST_F(ForwardRendererTest, BeginFrame_RefusesTheFrameWhenThePrepareFailed) {
	const auto renderer = MakeRenderer();
	recorder.prepareSucceeds = false;

	EXPECT_FALSE(renderer->BeginFrame());

	EXPECT_EQ(recorder.prepares, 1u);
	EXPECT_EQ(recorder.acquires, 0u);
	EXPECT_EQ(recorder.presents, 0u);
}

/**
 * @brief Test that every frame sends the upload batch once, at its start
 * @details Once per frame is what makes it a batch: everything the layers and the coroutines asked for since the last
 *			frame leaves together. At the start, so an upload made while the client updated reaches the GPU in the
 *			frame it was made in, and not in EndFrame as well
 */
TEST_F(ForwardRendererTest, BeginFrame_SubmitsTheUploadsOncePerFrame) {
	const auto renderer = MakeRenderer();

	ASSERT_TRUE(renderer->BeginFrame());
	EXPECT_EQ(recorder.uploadSubmits, 1u);

	renderer->EndFrame();
	EXPECT_EQ(recorder.uploadSubmits, 1u);

	ASSERT_TRUE(renderer->BeginFrame());
	renderer->EndFrame();
	EXPECT_EQ(recorder.uploadSubmits, 2u);
}

/**
 * @brief Test that the uploads are sent even when the frame is refused
 * @details A minimised window draws nothing for as long as it stays minimised, and a load started before has to
 *			finish anyway: a batch held back until the window comes back would hold every ticket in it too
 */
TEST_F(ForwardRendererTest, BeginFrame_SubmitsTheUploadsWhenThePrepareFailed) {
	const auto renderer = MakeRenderer();
	recorder.prepareSucceeds = false;

	EXPECT_FALSE(renderer->BeginFrame());

	EXPECT_EQ(recorder.uploadSubmits, 1u);
}

/**
 * @brief Test that the back buffer is taken at the end of the frame rather than at its start
 * @details The whole point of the split: the interval between the acquire and the present is time the display system
 *			cannot recycle that buffer in, so it has to cover the composite alone and not the scene and the overlay
 *			too. A frame that has begun but not ended must be holding nothing
 */
TEST_F(ForwardRendererTest, BeginFrame_DefersTheAcquireUntilEndFrame) {
	const auto renderer = MakeRenderer();

	ASSERT_TRUE(renderer->BeginFrame());
	renderer->BeginPass();

	EXPECT_EQ(recorder.prepares, 1u);
	EXPECT_EQ(recorder.acquires, 0u);

	renderer->EndFrame();

	EXPECT_EQ(recorder.acquires, 1u);
	EXPECT_EQ(recorder.presents, 1u);
}

/**
 * @brief Test that a frame the swapchain refuses at the end presents nothing
 * @details The acquire can still fail once the frame is encoded - no buffer came free in time - and then there is
 *			nothing to composite into. The frame is closed all the same, so the next BeginFrame is not refused
 */
TEST_F(ForwardRendererTest, EndFrame_PresentsNothingWhenTheAcquireFailed) {
	const auto renderer = MakeRenderer();
	recorder.acquireSucceeds = false;

	ASSERT_TRUE(renderer->BeginFrame());
	renderer->EndFrame();

	EXPECT_EQ(recorder.acquires, 1u);
	EXPECT_EQ(recorder.presents, 0u);

	// Closed, not stuck: the failure must not leave the renderer thinking a frame is still open
	recorder.acquireSucceeds = true;
	EXPECT_TRUE(renderer->BeginFrame());
}

/**
 * @brief Test that the scene target survives frames of an unchanged size
 * @details It is allocated in BeginFrame, which runs every frame; reallocating a full-screen color and depth pair
 *			120 times a second is the failure mode this guards
 */
TEST_F(ForwardRendererTest, BeginFrame_KeepsTheSceneTargetAcrossFramesOfTheSameSize) {
	const auto renderer = MakeRenderer();

	for (auto frame = 0; frame < 3; ++frame) {
		ASSERT_TRUE(renderer->BeginFrame());
		renderer->EndFrame();
	}

	EXPECT_EQ(recorder.textures.size(), 2u);
	EXPECT_EQ(recorder.presents, 3u);
}

/**
 * @brief Test that a resize replaces both scene textures, not one of them
 * @details A half-replaced pair leaves the next pass drawing color at the new size against depth at the old one,
 *			which every backend rejects
 */
TEST_F(ForwardRendererTest, BeginFrame_ReplacesTheSceneTargetWhenTheSwapchainResizes) {
	const auto renderer = MakeRenderer();

	ASSERT_TRUE(renderer->BeginFrame());
	renderer->EndFrame();

	renderer->OnResize(800, 600);

	ASSERT_TRUE(renderer->BeginFrame());

	ASSERT_EQ(recorder.textures.size(), 4u);
	EXPECT_EQ(recorder.textures[2].width, 800u);
	EXPECT_EQ(recorder.textures[2].height, 600u);
	EXPECT_EQ(recorder.textures[3].width, 800u);
	EXPECT_EQ(recorder.textures[3].height, 600u);

	const auto* const sceneColor = renderer->GetSceneColorTarget();
	ASSERT_NE(sceneColor, nullptr);
	EXPECT_EQ(sceneColor->GetWidth(), 800u);
	EXPECT_EQ(sceneColor->GetHeight(), 600u);
}

/**
 * @brief Test that the renderer's own pass draws into the scene target and never into the back buffer
 * @details The whole point of the offscreen target. A backend that ignores the descriptor's target and renders into
 *			the drawable anyway leaves the scene texture untouched - which is what this pins
 */
TEST_F(ForwardRendererTest, DefaultPass_RendersIntoTheSceneTargetNotTheBackBuffer) {
	const auto renderer = MakeRenderer();

	ASSERT_TRUE(renderer->BeginFrame());
	renderer->BeginPass();

	ASSERT_EQ(recorder.passes.size(), 1u);
	const auto& descriptor = recorder.passes.front().descriptor;

	EXPECT_EQ(descriptor.colors[0].target, renderer->GetSceneColorTarget());
	EXPECT_EQ(descriptor.colors[0].loadAction, Types::LoadAction::Clear);
	EXPECT_EQ(descriptor.colors[0].storeAction, Types::StoreAction::Store);

	EXPECT_TRUE(descriptor.depth.enabled);
	EXPECT_NE(descriptor.depth.target, nullptr);
	EXPECT_NE(descriptor.depth.target, descriptor.colors[0].target);

	EXPECT_EQ(descriptor.width, DefaultWidth);
	EXPECT_EQ(descriptor.height, DefaultHeight);
}

/**
 * @brief Test that a pass opens on a viewport covering the whole render area, stated from the top-left corner
 * @details One convention, whatever the backend: a viewport carries no API and no target height, so turning it round
 *			for a backend that measures from the other corner is that backend's own business. A renderer that flipped
 *			it here would draw the scene upside down on every backend that does not
 */
TEST_F(ForwardRendererTest, DefaultPass_OpensOnTheWholeRenderAreaStatedTopLeft) {
	const auto renderer = MakeRenderer();

	ASSERT_TRUE(renderer->BeginFrame());
	renderer->BeginPass();

	ASSERT_FALSE(recorder.passes.empty());
	const auto& viewports = recorder.passes.front().viewports;

	ASSERT_EQ(viewports.size(), 1u);
	EXPECT_FLOAT_EQ(viewports.front().x, 0.f);
	EXPECT_FLOAT_EQ(viewports.front().y, 0.f);
	EXPECT_FLOAT_EQ(viewports.front().width, static_cast<f32>(DefaultWidth));
	EXPECT_FLOAT_EQ(viewports.front().height, static_cast<f32>(DefaultHeight));
}

/**
 * @brief Test that the composite is the last pass of the frame and the only one aimed at the back buffer
 * @details A null target means the swapchain's drawable. Exactly one pass may carry it, and it has to be the one
 *			that runs after everything else has been drawn
 */
TEST_F(ForwardRendererTest, EndFrame_CompositesIntoTheBackBufferExactlyOnce) {
	const auto renderer = MakeRenderer();

	ASSERT_TRUE(renderer->BeginFrame());
	renderer->BeginPass();
	renderer->EndFrame();

	ASSERT_EQ(recorder.passes.size(), 2u);

	const auto backBufferPasses = std::ranges::count_if(recorder.passes, [](const auto& pass) {
		return pass.descriptor.colors[0].target == nullptr;
	});

	EXPECT_EQ(backBufferPasses, 1);
	EXPECT_EQ(CompositePass().descriptor.colors[0].target, nullptr);
}

/**
 * @brief Test that the composite loads nothing and tests no depth
 * @details The quad covers every pixel, so reading the previous contents into tile memory would be bandwidth spent
 *			on something about to be overwritten - and a Clear would cost a write for the same reason
 */
TEST_F(ForwardRendererTest, EndFrame_CompositeLoadsNothingAndHasNoDepth) {
	const auto renderer = MakeRenderer();

	ASSERT_TRUE(renderer->BeginFrame());
	renderer->EndFrame();

	const auto& composite = CompositePass().descriptor;

	EXPECT_EQ(composite.colors[0].loadAction, Types::LoadAction::DontCare);
	EXPECT_EQ(composite.colors[0].storeAction, Types::StoreAction::Store);

	EXPECT_FALSE(composite.depth.enabled);
	EXPECT_EQ(composite.depth.target, nullptr);
}

/**
 * @brief Test that the composite reads the scene color from its slot and draws the quad
 * @details SCENE_COLOR_TEXTURE_SLOT is the binding CompositeFragment.frag declares - texture(0) on Metal, the unit
 *			OpenGlPipelineState points sceneColor at on OpenGL - and six indices are the two triangles of the quad
 */
TEST_F(ForwardRendererTest, EndFrame_CompositeReadsTheSceneColor) {
	const auto renderer = MakeRenderer();

	ASSERT_TRUE(renderer->BeginFrame());
	const auto* const sceneColor = renderer->GetSceneColorTarget();
	renderer->EndFrame();

	const auto& composite = CompositePass();

	ASSERT_EQ(composite.fragmentTextures.size(), 1u);
	EXPECT_EQ(composite.fragmentTextures.front().first, Types::SCENE_COLOR_TEXTURE_SLOT);
	EXPECT_EQ(composite.fragmentTextures.front().second, sceneColor);

	EXPECT_EQ(composite.drawIndexedCalls, 1u);
	EXPECT_EQ(composite.indices, 6u);
}

/**
 * @brief Test that the composite pass is closed before the frame is presented
 * @details On Metal the present is added to the frame's own command buffer, and an encoder still open when that
 *			buffer is committed is a validation error rather than a late frame
 */
TEST_F(ForwardRendererTest, EndFrame_ClosesTheCompositePassBeforePresenting) {
	const auto renderer = MakeRenderer();

	ASSERT_TRUE(renderer->BeginFrame());
	renderer->BeginPass();
	renderer->EndFrame();

	for (const auto& pass: recorder.passes)
		EXPECT_TRUE(pass.ended);

	EXPECT_EQ(recorder.presents, 1u);
}

/**
 * @brief Test that the composite appears in none of the numbers the application is shown
 * @details It is the renderer's own cost, not the scene's: a frame that opened one pass and issued one draw has to
 *			report exactly that, however many passes the renderer needed to put it on screen
 */
TEST_F(ForwardRendererTest, EndFrame_DoesNotCountTheCompositeInTheFrameStats) {
	const auto renderer = MakeRenderer();

	const FakePipelineState pipeline{PipelineDescriptor{}};
	const FakeVertexBuffer vertexBuffer{BufferLayout{}};
	const FakeIndexBuffer indexBuffer{36};

	ASSERT_TRUE(renderer->BeginFrame());
	renderer->BeginPass();
	renderer->Submit(DrawCommand{
		.pipelineState = &pipeline,
		.vertexBuffer = &vertexBuffer,
		.indexBuffer = &indexBuffer
	});
	renderer->EndFrame();

	const auto& [drawCalls, passes, indices] = renderer->GetRenderStats();

	EXPECT_EQ(drawCalls, 1u);
	EXPECT_EQ(indices, 36u);
	EXPECT_EQ(passes, 1u);

	// The composite did run: it is simply not in the totals above
	EXPECT_EQ(recorder.passes.size(), 2u);
	EXPECT_EQ(CompositePass().drawIndexedCalls, 1u);
}

/**
 * @brief Test that EndFrame composites even when the application opened no pass of its own
 * @details A frame that drew nothing still has to write the back buffer: skipping the composite would leave the
 *			drawable holding whatever the recycled buffer happened to contain
 */
TEST_F(ForwardRendererTest, EndFrame_CompositesAFrameThatDrewNothing) {
	const auto renderer = MakeRenderer();

	ASSERT_TRUE(renderer->BeginFrame());
	renderer->EndFrame();

	ASSERT_EQ(recorder.passes.size(), 1u);
	EXPECT_EQ(CompositePass().descriptor.colors[0].target, nullptr);
	EXPECT_EQ(CompositePass().drawIndexedCalls, 1u);
}

/**
 * @brief Test that EndFrame outside a frame presents nothing and composites nothing
 * @details It is what a caller does after a BeginFrame that answered false, and presenting there would put a frame
 *			nobody drew on screen
 */
TEST_F(ForwardRendererTest, EndFrame_OutsideAFrameDoesNothing) {
	const auto renderer = MakeRenderer();

	renderer->EndFrame();

	EXPECT_TRUE(recorder.passes.empty());
	EXPECT_EQ(recorder.presents, 0u);
}

/**
 * @brief Test that the overlay is handed the same texture the scene was drawn into
 * @details GetSceneColorTarget is what the ImGui layer opens its pass on. If it answered anything but the target of
 *			the renderer's own pass, the overlay would be drawn onto an image the composite never reads
 */
TEST_F(ForwardRendererTest, GetSceneColorTarget_IsWhatTheDefaultPassDrawsInto) {
	const auto renderer = MakeRenderer();

	ASSERT_TRUE(renderer->BeginFrame());
	renderer->BeginPass();

	ASSERT_FALSE(recorder.passes.empty());
	EXPECT_EQ(renderer->GetSceneColorTarget(), recorder.passes.front().descriptor.colors[0].target);
}

/**
 * @brief Test that the default pass hands the vertex stage the camera it was given, before any draw
 * @details SetCameraData only stores; this is the point where the camera actually leaves for the GPU. The value is
 *			not the identity on purpose, so a renderer that uploaded a default-constructed block would fail
 */
TEST_F(ForwardRendererTest, DefaultPass_UploadsTheCameraBeforeAnyDraw) {
	const auto renderer = MakeRenderer();

	Types::CameraData cameraData{};
	cameraData.viewProjection = glm::mat4{2.0f};
	renderer->SetCameraData(cameraData);

	ASSERT_TRUE(renderer->BeginFrame());
	renderer->BeginPass();

	ASSERT_FALSE(recorder.passes.empty());
	const auto camera = AtSlot(recorder.passes.front().vertexConstants, Types::CAMERA_CONSTANTS_SLOT);

	ASSERT_EQ(camera.size(), 1u);
	EXPECT_EQ(camera.front().drawsBefore, 0u);
	EXPECT_EQ(ReadConstants<Types::CameraConstants>(camera.front()).viewProjection, cameraData.viewProjection);
}

/**
 * @brief Test that every draw is preceded by its own transform
 * @details One upload per Submit, each before its DrawIndexed. A renderer that uploaded once per pass would draw
 *			every object with the first one's transform - which is what the second record pins
 */
TEST_F(ForwardRendererTest, Submit_UploadsEachDrawsOwnTransform) {
	const auto renderer = MakeRenderer();

	const FakePipelineState pipeline{PipelineDescriptor{}};
	const FakeVertexBuffer vertexBuffer{BufferLayout{}};
	const FakeIndexBuffer indexBuffer{6};

	ASSERT_TRUE(renderer->BeginFrame());
	renderer->BeginPass();
	renderer->Submit(DrawCommand{
		.pipelineState = &pipeline,
		.vertexBuffer = &vertexBuffer,
		.indexBuffer = &indexBuffer,
		.transform = glm::mat4{3.0f}
	});
	renderer->Submit(DrawCommand{
		.pipelineState = &pipeline,
		.vertexBuffer = &vertexBuffer,
		.indexBuffer = &indexBuffer,
		.transform = glm::mat4{4.0f}
	});

	ASSERT_FALSE(recorder.passes.empty());
	const auto objects = AtSlot(recorder.passes.front().vertexConstants, Types::OBJECT_CONSTANTS_SLOT);

	ASSERT_EQ(objects.size(), 2u);
	EXPECT_EQ(objects[0].drawsBefore, 0u);
	EXPECT_EQ(objects[1].drawsBefore, 1u);
	EXPECT_EQ(ReadConstants<Types::ObjectConstants>(objects[0]).transform, glm::mat4{3.0f});
	EXPECT_EQ(ReadConstants<Types::ObjectConstants>(objects[1]).transform, glm::mat4{4.0f});
}

/**
 * @brief Test that a command that never sets a transform is drawn with the identity
 * @details The default has to place the mesh where its vertices already are. A zero matrix would collapse every
 *			vertex onto the origin and draw nothing, with no error anywhere
 */
TEST_F(ForwardRendererTest, Submit_WithoutATransformUploadsTheIdentity) {
	const auto renderer = MakeRenderer();

	const FakePipelineState pipeline{PipelineDescriptor{}};
	const FakeVertexBuffer vertexBuffer{BufferLayout{}};
	const FakeIndexBuffer indexBuffer{6};

	ASSERT_TRUE(renderer->BeginFrame());
	renderer->BeginPass();
	renderer->Submit(DrawCommand{
		.pipelineState = &pipeline,
		.vertexBuffer = &vertexBuffer,
		.indexBuffer = &indexBuffer
	});

	ASSERT_FALSE(recorder.passes.empty());
	const auto objects = AtSlot(recorder.passes.front().vertexConstants, Types::OBJECT_CONSTANTS_SLOT);

	ASSERT_EQ(objects.size(), 1u);
	EXPECT_EQ(ReadConstants<Types::ObjectConstants>(objects.front()).transform, glm::mat4{1.0f});
}

/**
 * @brief Test that the composite uploads no constants at all
 * @details It draws a screen-space quad and reads no camera. Uploading one there would cost a copy per frame for a
 *			block no shader of that pass declares
 */
TEST_F(ForwardRendererTest, EndFrame_CompositeUploadsNoConstants) {
	const auto renderer = MakeRenderer();

	ASSERT_TRUE(renderer->BeginFrame());
	renderer->BeginPass();
	renderer->EndFrame();

	ASSERT_EQ(recorder.passes.size(), 2u);
	EXPECT_TRUE(CompositePass().vertexConstants.empty());
	EXPECT_TRUE(CompositePass().fragmentConstants.empty());
}

/**
 * @brief Test that a textured command binds its texture and its sampler at the base color slot
 * @details The slot is the binding TexturedFragment.frag declares for baseColorTexture. Bound anywhere else, the draw
 *			would sample whatever was left at that slot - on OpenGL often the scene color of the previous composite
 */
TEST_F(ForwardRendererTest, Submit_BindsTheTextureAndSamplerAtTheBaseColorSlot) {
	const auto renderer = MakeRenderer();

	const FakePipelineState pipeline{PipelineDescriptor{}};
	const FakeVertexBuffer vertexBuffer{BufferLayout{}};
	const FakeIndexBuffer indexBuffer{6};
	const FakeTexture texture{TextureDescriptor{}};
	const FakeSampler sampler{};

	ASSERT_TRUE(renderer->BeginFrame());
	renderer->BeginPass();
	renderer->Submit(DrawCommand{
		.pipelineState = &pipeline,
		.vertexBuffer = &vertexBuffer,
		.indexBuffer = &indexBuffer,
		.texture = &texture,
		.sampler = &sampler
	});

	ASSERT_FALSE(recorder.passes.empty());
	const auto& pass = recorder.passes.front();

	ASSERT_EQ(pass.fragmentTextures.size(), 1u);
	EXPECT_EQ(pass.fragmentTextures.front().first, Types::BASE_COLOR_TEXTURE_SLOT);
	EXPECT_EQ(pass.fragmentTextures.front().second, &texture);

	ASSERT_EQ(pass.fragmentSamplers.size(), 1u);
	EXPECT_EQ(pass.fragmentSamplers.front().first, Types::BASE_COLOR_TEXTURE_SLOT);
	EXPECT_EQ(pass.fragmentSamplers.front().second, &sampler);

	EXPECT_EQ(pass.drawIndexedCalls, 1u);
}

/**
 * @brief Test that an untextured command binds no texture and no sampler
 * @details Binding is a call per draw; an untextured shader reads neither, so the renderer must not pay for it
 */
TEST_F(ForwardRendererTest, Submit_WithoutATextureBindsNothing) {
	const auto renderer = MakeRenderer();

	const FakePipelineState pipeline{PipelineDescriptor{}};
	const FakeVertexBuffer vertexBuffer{BufferLayout{}};
	const FakeIndexBuffer indexBuffer{6};

	ASSERT_TRUE(renderer->BeginFrame());
	renderer->BeginPass();
	renderer->Submit(DrawCommand{
		.pipelineState = &pipeline,
		.vertexBuffer = &vertexBuffer,
		.indexBuffer = &indexBuffer
	});

	ASSERT_FALSE(recorder.passes.empty());
	EXPECT_TRUE(recorder.passes.front().fragmentTextures.empty());
	EXPECT_TRUE(recorder.passes.front().fragmentSamplers.empty());
}
