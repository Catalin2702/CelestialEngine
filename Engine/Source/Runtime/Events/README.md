# CE_Events

The event types the engine passes from the hubs to the layers: keyboard, mouse, window, application, render.

Umbrella: `<CelestialEngine/Events/Events.hpp>`.

## Contents

| Header | Events |
|--------|--------|
| `Events/I_Event.hpp` | The base: `GetEventType`, `GetName`, `IsInCategory`, `Consume` / `IsHandled`, `IsMutable`, `ToString`; `EventType` and `EventCategory`. |
| `Events/KeyEvent.hpp` | `KeyPressedEvent` (with its repeat count), `KeyReleasedEvent`, `KeyTypedEvent`. |
| `Events/MouseEvent.hpp` | `MouseButtonPressedEvent`, `MouseButtonReleasedEvent`, `MouseMovedEvent`, `MouseDraggedEvent`, `MouseWheelScrolledEvent`. |
| `Events/WindowEvent.hpp` | `WindowResizeEvent`, `WindowCloseEvent`, `WindowFocusEvent`, `WindowCursorModeEvent`. |
| `Events/ApplicationEvent.hpp` | `AppTickEvent`, `AppUpdateEvent`, `AppRenderEvent`. |
| `Events/RenderEvent.hpp` | `VSyncEvent`. |
| `Events/GenericEvent.hpp` | `ErrorEvent` (code and description). |
| `Events/EventMacros.hpp` | `EVENT_CLASS_TYPE` and `EVENT_CLASS_CATEGORY`, which write a new event's type and category methods. |

## Usage rules

An immutable event cannot be consumed: `Consume` leaves it unhandled, so it reaches every layer.

## Dependencies

PUBLIC `CE_Config`, `CE_Define`, `CE_Types` (key codes, cursor modes).

---

← [Main README](../../../../README.md) · [Module tests](../../../../Engine/Tests/Runtime/Events/README.md)

<br><br>
