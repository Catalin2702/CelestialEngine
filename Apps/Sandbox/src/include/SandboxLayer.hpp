//
// Module: CelestialEngine/Apps/Sandbox
// File: SandboxLayer.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-03
// Updated by: Catalin Chirosca
// Updated: 2026-12-07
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
	/**
	 * @brief Keeps what the layer needs from the application: the renderer it draws with and the two job systems it
	 *			loads on
	 * @param renderer The renderer whose device creates the layer's GPU resources
	 * @param jobSystem The compute workers, where the logo is decoded
	 * @param fileReader The reader the logo and the welcome text are read with
	 */
	explicit SandboxLayer(CE::Core::I_Renderer& renderer, CE::Async::JobSystem& jobSystem, CE::IO::AsyncFileReader& fileReader);

public:
	/**
	 * @brief Creates the cube and the textured quad, and starts loading the logo and the welcome text
	 */
	void OnAttach() override;
	/**
	 * @brief Cancels the loads still running, then releases every GPU resource the layer created
	 */
	void OnDetach() override;

	/**
	 * @brief Hands the logo to the draws once the GPU has finished uploading it
	 */
	void OnUpdate() override;
	/**
	 * @brief No UI of its own
	 */
	void OnRender() const override {}

	/**
	 * @brief Draws the cube and, once its texture has arrived, the textured quad
	 * @param renderer The renderer of the scene pass the geometry is drawn into
	 */
	void OnRenderScene(CE::Core::I_Renderer& renderer) const override;

private:
	/**
	 * @brief Creates the cube's vertex and index buffers and the pipeline it is drawn with
	 * @param graphicDevice The device the resources are created on
	 */
	void _CreateCube(CE::RHI::I_GraphicDevice& graphicDevice);
	/**
	 * @brief Builds everything the textured quad is drawn with but the texture, and starts loading the logo
	 */
	void _CreateTexturedQuad(CE::RHI::I_GraphicDevice& graphicDevice);

	/**
	 * @brief Reads the logo, decodes it on a worker and creates its texture: one coroutine, on the main thread between
	 *			awaits
	 */
	CE::Async::Task _LoadLogo();
	/**
	 * @brief Reads the welcome text and logs it: the smallest coroutine, a read and nothing else
	 */
	CE::Async::Task _LoadText() const;

private:
	std::reference_wrapper<CE::Core::I_Renderer> _renderer;
	std::reference_wrapper<CE::Async::JobSystem> _jobSystem;
	std::reference_wrapper<CE::IO::AsyncFileReader> _fileReader;

	/// Every load still running (the logo, the welcome text): one member however many there are. Cancelled in OnDetach,
	/// since their bodies use `this`: destroying a task that waits also cancels the read or the decode it waits on
	CE::Async::TaskScope _loads;

	std::shared_ptr<CE::RHI::I_PipelineState> _pipeline;
	std::shared_ptr<CE::RHI::I_VertexBuffer> _vertexBuffer;
	std::shared_ptr<CE::RHI::I_IndexBuffer> _indexBuffer;

	std::shared_ptr<CE::RHI::I_PipelineState> _texturedPipeline;
	std::shared_ptr<CE::RHI::I_VertexBuffer> _texturedVertexBuffer;
	std::shared_ptr<CE::RHI::I_IndexBuffer> _texturedIndexBuffer;
	std::shared_ptr<CE::RHI::I_Texture> _texture;
	/// The logo while its texels are on their way: moved into _texture once its ticket is complete, and only then drawn
	CE::RHI::TextureUpload _logoUpload;
	std::shared_ptr<CE::RHI::I_Sampler> _sampler;
};

}

#endif //APPS_SANDBOX_SANDBOXLAYER_HPP
