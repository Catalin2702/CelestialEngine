# CE_Core

Il modulo che tiene insieme l'applicazione: la `Application` con il suo loop, la piattaforma e la finestra, l'input, i
layer, ImGui e il renderer costruito sopra l'RHI. È l'unico modulo che usa ImGui.

Umbrella: `<CelestialEngine/Core/Core.hpp>`, più un umbrella per sotto-modulo (`Core/Render/Render.hpp`, `Core/Layers/Layers.hpp`, ...).

## Contenuto

| Cartella | Cosa contiene |
|----------|---------------|
| `Application/` | `Application`, l'unica, qualunque sia la piattaforma; `I_ApplicationClient`, che ogni eseguibile implementa e restituisce da `CE::CreateApplicationClient()`; `ApplicationSpecification`. |
| `CMD/`, `Config/` | `InitFromCommandLine` (opzioni della finestra: `-g`, `-wa`, `-w`, `-h`), `ValidateWindowProps`, e `Config`, thread-safe. |
| `Window/` | `I_Window` e le implementazioni `GlfwWindow` (`Platforms/Common/Glfw`) e `CocoaWindow` (`Platforms/Mac/Cocoa`); `MacMenuBar`. Le finestre implementano `RHI::I_Surface`. |
| `RunLoop/` | `I_RunLoop`, `PacedRunLoop`. |
| `Hub/` | Gli hub degli eventi: traducono gli eventi di GLFW e di Cocoa in `CE_Events` (con le tabelle dei codici tasto). |
| `Input/` | `Input`, `InputState`, `KeyShortcut`: lo stato dell'input aggiornato dagli eventi dell'hub. |
| `Layers/` | `I_Layer`, `LayerStack`, `SceneLayer` (la camera), il layer ImGui e i suoi helper (`ImGuiKeyFromKeyboard`, ...), il bridge verso il backend Metal di ImGui. |
| `Render/` | Camera (rig, proiezioni, controller come `FreeCameraController` e `MouseLook`), `I_Renderer` / `ForwardRenderer`, `DrawCommand`, `RenderStats`, `Image` (`Load` dal file system, `Decode` da byte in memoria; spazio colore sempre esplicito). |

## Come la usa un'applicazione

L'applicazione non scrive `main()` (vedi [Launch](../../Launch/README.md)): implementa `I_ApplicationClient` e
l'engine la chiama in punti fissi.

- `GetSpecification()`: nel costruttore dell'`Application`, prima che esistano finestra e renderer.
- `OnInit(app)`: finestra e renderer sono pronti. Qui si aggiungono i layer.
- `OnUpdate(app, dt)`: a ogni `Tick`, dopo che la `MainThreadQueue` è stata svuotata e prima dei layer. È il punto sicuro
  per aggiungere o togliere layer.
- `OnShutdown(app)`: in `End()`, con hub e renderer ancora vivi.

I layer disegnano la scena in `OnRenderScene(I_Renderer&)` e l'interfaccia in `OnRender()`, dentro il frame di ImGui.

L'`Application` possiede anche il lavoro asincrono: `GetMainThreadQueue()`, `GetJobSystem()` (calcolo: tanti worker
quanti i core meno uno, almeno uno) e `GetFileReader()` (`IO::AsyncFileReader`, con due thread suoi).

## Dipendenze

PUBLIC `CE_Config`, `CE_Define`, `CE_Events`, `CE_Native`, `CE_RHI`, `CE_Tools`, `CE_Types`, `CE_Utility`,
`CE_Vendor_ImGui`. PRIVATE `CE_Async`, `CE_IO`, stb, e le librerie di terze parti di ogni backend compilato (GLFW,
glad, i backend di ImGui). Le applicazioni ricevono Async e IO da `CE_Engine`.

---

← [README principale](../../../../README.md) · [Test del modulo](../../../../Engine/Tests/Runtime/Core/README.md)
