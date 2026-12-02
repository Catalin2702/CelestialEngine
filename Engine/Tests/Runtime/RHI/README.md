# Test di `CE_RHI`

Eseguibile `CE_TestsRHI`, test CTest `RHITests`, label `Engine;RHI`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L RHI
./.exclude/build/clang/Out/Debug/Tests/CE_TestsRHI --gtest_filter='<Suite>.*'
```

Solo le parti che non toccano la GPU. `CE_TestsRHI` linka `CE_RHI` e non `CE_Core`: se l'RHI tornasse a dipendere da
Core, il test non linkerebbe più. Dipende da `CE_Shaders`, quindi costruirlo costruisce anche gli shader.

| File | Cosa copre |
|------|------------|
| `src/RHIHeadersTests.cpp` | Ogni umbrella dell'RHI compila da solo, senza header di Core. |
| `src/RHI/Buffer/BufferLayoutTests.cpp` | `BufferLayout`: dimensione di ogni elemento (una matrice per intero), offset nell'ordine di dichiarazione, elementi impacchettati senza buchi, stride. |
| `src/RHI/Command/` | I default di `RenderPassDescriptor` (colore sul back buffer, clear e store; depth con clear e discard) e la forma del pass di composizione. `Viewport` verso OpenGL ribalta l'origine rispetto all'altezza del target. |
| `src/RHI/Pipeline/PipelineDescriptorTests.cpp` | I default di `PipelineDescriptor` (blending alpha, depth test con `Less`, back-face culling, formati dei target) e il rifiuto di `SrcAlphaSaturated` come fattore di destinazione. |
| `src/RHI/Texture/TextureDescriptorTests.cpp` | La catena dei mip: `GetFullMipLevelCount` sul lato più lungo; `IsValidMipLevelCount` accetta da 1 alla catena completa, e più di un livello solo con `initialData`. |
| `src/RHI/Texture/SamplerDescriptorTests.cpp` | I default di `SamplerDescriptor`: filtro lineare, interpolazione fra i mip, clamp al bordo. |
| `src/RHI/Conversion/Platforms/Common/OpenGl/OpenGlConversionTests.cpp` | Le conversioni verso OpenGL: il filtro di minificazione fonde il `MipFilter`, filtro di ingrandimento, indirizzamento; un `SamplerDescriptor` vuoto diventa trilineare e clampato. |
| `src/RHI/Shader/ShaderReflectionTests.cpp` | Legge i file generati dalla build degli shader (`CE_SHADERS_GENERATED_DIR`). La riflessione ha i blocchi di costanti agli slot e con le dimensioni di `ShaderConstants.hpp`, gli ingressi del vertex nell'ordine di `BufferLayout`, le uscite del vertex uguali agli ingressi del fragment. Il GLSL è 4.10 senza `binding`. L'MSL ha gli entry point e gli indici `buffer(1)`, `buffer(2)`, `texture(0)`. In `TexturedFragment`, `baseColorTexture` è l'unica immagine campionata, a `BASE_COLOR_TEXTURE_SLOT`, con `texture(0)` e `sampler(0)`. |

**Non coperti:** device, swapchain e buffer concreti (`OpenGlGraphicDevice`, `MetalGraphicDevice`, ...) e l'esecuzione
degli shader sulla GPU.

---

← [Tutti i test](../../README.md) · [Modulo `CE_RHI`](../../../Source/Runtime/RHI/README.md)
