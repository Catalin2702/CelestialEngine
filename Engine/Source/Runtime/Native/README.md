# CE_Native

The thin layer over the operating system, for what the cross-platform libraries do not cover. `CE_Native` is an
`INTERFACE` target that brings the part for the platform being built.

## Platforms

- **Apple** (`Native/Platforms/Apple/`, library `CE_Apple`, umbrella `Native/Platforms/Apple/Apple.hpp`): AppKit,
  MetalKit and QuartzCore wrappers written with metal-cpp:
  - `NsApplicationDelegate`, `NsWindowEventDispatcher`, `NsViewEventDispatcher`, `NsWindowColorSpace` (AppKit);
  - `MtkViewDelegate` (MetalKit), `CaMetalDisplayLinkDelegate` (QuartzCore), `NsAutoreleasePool` (Foundation);
  - `ViewDisplayLink` (`Native/Platforms/Apple/QuartzCore/`), the one Objective-C++ file, compiled with ARC
    (`-fobjc-arc` on that source only: the metal-cpp files manage retain/release by hand). A `CADisplayLink` made by an
    `NSView` (macOS 14), so it follows the window from one screen to another, running on a run loop of its own thread;
    `WaitForNextFrame(timeout)` blocks until the next refresh and returns its `DisplayLinkFrame` (vsync and next vsync,
    on the `CACurrentMediaTime` clock, `Now()`), or nothing when the timeout runs out - the link is silent while the
    window is hidden or minimised. `SetPaused` stops the ticks, `TimeIntoFrame(frame, fraction)` (`constexpr`) is the
    instant a fraction of the way through the refresh. The header is plain C++ (pimpl): `GlfwWindow.cpp` includes it.

  `CE_Apple` also compiles metal-cpp's implementation (`NS_PRIVATE_IMPLEMENTATION`): it is the only library that does,
  and every Metal call in the engine links against it.
- **Windows** (`Native/Platforms/Windows/DllSearchBootstrap.cpp`): teaches the executable where to look for the
  modules' DLLs. It is in no library: `ce_enable_dll_bootstrap` compiles it into each executable.

## Usage rules

The dispatchers forward the native callbacks to a `Utility::Dispatcher`: they never read the native objects they get.

## Dependencies

`CE_Apple`: PUBLIC `CE_Config`, `CE_Define`, `CE_Utility`, metal-cpp; PRIVATE `CE_Internal`. No ImGui, no `CE_Tools`.

---

← [Main README](../../../../README.md) · [Module tests](../../../../Engine/Tests/Runtime/Native/README.md)

<br><br>
