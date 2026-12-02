# CE_Events

I tipi degli eventi che l'engine fa passare dagli hub ai layer: tastiera, mouse, finestra, applicazione, render.

Umbrella: `<CelestialEngine/Events/Events.hpp>`.

## Contenuto

| Header | Eventi |
|--------|--------|
| `Events/I_Event.hpp` | La base: `GetEventType`, `GetName`, `IsInCategory`, `Consume` / `IsHandled`, `IsMutable`, `ToString`; `EventType` ed `EventCategory`. |
| `Events/KeyEvent.hpp` | `KeyPressedEvent` (con il conteggio delle ripetizioni), `KeyReleasedEvent`, `KeyTypedEvent`. |
| `Events/MouseEvent.hpp` | `MouseButtonPressedEvent`, `MouseButtonReleasedEvent`, `MouseMovedEvent`, `MouseDraggedEvent`, `MouseWheelScrolledEvent`. |
| `Events/WindowEvent.hpp` | `WindowResizeEvent`, `WindowCloseEvent`, `WindowFocusEvent`, `WindowCursorModeEvent`. |
| `Events/ApplicationEvent.hpp` | `AppTickEvent`, `AppUpdateEvent`, `AppRenderEvent`. |
| `Events/RenderEvent.hpp` | `VSyncEvent`. |
| `Events/GenericEvent.hpp` | `ErrorEvent` (codice e descrizione). |
| `Events/EventMacros.hpp` | `EVENT_CLASS_TYPE` ed `EVENT_CLASS_CATEGORY`, che scrivono i metodi di tipo e di categoria di un evento nuovo. |

## Regole d'uso

Un evento immutabile non si può consumare: `Consume` lo lascia non gestito, così arriva a tutti i layer.

## Dipendenze

PUBLIC `CE_Config`, `CE_Define`, `CE_Types` (codici tasto, modalità del cursore).

---

← [README principale](../../../../README.md) · [Test del modulo](../../../../Engine/Tests/Runtime/Events/README.md)
