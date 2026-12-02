# CE_ShaderCompiler

Il compilatore degli shader. Gira durante la build e non viene linkato in nessuna applicazione.

Ogni shader è scritto una volta sola, in GLSL `#version 450` stile Vulkan (`Engine/Shaders/src/source`). Per ogni
sorgente il programma produce, in `<build>/Engine/Shaders/Generated/`:

| Uscita | Contenuto |
|--------|-----------|
| `SPIRV/<Nome>.spv` | SPIR-V 1.0 con i nomi conservati: l'intermedio comune, che un backend Vulkan caricherebbe. |
| `Metal/<Nome>.metal` | MSL 4.1. L'entry point è `<nomeCamel>Main` e ogni risorsa ha l'indice Metal uguale al suo binding. |
| `OpenGL/<Nome>.glsl` | GLSL 4.10 senza qualificatori `binding`: OpenGL su macOS non ha 420pack, quindi lega blocchi e sampler per nome. |
| `Reflection/<Nome>.reflect` | Una riga per ingresso e uscita di ogni stadio, blocco uniform e immagine campionata. La legge `CE_TestsRHI`. |

## Contenuto

- `SpirvCompiler`: da GLSL a SPIR-V, con glslang.
- `CrossCompiler`: da SPIR-V a MSL e GLSL 4.10, con SPIRV-Cross. La versione MSL deve coincidere con `-std=metal4.1`
  in `Engine/Shaders/CMakeLists.txt`.
- `Reflection`: il file di riflessione.
- `ShaderStage`: lo stadio, ricavato dall'estensione (`.vert`, `.frag`).

## Dipendenze

PRIVATE `CE_Config`, `CE_Vars` (non `CE_Types`: un programma della build non carica dylib), glslang e SPIRV-Cross.
Entrambi sono statici e riservati a questo target con `ce_restrict_link`: un compilatore di shader appartiene alla build,
mai a un'applicazione. L'eseguibile finisce in `<build>/Out/<config>/Programs/`.

---

← [README principale](../../../../README.md) · [Test del programma](../../../Tests/Programs/ShaderCompiler/README.md)
