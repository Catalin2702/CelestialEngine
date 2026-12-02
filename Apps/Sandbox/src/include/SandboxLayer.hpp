//
// Module: CelestialEngine/Apps/Sandbox
// File: SandboxLayer.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-03
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

#pragma once

#ifndef APPS_SANDBOX_SANDBOXLAYER_HPP
#define APPS_SANDBOX_SANDBOXLAYER_HPP

#include <CelestialEngine/CelestialEngine.hpp>

#include <memory>
#include <optional>
#include <functional>


namespace Sandbox {

class SandboxLayer final: public CE::Core::I_Layer {
public:
	explicit SandboxLayer(CE::Core::I_Renderer& renderer, CE::Async::JobSystem& jobSystem, CE::IO::AsyncFileReader& fileReader);

public:
	void OnAttach() override;
	void OnDetach() override;

	void OnUpdate() override {}
	void OnRender() const override {}

	void OnRenderScene(CE::Core::I_Renderer& renderer) const override;

private:
	void _CreateCube(CE::RHI::I_GraphicDevice& graphicDevice);
	/// Builds everything the textured quad is drawn with but the texture, and asks for the logo's bytes.
	void _CreateTexturedQuad(CE::RHI::I_GraphicDevice& graphicDevice);

	/// The logo's bytes have arrived (on the main thread): hands them to a worker to decode.
	void _OnLogoRead(CE::IO::ReadResult bytes);

	/// The logo is decoded (back on the main thread): creates the texture.
	void _OnLogoDecoded(const std::optional<CE::Core::Image>& image);

private:
	std::reference_wrapper<CE::Core::I_Renderer> _renderer;
	std::reference_wrapper<CE::Async::JobSystem> _jobSystem;
	std::reference_wrapper<CE::IO::AsyncFileReader> _fileReader;

	/// The logo's current stage - its read, then its decode - while it is on its way. One handle for both: each stage
	/// replaces the one before. Cancelled in OnDetach, since every completion captures `this`.
	CE::Async::JobHandle _logoLoad;

	std::shared_ptr<CE::RHI::I_PipelineState> _pipeline;
	std::shared_ptr<CE::RHI::I_VertexBuffer> _vertexBuffer;
	std::shared_ptr<CE::RHI::I_IndexBuffer> _indexBuffer;

	std::shared_ptr<CE::RHI::I_PipelineState> _texturedPipeline;
	std::shared_ptr<CE::RHI::I_VertexBuffer> _texturedVertexBuffer;
	std::shared_ptr<CE::RHI::I_IndexBuffer> _texturedIndexBuffer;
	std::shared_ptr<CE::RHI::I_Texture> _texture;
	std::shared_ptr<CE::RHI::I_Sampler> _sampler;
};

}

#endif //APPS_SANDBOX_SANDBOXLAYER_HPP
