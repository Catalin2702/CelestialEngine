//
// Module: CelestialEngine/Apps/Sandbox
// File: SandboxLayer.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-03
// Updated by: Catalin Chirosca
// Updated: 2026-12-03
//

#pragma once

#ifndef APPS_SANDBOX_SANDBOXLAYER_HPP
#define APPS_SANDBOX_SANDBOXLAYER_HPP

#include <CelestialEngine/CelestialEngine.hpp>

#include <memory>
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
	/// Builds everything the textured quad is drawn with but the texture, and starts loading the logo.
	void _CreateTexturedQuad(CE::RHI::I_GraphicDevice& graphicDevice);

	/// Reads the logo, decodes it on a worker and creates its texture: one coroutine, on the main thread between awaits.
	CE::Async::Task _LoadLogo();
	CE::Async::Task _LoadText() const;

private:
	std::reference_wrapper<CE::Core::I_Renderer> _renderer;
	std::reference_wrapper<CE::Async::JobSystem> _jobSystem;
	std::reference_wrapper<CE::IO::AsyncFileReader> _fileReader;

	/// Every load still running (the logo, the welcome text): one member however many there are. Cancelled in OnDetach,
	/// since their bodies use `this`: destroying a task that waits also cancels the read or the decode it waits on.
	CE::Async::TaskScope _loads;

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
