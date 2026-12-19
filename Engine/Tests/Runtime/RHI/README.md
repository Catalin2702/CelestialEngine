# `CE_RHI` tests

Executable `CE_TestsRHI`, CTest test `RHITests`, label `Engine;RHI`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L RHI
./.exclude/build/clang/Out/Debug/Tests/CE_TestsRHI --gtest_filter='<Suite>.*'
```

Mostly the parts that never touch the GPU; the Metal upload queue tests are the exception and run on the real GPU
(skipped when the machine has no Metal device). `CE_TestsRHI` links `CE_RHI` and not `CE_Core`: if the RHI depended on Core
again, the test would no longer link. It depends on `CE_Shaders`, so building it builds the shaders too.

| File | What it covers |
|------|----------------|
| `src/RHIHeadersTests.cpp` | Every RHI umbrella compiles on its own, with no Core header; the `Upload` umbrella exposes `I_UploadQueue` and each backend's queue derives from it. |
| `src/RHI/Buffer/BufferLayoutTests.cpp` | `BufferLayout`: each element's size (a matrix as a whole), offsets in declaration order, elements packed with no gaps, stride. |
| `src/RHI/Command/` | `RenderPassDescriptor`'s defaults (colour on the back buffer, clear and store; depth cleared and discarded) and the composite pass's shape. `Viewport` to OpenGL flips the origin against the target height. |
| `src/RHI/Pipeline/PipelineDescriptorTests.cpp` | `PipelineDescriptor`'s defaults (alpha blending, depth test with `Less`, back-face culling, target formats) and `SrcAlphaSaturated` refused as a destination factor. |
| `src/RHI/Pipeline/Platforms/Mac/Metal/MetalPipelineCacheTests.cpp` | `MetalPipelineCache` on a temporary `cache://`. The manifest without a GPU: key then count, what `Save` writes read back as the same count, and 0 for no manifest, another key or one that only starts like it, no line break, a count that is missing, not a number, negative or beyond `u32`, an empty file, no `cache://`. On the real GPU, with a pipeline compiled from source: the first run compiles once (a second request in the run comes from the open archive), `Save` writes archive 0 and a manifest counting it, the next run takes the pipeline from the archive and writes nothing new, another key compiles again, a manifest naming a missing archive starts again from 0, an empty key turns the cache off. |
| `src/RHI/Texture/TextureDescriptorTests.cpp` | The mip chain: `GetFullMipLevelCount` on the longer side; `IsValidMipLevelCount` accepts 1 to the full chain, and more than one level only with `initialData`. `GetMipLevelExtent` (halving, floor of 1, side 0, level 32 and beyond), `GetMipChainByteSize` (sum of the levels, rectangles, other formats); `MipSource` defaults to `Generate`, the accepted data size follows it (level 0 alone or the whole chain), `NeedsMipGeneration` only for a generated chain. `GetRowByteSize` / `GetImageByteSize` round up to whole blocks (5x3 BC7 = 32 bytes), a BC chain takes a whole block per small level (8x8 BC7 = 112); `IsValidBlockCompressedUse`: a plain format always, BC only with data, a baked chain and no `RenderTarget` (the default usage included). |
| `src/RHI/Texture/SamplerDescriptorTests.cpp` | `SamplerDescriptor`'s defaults: linear filtering, blending between mips, clamp to edge. |
| `src/RHI/Conversion/Platforms/Common/OpenGl/OpenGlConversionTests.cpp` | Conversions to OpenGL: the minification filter folds in the `MipFilter`, magnification filter, addressing; an empty `SamplerDescriptor` becomes trilinear and clamped. BC3 becomes S3TC DXT5 (`0x83F3`, sRGB `0x8C4F`), BC7 BPTC, ASTC 4x4 the KHR formats; format and type 0 for all. |
| `src/RHI/Upload/UploadTicketTests.cpp` | `UploadTicket`: 0 by default, ordered by its value, trivially copyable; an empty `TextureUpload` holds no texture. |
| `src/RHI/Upload/TextureFileSourceTests.cpp` | `TextureFileSource::IsValidFor`: true when every level is there at its format's size (ASTC blocks, plain texels); false for another level count, a wrong size, levels that come from elsewhere (initial data, generated mips), a block-compressed render target, an impossible texture. |
| `src/RHI/Upload/Platforms/Common/OpenGl/OpenGlUploadQueueTests.cpp` | `OpenGlUploadQueue` without a GL context: every ticket complete, `Submit` a no-op, an upload without initial data, or a baked chain of the wrong size, refused before any GL call; `SupportsFileUploads` false and `UploadTextureFromFile` refused. |
| `src/RHI/Upload/Platforms/Mac/Metal/MetalUploadQueueTests.cpp` | `MetalUploadQueue` on the real GPU: a ticket completes only after `Submit`, one value per batch and growing, an empty `Submit` keeps the timeline; the texels read back (square, non-square, the caller's span overwritten after the call), the mips computed from the copied level, a private texture matching the descriptor; a baked chain (`MipSource::InitialData`) whose levels no filter could produce read back byte for byte, level by level, through the queue and through `MetalTexture` with no command queue, and one of the wrong size refused; refused uploads record nothing; the destructor submits and waits. `ToMetal` / `FromMetal` on the BC formats; a 5x3 BC7 upload kept whole (partial blocks), an 8x8 BC7 chain level by level through the queue and through `MetalTexture`; a BC7 render target and a generated BC7 chain refused. No case skips for BC: every Mac the engine runs on samples it. A `MetalTexture` with initial data is `StorageModeShared` and reads back, one without is `StorageModePrivate`. File uploads, on a temporary mount: ASTC mapped both ways; each level loaded from its own offset and read back, in a ticket shared with `UploadTexture` or in a batch of its own; a file missing or cut short gives nothing, levels of the wrong size are refused, the queue still working; the destructor waits for the loads; twenty queues one after the other all complete (the one I/O queue per process). |
| `src/RHI/Device/Platforms/Mac/Metal/AppleSiliconTests.cpp` | The Apple Silicon facts the Metal backend is written on, asked of the real `MTL::Device`: unified memory, `GPUFamilyApple7`, BC sampled, no `Depth24Stencil8`. `ToMetal` / `FromMetal` have no name for `Depth24UnormStencil8`; every format `ToMetal` names creates a 4x4 texture and comes back through `FromMetal` - what makes `MetalGraphicDevice::SupportsTextureFormat` (`ToMetal(format) != Invalid`) true. |
| `src/RHI/Shader/Platforms/` | A package without its shaders, on each backend: no exception. `MetalMissingShaderTests` (real GPU, no `engine://` mounted): an empty `MetalShaderLibrary`, an invalid module, a `MetalGraphicDevice` that is built all the same and answers null for the modules and their pipeline. `OpenGlMissingShaderTests`: an invalid module, without a GL context. |
| `src/RHI/Shader/ShaderReflectionTests.cpp` | Reads the files the shader build generates (`CE_SHADERS_GENERATED_DIR`). The reflection has the constant blocks at the slots and sizes of `ShaderConstants.hpp`, the vertex inputs in `BufferLayout`'s order, the vertex outputs equal to the fragment inputs. The GLSL is 4.10 with no `binding`. The MSL has the entry points and the `buffer(1)`, `buffer(2)`, `texture(0)` indices. In `TexturedFragment`, `baseColorTexture` is the only sampled image, at `BASE_COLOR_TEXTURE_SLOT`, with `texture(0)` and `sampler(0)`. |

**Not covered:** the concrete devices, swapchains and buffers (`OpenGlGraphicDevice`, `MetalGraphicDevice`, ...), an
OpenGL upload with a real context, and running the shaders on the GPU.

---

← [All tests](../../README.md) · [`CE_RHI` module](../../../Source/Runtime/RHI/README.md)

<br><br>
