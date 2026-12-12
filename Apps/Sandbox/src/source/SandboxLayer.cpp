//
// Module: CelestialEngine/Apps/Sandbox
// File: SandboxLayer.cpp
// Created by: Catalin Chirosca
// Created: 2026-11-03
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#include "SandboxLayer.hpp"

#include <CelestialEngine/IO/IO.hpp>
#include <CelestialEngine/RHI/RHI.hpp>

#include <optional>
#include <string>
#include <utility>


namespace Sandbox {

SandboxLayer::SandboxLayer(CE::Core::I_Renderer& renderer, CE::Async::JobSystem& jobSystem, CE::IO::AsyncFileReader& fileReader):
	I_Layer("Sandbox"),
	_renderer(renderer),
	_jobSystem(jobSystem),
	_fileReader(fileReader)
{}

void SandboxLayer::OnAttach() {
	auto& graphicDevice = _renderer.get().GetGraphicDevice();

	_CreateTexturedQuad(graphicDevice);
	_CreateCube(graphicDevice);
}

void SandboxLayer::OnDetach() {
	// First: a load still on its way would otherwise arrive at a layer that has let its device resources go
	_loads.CancelAll();

	// Released here, at a moment the application controls, rather than whenever the last owner of the layer lets go
	_pipeline.reset();
	_vertexBuffer.reset();
	_indexBuffer.reset();

	_texturedPipeline.reset();
	_texturedVertexBuffer.reset();
	_texturedIndexBuffer.reset();
	_texture.reset();
	_logoUpload = {};
	_sampler.reset();
}
void SandboxLayer::OnUpdate() {
	// The texture exists from the frame it was asked for, its texels from the frame the GPU finished copying them. Until
	// then it stays out of _texture, which is all OnRenderScene draws with
	if (_logoUpload.texture and _renderer.get().GetGraphicDevice().GetUploadQueue().IsComplete(_logoUpload.ticket))
		_texture = std::exchange(_logoUpload.texture, nullptr);
}

void SandboxLayer::OnRenderScene(CE::Core::I_Renderer& renderer) const {
	using namespace CE;
	if (_pipeline and _vertexBuffer and _indexBuffer) {
		Core::DrawCommand command{};
		command.pipelineState = _pipeline.get();
		command.vertexBuffer = _vertexBuffer.get();
		command.indexBuffer = _indexBuffer.get();

		renderer.Submit(command);
	}

	// The logo is optional: a missing file leaves it all null, and the rest of the scene still draws
	if (_texturedPipeline and _texture and _sampler) {
		const Core::DrawCommand texturedCommand{
			.pipelineState = _texturedPipeline.get(),
			.vertexBuffer = _texturedVertexBuffer.get(),
			.indexBuffer = _texturedIndexBuffer.get(),
			.texture = _texture.get(),
			.sampler = _sampler.get()
		};

		renderer.Submit(texturedCommand);
	}
}
void SandboxLayer::_CreateCube(CE::RHI::I_GraphicDevice& graphicDevice) {
	using namespace CE;
	// x, y, z, r, g, b, a - centred on the origin, which the camera looks at: x and y span ±0.625 and ±0.825. One vertex
	// per row: clang-format would otherwise put every number on a line of its own
	// clang-format off
	constexpr std::array vertices{
		// Front face (green)
		-0.625f, -0.825f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, // 0
		+0.475f, -0.825f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, // 1
		+0.475f, +0.675f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, // 2
		-0.625f, +0.675f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, // 3

		// Lateral face (red)
		+0.475f, -0.825f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, // 4
		+0.625f, -0.675f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, // 5
		+0.625f, +0.825f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, // 6
		+0.475f, +0.675f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, // 7

		// Upper face (blue)
		+0.475f, +0.675f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, // 8
		+0.625f, +0.825f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, // 9
		-0.475f, +0.825f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, // 10
		-0.625f, +0.675f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, // 11
	};
	// clang-format on

	constexpr std::array indices{
		0_u32, 1_u32, 2_u32, 2_u32, 3_u32, 0_u32, // Front face
		4_u32, 5_u32, 6_u32, 6_u32, 7_u32, 4_u32, // Lateral face
		8_u32, 9_u32, 10_u32, 10_u32, 11_u32, 8_u32 // Upper face
	};

	// Named, because it is needed twice: the buffer uses it to compute its stride, and the pipeline needs it to build
	// its vertex descriptor. Backends that bake that descriptor into the compiled pipeline draw nothing without it,
	// while those that read the layout at bind time never miss it - so leaving it off is a bug that hides on some
	const RHI::BufferLayout vertexLayout{
		{Types::ShaderDataType::Float3, "inputPosition"},
		{Types::ShaderDataType::Float4, "inputColor"}
	};

	_vertexBuffer = graphicDevice.CreateVertexBuffer(vertices, vertexLayout);
	_indexBuffer = graphicDevice.CreateIndexBuffer(indices);

	// Named, not described: which artifact these two names stand for, and where it lives, is the device's to work out
	RHI::PipelineDescriptor pipelineDescriptor{};
	pipelineDescriptor.vertexLayout = vertexLayout;
	pipelineDescriptor.vertexShader = graphicDevice.CreateShaderModule({.stage = Types::ShaderType::Vertex, .name = "Vertex"});
	pipelineDescriptor.fragmentShader = graphicDevice.CreateShaderModule({.stage = Types::ShaderType::Fragment, .name = "Fragment"});

	// Asked rather than assumed: most backends reject a pipeline whose format disagrees with what it draws into
	pipelineDescriptor.formats.colors[0] = _renderer.get().GetSceneColorFormat();
	pipelineDescriptor.formats.colorCount = 1;

	_pipeline = graphicDevice.CreatePipelineState(pipelineDescriptor);
}
void SandboxLayer::_CreateTexturedQuad(CE::RHI::I_GraphicDevice& graphicDevice) {
	using namespace CE;

	// Runs up to its first co_await and returns: the rest comes in later frames. The quad is drawn from the frame the
	// coroutine creates the texture in
	_loads.Spawn(_LoadText());
	_loads.Spawn(_LoadLogo());

	_sampler = graphicDevice.CreateSampler({
		.minFilter = Types::FilterMode::Linear,
		.magFilter = Types::FilterMode::Linear,
		.mipFilter = Types::MipFilter::Linear,
		.addressU = Types::AddressMode::ClampToEdge,
		.addressV = Types::AddressMode::ClampToEdge,
		.debugName = "LogoSampler"
	});

	// x, y, z, u, v - centred on the origin like the test geometry, and in front of it (z = 1). v = 0 is the image's
	// first row, its top, on every backend: the top corners get v = 0, and nothing has to be flipped anywhere
	// clang-format off
	constexpr std::array vertices{
		-0.1f, -0.1f, 1.0f, 0.0f, 1.0f, // 0 bottom-left
		+0.1f, -0.1f, 1.0f, 1.0f, 1.0f, // 1 bottom-right
		+0.1f, +0.1f, 1.0f, 1.0f, 0.0f, // 2 top-right
		-0.1f, +0.1f, 1.0f, 0.0f, 0.0f, // 3 top-left
	};
	// clang-format on

	constexpr std::array indices{0_u32, 1_u32, 2_u32, 2_u32, 3_u32, 0_u32};

	const RHI::BufferLayout vertexLayout{
		{Types::ShaderDataType::Float3, "inputPosition"},
		{Types::ShaderDataType::Float2, "inputTexCoord"},
	};

	_texturedVertexBuffer = graphicDevice.CreateVertexBuffer(vertices, vertexLayout);
	_texturedIndexBuffer = graphicDevice.CreateIndexBuffer(indices);

	RHI::PipelineDescriptor pipelineDescriptor{};
	pipelineDescriptor.vertexLayout = vertexLayout;
	pipelineDescriptor.vertexShader = graphicDevice.CreateShaderModule({
		.stage = Types::ShaderType::Vertex,
		.name = "TexturedVertex"
	});
	pipelineDescriptor.fragmentShader = graphicDevice.CreateShaderModule({
		.stage = Types::ShaderType::Fragment,
		.name = "TexturedFragment"
	});

	// The default blend state is straight alpha, which is what lets the logo's transparent corners show the clear
	// colour through
	pipelineDescriptor.formats.colors[0] = _renderer.get().GetSceneColorFormat();
	pipelineDescriptor.formats.colorCount = 1;

	_texturedPipeline = graphicDevice.CreatePipelineState(pipelineDescriptor);
}
CE::Async::Task SandboxLayer::_LoadLogo() {
	using namespace CE;

	// Baked from Apps/Sandbox/Content/Textures/Logo.png by CONTENT in this directory's CMakeLists.txt, as UASTC, and
	// once more as ASTC (TEXTURE_FORMATS)
	auto path = IO::VirtualPath::Compose(IO::Mount::Resources, "Textures/Logo.ktx2");
	auto& graphicDevice = _renderer.get().GetGraphicDevice();

	// First choice: the copy already in a format this GPU samples, loaded by the GPU itself - ASTC on Metal. Only its
	// head is read here, on the reader's threads; the levels go from the disk to the texture. A copy that is missing or
	// unusable is not an error: the UASTC file below serves every device
	if (const auto readyFormat = Core::BakedTexture::ChooseGpuReadyFormat(graphicDevice)) {
		const auto readyPath = Core::BakedTexture::GetGpuReadyPath(path, *readyFormat);
		const auto head = co_await _fileReader.get().DeferReadByteRange(readyPath, 0, Core::BakedTextureLayout::HeadSize, Async::JobPriority::Normal);

		std::optional<Core::BakedTextureLayout> layout;
		if (head)
			layout = Core::BakedTextureLayout::Read(*head, readyPath);

		if (layout and Types::WithoutSrgb(layout->format) == *readyFormat) {
			const RHI::TextureFileSource source{
				.virtualPath = readyPath,
				.levels = layout->levels
			};
			// A good head does not promise a whole file: nothing comes back when the levels run past its end or it cannot be
			// opened, the reason logged by the queue, and the UASTC file below takes over
			if (auto upload = graphicDevice.GetUploadQueue().UploadTextureFromFile({
				.width = layout->width,
				.height = layout->height,
				.mipLevelCount = layout->mipLevelCount,
				.mipSource = RHI::MipSource::InitialData,
				.format = layout->format,
				.usage = Types::TextureUsage::ShaderRead,
				.debugName = "Logo.ktx2",
			}, source)) {
				_logoUpload = std::move(*upload);

				CE_INFO("SandboxLayer::_LoadLogo: The logo is {}, loaded by the GPU from {} with its {} levels", layout->format, readyPath, layout->mipLevelCount);
				co_return;
			}
		}

		CE_INFO("SandboxLayer::_LoadLogo: No usable {} copy ({}): transcoding the UASTC file", *readyFormat, readyPath);
	}

	// What the file becomes, asked here, on the main thread that owns the device: ASTC on Metal, BC3 on macOS's OpenGL.
	// The worker gets the answer, not the device
	const auto transcodeFormat = Core::BakedTexture::ChooseTranscodeFormat(graphicDevice);

	// Read on the reader's threads, then parsed and transcoded on a worker of the job system - one step after the other,
	// the worker that finishes the read queueing the parse - and only the texture comes back: the body resumes once, in
	// one Drain. The parse is a lambda on a worker, so it keeps off `this`: it gets the bytes as its argument and copies
	// of the path and the format. A read that fails skips it
	const auto file = co_await _fileReader.get().DeferReadBytes(path, Async::JobPriority::Normal)
		.Then(_jobSystem.get(), [path, transcodeFormat](const std::vector<std::byte>& bytes) {
			return Core::BakedTexture::Parse(bytes, path, transcodeFormat);
		});

	if (not file) [[unlikely]] {
		CE_WARN("SandboxLayer::_LoadLogo: Cannot read the logo ({})", file.error());
		co_return;
	}

	const std::optional<Core::BakedTexture>& bakedTexture = *file;
	if  (not bakedTexture) [[unlikely]]
		co_return; // BakedTexture::Parse has already said why

	CE_INFO("SandboxLayer::_LoadLogo: The logo is {}, {} bytes with its {} levels", bakedTexture->format, bakedTexture->levels.size(), bakedTexture->mipLevelCount);

	// Sampled only: nothing renders into it, and saying so is what lets a backend skip render-target layouts. Every
	// level comes from the file, so the GPU only copies: nothing is computed at load time
	_logoUpload = graphicDevice.GetUploadQueue().UploadTexture({
		.width = bakedTexture->width,
		.height = bakedTexture->height,
		.mipLevelCount = bakedTexture->mipLevelCount,
		.mipSource = RHI::MipSource::InitialData,
		.format = bakedTexture->format,
		.usage = Types::TextureUsage::ShaderRead,
		.debugName = "Logo.ktx2",
		.initialData = bakedTexture->levels,
	});
}

CE::Async::Task SandboxLayer::_LoadText() const {
	using namespace CE;
	const auto path = IO::VirtualPath::Compose(IO::Mount::Resources, "Welcome.txt");

	const auto text = co_await _fileReader.get().AsyncReadText(path, Async::JobPriority::Normal);
	if (not text) [[unlikely]] {
		CE_WARN("SandboxLayer::_LoadText: Cannot read resources://Welcome.txt ({})", text.error());
		co_return;
	}
	CE_INFO("SandboxLayer::_LoadText: Text: {}", *text);
}

}
