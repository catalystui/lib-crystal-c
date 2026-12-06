# CRYWNLIB

**Headers:** `crywnlib.h`, `crywnlib.hpp`\
**C++ namespace:** `catalyst::window`\
**Library:** `crywn_sdl3` or `crywn_glfw3`\
**Dependencies:** CATALYST, CATTRLIB, CATMMLIB, CRYDPLIB, private SDL 3.4.20 or GLFW 3.4

The [original window contract](../index.md) remains the design baseline. Draft backend builds do not establish full conformance to that contract.

On supported desktop platforms SDL3 builds by default. Link either `Catalyst::crywn_sdl3_static` or `Catalyst::crywn_sdl3_shared`. Disable this variant with `-DCATALYST_CRYSTAL_BUILD_SDL3_WINDOW=OFF`.

GLFW3 also builds by default on supported desktops. Link either `Catalyst::crywn_glfw3_static` or `Catalyst::crywn_glfw3_shared`. Disable this variant with `-DCATALYST_CRYSTAL_BUILD_GLFW3_WINDOW=OFF`. Choose one backend when linking an application.

The desktop backends synchronize the shared window-state snapshot with a Core monitor. A parent-provided or installed Core must include the monitor API. Scalar reads do not call the platform backend or dispatch to the host thread.

For GLFW3, a window already attached to a fullscreen monitor uses that monitor. Otherwise GLFW3 chooses the monitor with the greatest positive intersection area in desktop coordinates; equal positive areas keep the first monitor in GLFW's enumeration. The same selection is used for a display query and for fullscreen without an explicit display. An edge touch does not count, and no monitor is selected if there is no positive overlap or the platform cannot supply the window position. Cocoa uses desktop coordinates to calculate overlap and physical pixel dimensions to match the display snapshot.

When the associated thread calls [`crywn_window_wait`](#crywn_window_wait), it services native events and dispatcher work. A call from another thread sleeps without dispatching and wakes once native teardown is complete. Window closure remains observable by callers arriving after the wake. The `Closed` event still notifies subscribers on the associated thread; returning from an off-thread wait does not guarantee those callbacks have finished.

On both desktop backends, a native redraw, reposition, focus change, minimize, maximize, or restore notifies `Refresh` subscribers before the corresponding window event. State queries in a state-change callback see the published snapshot. A standalone GLFW refresh still notifies `Refresh`; a GLFW framebuffer redraw subsumes a standalone refresh queued for the same window in the same native event batch. A logical resize or show/hide notification alone does not imply `Refresh`.

When linking SDL3 on Windows, the scoped `crywn_window_get_native_handles` callback receives HWND, HINSTANCE, and HDC in that order. If an optional handle is unavailable, the count covers only the contiguous non-null prefix. The callback does not take ownership of these values; do not retain or release them.

### CRYWNLIB_SDL3_ATTENTION_MODE

Selects how SDL3 requests or cancels attention. The SDL3 CMake targets define `CRYWNLIB_SDL3_ATTENTION=1` for consumers; users of the SDL3 library without those targets must define it before including these headers. Do not define it when linking GLFW3.

<span data-heading-badge="CRYWNLIB_SDL3_ATTENTION" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CRYWNLIB_SDL3_ATTENTION to be defined"></span>

```c
typedef CATALYST_BYTE CRYWNLIB_SDL3_ATTENTION_MODE;
```

`CRYWNLIB_SDL3_ATTENTION_CANCEL` (`0x00`): Cancel a pending request.  
`CRYWNLIB_SDL3_ATTENTION_BRIEFLY` (`0x01`): Request attention briefly.  
`CRYWNLIB_SDL3_ATTENTION_UNTIL_FOCUSED` (`0x02`): Request attention until the window receives focus.  
**C++ equivalent:** `catalyst::window::SDL3_ATTENTION_MODE` with corresponding `SDL3_ATTENTION_*` constants.

### crywn_sdl3_window_request_attention

Request or cancel attention through SDL3 on the window's associated thread. An SDL3 video driver may not support attention requests. The common `crywn_window_request_attention` API is unchanged and continues to request attention until focused when using SDL3.

<span data-heading-badge="CRYWNLIB_SDL3_ATTENTION" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CRYWNLIB_SDL3_ATTENTION to be defined"></span>

```c
CATALYST_RESULT crywn_sdl3_window_request_attention(CRYWNLIB_WINDOW* window, CRYWNLIB_SDL3_ATTENTION_MODE mode);
```

**Parameters:**  
`window`: Live logical window, kept alive until the request returns. Call outside window callbacks. For a cross-thread request, the associated thread must process dispatcher work.  
`mode`: One of the [SDL3 attention modes](#crywnlib_sdl3_attention_mode).

**Context:** `0x2A`  
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x822A0100` | Invalid state | Reject request during a callback, release, or failed creation | — |
| `0x822A0300` | Invalid state | Require a live native window | — |
| `0x812A0401` | Invalid argument | Reject an unknown attention mode | Argument 1 (`mode`) |
| `0x862A0500` | System not supported | Native video driver declined the request | — |
| `0x002A0600` | Success | Native video driver accepted the request | — |
| `0xSS2AFFDD` | Preserved Core outcome | Dispatch the request to the associated thread | Core detail, if any |

**C++ equivalent:** `catalyst::window::sdl3_window_request_attention`.

### crywn_window_wait

```c
CATALYST_RESULT crywn_window_wait(CRYWNLIB_WINDOW* window);
```

Wait until native teardown. An already closed window succeeds without waiting. An initialized window whose native window has not yet been created reports invalid state. Do not call from a window callback.

**Parameters:**

- **window:** Live logical window. The caller must keep it alive until this call returns. The associated thread must continue processing events and dispatcher work for an off-thread wait to make progress.

**Context:** `0x0E`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x820E0100` | Invalid state | Reject wait during a callback, release, or failed creation on the associated thread | — |
| `0x820E0200` | Invalid state | Reject reentrant event processing | — |
| `0x820E0400` | Invalid state | Process a native close request | — |
| `0x010E0600` | Success, no operation | Observe a previously closed window on the associated thread | — |
| `0x820E0700` | Invalid state | Require native creation on the associated thread | — |
| `0x820E0900` | Invalid state | Poll dispatcher work | — |
| `0x890E0900` | Interrupted | Poll a closed dispatcher | — |
| `0xSS0E0ADD` | Preserved Core error | Wait for dispatcher work | Core error detail, if any |
| `0x000E0B00` | Success | Service the associated thread until closure | — |
| `0xSS0E0CDD` | Preserved Core error | Capture calling thread identity | Core error detail, if any |
| `0xSS0E0DDD` | Preserved Core error | Release temporary thread identity | Core error detail, if any |
| `0x010E0E00` | Success, no operation | Observe a previously closed window on another thread | — |
| `0x820E0F00` | Invalid state | Require native creation before a wait on another thread | — |
| `0xSS0E10DD` | Preserved Core error | Wait for the closure predicate | Core error detail, if any |
| `0x000E1100` | Success | Observe closure after waiting on another thread | — |
| `0x8A0E1600` | Dependency failure | Pump native backend events | — |

The following opt-in connector functions are available only when linking `Catalyst::crywn_glfw3_static` or `Catalyst::crywn_glfw3_shared`. They do not issue OpenGL drawing commands. Unless stated otherwise, call only on the native window's owning thread and outside window callbacks.

### crywn_glfw_window_create_opengl

```c
CATALYST_RESULT crywn_glfw_window_create_opengl(CRYWNLIB_WINDOW* window);
```

Create the native window and its GLFW-managed OpenGL context. Call instead of `crywn_window_create`; the default create path still requests no client API. On Apple Silicon macOS, requests an OpenGL 3.2 core profile as in NetCoreOLD’s experimental Cocoa connector. Elsewhere version and profile follow GLFW defaults. The context is not made current by creation.

**Parameters:**

- **window:** Uncreated window initialized on the owning thread. On failure no native OpenGL window is retained. Release the logical window with `crywn_window_free`.

**Context:** `0x1D`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x821D0100` | Invalid state | Reject callback, busy, releasing, or failed-create state | — |
| `0x821D0200` | Invalid state | Require an uncreated logical window | — |
| `0xSS1D03DD` | Preserved native or Core status | Create the GLFW window and context | Preserved detail |
| `0x001D0400` | Success | Publish the newly created window | — |
| `0x881D0500` | System not supported | Apply initial icons | — |
| `0x881D0600` | System not supported | Apply initial fullscreen mode | — |
| `0x821D0700` | Invalid state | Require the owning thread | — |

### crywn_glfw_opengl_make_current

```c
CATALYST_RESULT crywn_glfw_opengl_make_current(CRYWNLIB_WINDOW* window);
```

Bind the window’s OpenGL context for subsequent drawing on the owning thread.

**Parameters:**

- **window:** Live OpenGL window.

**Context:** `0x1E`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x821E0100` | Invalid state | Require an active OpenGL window and owning thread | — |
| `0x8A1E0200` | Dependency failure | Bind the GLFW context | — |
| `0x001E0300` | Success | Complete context binding | — |
| `0x821E0400` | Invalid state | Reject the owner operation during a context loan | — |

### crywn_glfw_opengl_get_framebuffer_size

```c
CATALYST_RESULT crywn_glfw_opengl_get_framebuffer_size(CRYWNLIB_WINDOW* window, CATALYST_UINT* width, CATALYST_UINT* height);
```

Retrieve framebuffer dimensions, which may differ from logical window dimensions. Either may be zero, for example while minimized.

**Parameters:**

- **window:** Live OpenGL window.
- **width:** Writable output for framebuffer width in pixels; unchanged on failure.
- **height:** Distinct writable output for framebuffer height in pixels; unchanged on failure.

**Context:** `0x1F`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x821F0100` | Invalid state | Require an active OpenGL window and owning thread | — |
| `0x8A1F0200` | Dependency failure | Query native framebuffer dimensions | — |
| `0x001F0300` | Success | Return the pixel dimensions | — |

### crywn_glfw_opengl_present

```c
CATALYST_RESULT crywn_glfw_opengl_present(CRYWNLIB_WINDOW* window);
```

Swap the OpenGL buffers for the window.

**Parameters:**

- **window:** Live OpenGL window whose context is current on the owning thread.

**Context:** `0x20`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82200100` | Invalid state | Require an active OpenGL window and owning thread | — |
| `0x8A200200` | Dependency failure | Swap the GLFW buffers | — |
| `0x00200300` | Success | Complete the buffer swap | — |
| `0x82200400` | Invalid state | Reject the owner operation during a context loan | — |

### crywn_glfw_opengl_set_vsync

```c
CATALYST_RESULT crywn_glfw_opengl_set_vsync(CRYWNLIB_WINDOW* window, CATALYST_BOOL enabled);
```

Make the window’s context current and request a swap interval. Driver and compositor policy may override the request; success does not certify refresh-rate synchronization.

**Parameters:**

- **window:** Live OpenGL window.
- **enabled:** True requests one refresh per swap; false requests no synchronization.

**Context:** `0x21`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82210100` | Invalid state | Require an active OpenGL window and owning thread | — |
| `0x8A210200` | Dependency failure | Bind the context | — |
| `0x8A210300` | Dependency failure | Request the swap interval | — |
| `0x00210400` | Success | Submit the swap interval request | — |
| `0x82210500` | Invalid state | Reject the owner operation during a context loan | — |

### crywn_glfw_opengl_get_time

```c
CATALYST_RESULT crywn_glfw_opengl_get_time(CATALYST_ULONG* ticks, CATALYST_ULONG* frequency);
```

Read the raw monotonic GLFW timer. Call while GLFW is initialized, with its lifetime synchronized by the caller. Tick origin is unspecified.

<span data-heading-badge="CATALYST_SUPPORTS_64BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_64BIT to be 1"></span>

**Parameters:**

- **ticks:** Writable output for the current tick value; unchanged on failure.
- **frequency:** Distinct writable output for nonzero ticks per second; unchanged on failure.

**Context:** `0x22`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x8A220100` | Dependency failure | Retrieve the timer frequency | — |
| `0x8A220200` | Dependency failure | Retrieve the timer value | — |
| `0x00220300` | Success | Return the timer value and frequency | — |

### crywn_glfw_opengl_pump

```c
CATALYST_RESULT crywn_glfw_opengl_pump(CRYWNLIB_WINDOW* window);
```

Service native events and the window’s dispatcher without waiting. Native close can destroy the context on this turn; after success, check `crywn_window_is_closed` before drawing. A closing subscriber can cancel native teardown to let the caller release renderer resources first.

**Parameters:**

- **window:** Live OpenGL window; retain the logical window until this call returns.

**Context:** `0x23`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82230100` | Invalid state | Require an active OpenGL window and owning thread | — |
| `0xSS2302DD` | Preserved event status | Pump native events | Preserved detail |
| `0x00230300` | Success | Observe closure while pumping events | — |
| `0xSS2304DD` | Preserved Core status | Poll dispatcher work | Preserved detail |
| `0x00230500` | Success | Complete the nonblocking turn | — |

### CRYWNLIB_GLFW_OPENGL_CONTEXT

On x86-64 Linux and Apple Silicon macOS with the GLFW backend, an opaque loan of one window's native OpenGL context to one designated render thread. Crystal owns the storage. The owner acquires before worker start and releases only after joining the worker; the worker alone accesses the handle between start and join. Do not change the worker's current context via other APIs during the loan.

On Apple Silicon macOS, the owning thread must be the native main thread. Cocoa event handlers can update the NSGL drawable even when the context is current on the worker. The caller must serialize owner operations that may touch the drawable (including event pumping, framebuffer queries, and visibility changes) with worker bind, OpenGL drawing, VSync, buffer swaps, and detach. Do not synchronously wait for the owner while holding that serialization gate.

The window owner continues to pump events and query framebuffer dimensions. Owner-side context binding, present, and VSync reject a borrowed context. A close request still invokes closing subscribers but cannot destroy the window during the loan (`0x010C0600` if uncancelled); exit (`0x820D0500`) and free (`0x82031100`) reject early teardown. Cancel a native close and signal the worker to stop; detach, join, release, then exit and free. If the worker cannot detach, the owner cannot force destruction through this contract.

```c
typedef struct CRYWNLIB_GLFW_OPENGL_CONTEXT CRYWNLIB_GLFW_OPENGL_CONTEXT;
```

**C++ equivalent:** `catalyst::window::GLFW_OPENGL_CONTEXT`

### crywn_glfw_opengl_context_acquire

```c
CATALYST_RESULT crywn_glfw_opengl_context_acquire(CRYWNLIB_WINDOW* window, CRYWNLIB_GLFW_OPENGL_CONTEXT** context);
```

Acquire on the owner thread before starting the worker. The owner’s current GLFW context is detached; prepare for that side effect before calling. Only one loan can be active per window.

**Parameters:**

- **window:** Live OpenGL window on its owning thread.
- **context:** Writable result pointer. Receives a borrowed handle on success or null on failure.

**Context:** `0x24`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82240100` | Invalid state | Require an active unborrowed OpenGL window | — |
| `0x8A240200` | Dependency failure | Detach the owner’s current context | — |
| `0x00240300` | Success | Publish the loan handle | — |


### crywn_glfw_opengl_context_bind

```c
CATALYST_RESULT crywn_glfw_opengl_context_bind(CRYWNLIB_GLFW_OPENGL_CONTEXT* context);
```

Bind the borrowed native context on the designated render thread. The worker must keep this GLFW context current before setting the swap interval or presenting.

**Parameters:**

- **context:** Active loan handle, not already bound.

**Context:** `0x25`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82250100` | Invalid state | Reject a second bind without detaching | — |
| `0x8A250200` | Dependency failure | Bind the native context | — |
| `0x00250300` | Success | Bind the context on the render thread | — |


### CRYWNLIB_GLFW_OPENGL_PROC

A native function pointer with its signature erased. Cast it to the entry point's exact native signature and calling convention before invoking it. The resolved pointer is borrowed for the originating bound context and must not be used after detach. Different contexts can resolve different pointers.

```c
typedef void (*CRYWNLIB_GLFW_OPENGL_PROC)(void);
```

**C++ equivalent:** `catalyst::window::GLFW_OPENGL_PROC`.

### CRYWNLIB_GLFW_OPENGL_DIAGNOSTIC_PROC

A byte selector for GL diagnostic proc lookup. Crystal accepts only the named selector values; the caller supplies no string.

```c
typedef CATALYST_BYTE CRYWNLIB_GLFW_OPENGL_DIAGNOSTIC_PROC;
```

`CRYWNLIB_GLFW_OPENGL_PROC_GET_INTEGER` (`0x01`): `glGetIntegerv`.  
`CRYWNLIB_GLFW_OPENGL_PROC_ENABLE` (`0x02`): `glEnable`.  
`CRYWNLIB_GLFW_OPENGL_PROC_CHECK_FRAMEBUFFER_STATUS` (`0x03`): `glCheckFramebufferStatus`.  
`CRYWNLIB_GLFW_OPENGL_PROC_DEBUG_MESSAGE_CALLBACK` (`0x04`): `glDebugMessageCallback`.  
`CRYWNLIB_GLFW_OPENGL_PROC_DEBUG_MESSAGE_CONTROL` (`0x05`): `glDebugMessageControl`.  
`CRYWNLIB_GLFW_OPENGL_PROC_DEBUG_MESSAGE_CALLBACK_ARB` (`0x06`): `glDebugMessageCallbackARB`.  
`CRYWNLIB_GLFW_OPENGL_PROC_DEBUG_MESSAGE_CONTROL_ARB` (`0x07`): `glDebugMessageControlARB`.  
`CRYWNLIB_GLFW_OPENGL_PROC_DISABLE` (`0x08`): `glDisable`.  
**C++ equivalent:** `catalyst::window::GLFW_OPENGL_DIAGNOSTIC_PROC` and corresponding `GLFW_OPENGL_PROC_*` constants.

### CRYWNLIB_GLFW_OPENGL_DEBUG_EXTENSION

A byte selector for a GL extension used by diagnostics.

```c
typedef CATALYST_BYTE CRYWNLIB_GLFW_OPENGL_DEBUG_EXTENSION;
```

`CRYWNLIB_GLFW_OPENGL_EXTENSION_KHR_DEBUG` (`0x01`): `GL_KHR_debug`.  
`CRYWNLIB_GLFW_OPENGL_EXTENSION_ARB_DEBUG_OUTPUT` (`0x02`): `GL_ARB_debug_output`.  
`CRYWNLIB_GLFW_OPENGL_EXTENSION_ARB_FRAMEBUFFER_OBJECT` (`0x03`): `GL_ARB_framebuffer_object`.  
**C++ equivalent:** `catalyst::window::GLFW_OPENGL_DEBUG_EXTENSION` and corresponding `GLFW_OPENGL_EXTENSION_*` constants.

### crywn_glfw_opengl_get_diagnostic_proc

Resolves a fixed proc with GLFW on the thread that bound the borrowed context. This does not check whether an extension or core version supports the proc and does not call any GL entry point.

```c
CRYWNLIB_GLFW_OPENGL_PROC crywn_glfw_opengl_get_diagnostic_proc(CRYWNLIB_GLFW_OPENGL_CONTEXT* context, CRYWNLIB_GLFW_OPENGL_DIAGNOSTIC_PROC selector);
```

**Parameters:**  
`context`: Live borrowed context; use only on its render thread. When bound, this context must be current on that thread.  
`selector`: A [diagnostic proc selector](#crywnlib_glfw_opengl_diagnostic_proc).

**Returns:** Borrowed native function pointer, or null if unbound, unresolved, or the selector is unknown.

**See Also:** [crywn_glfw_opengl_has_debug_extension](#crywn_glfw_opengl_has_debug_extension).  
**C++ equivalent:** `catalyst::window::glfw_opengl_get_diagnostic_proc`.

### crywn_glfw_opengl_has_debug_extension

Queries a fixed extension with GLFW without changing diagnostic state. A core OpenGL feature can exist even if it is not advertised as an extension.

```c
CATALYST_BOOL crywn_glfw_opengl_has_debug_extension(CRYWNLIB_GLFW_OPENGL_CONTEXT* context, CRYWNLIB_GLFW_OPENGL_DEBUG_EXTENSION selector);
```

**Parameters:**  
`context`: Live borrowed context; use only on its render thread. When bound, this context must be current on that thread.  
`selector`: A [debug extension selector](#crywnlib_glfw_opengl_debug_extension).

**Returns:** True if the current context advertises the extension; false if unbound, unavailable, or the selector is unknown.

**See Also:** [crywn_glfw_opengl_get_diagnostic_proc](#crywn_glfw_opengl_get_diagnostic_proc).  
**C++ equivalent:** `catalyst::window::glfw_opengl_has_debug_extension`.

### crywn_glfw_opengl_context_set_vsync

```c
CATALYST_RESULT crywn_glfw_opengl_context_set_vsync(CRYWNLIB_GLFW_OPENGL_CONTEXT* context, CATALYST_BOOL enabled);
```

Set the swap interval for the bound rendering context. Success indicates the request was accepted, not that the platform honors it.

**Parameters:**

- **context:** Active loan handle bound on the designated render thread.
- **enabled:** True requests one refresh per swap; false requests no synchronization.

**Context:** `0x26`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82260100` | Invalid state | Require a bound render context | — |
| `0x8A260200` | Dependency failure | Request the GLFW swap interval | — |
| `0x00260300` | Success | Submit the interval request | — |


### crywn_glfw_opengl_context_present

```c
CATALYST_RESULT crywn_glfw_opengl_context_present(CRYWNLIB_GLFW_OPENGL_CONTEXT* context);
```

Swap buffers from the designated render thread with the borrowed context current.

**Parameters:**

- **context:** Active loan handle bound on the designated render thread.

**Context:** `0x27`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82270100` | Invalid state | Require a bound render context | — |
| `0x8A270200` | Dependency failure | Swap GLFW buffers | — |
| `0x00270300` | Success | Complete the buffer swap | — |


### crywn_glfw_opengl_context_detach

```c
CATALYST_RESULT crywn_glfw_opengl_context_detach(CRYWNLIB_GLFW_OPENGL_CONTEXT* context);
```

Detach before the designated render thread exits. On failure the loan is still marked bound; the worker may retry while it owns the context.

**Parameters:**

- **context:** Active loan handle; detach only from its designated render thread.

**Context:** `0x28`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x01280100` | Success, no operation | Skip detaching an unbound context | — |
| `0x8A280200` | Dependency failure | Detach the native context | — |
| `0x00280300` | Success | Clear the bound state | — |


### crywn_glfw_opengl_context_release

```c
CATALYST_RESULT crywn_glfw_opengl_context_release(CRYWNLIB_WINDOW* window, CRYWNLIB_GLFW_OPENGL_CONTEXT* context);
```

Return the loan only after the worker has stopped and been joined, or if it was never started. A still-bound loan is not released. Successful release invalidates the handle.

**Parameters:**

- **window:** Live OpenGL window on its owning thread.
- **context:** Active loan obtained from the window.

**Context:** `0x29`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82290100` | Invalid state | Require an active loan on the owning thread | — |
| `0x81290201` | Invalid argument | Match the handle to the window | Argument 1 |
| `0x82290300` | Invalid state | Require a detached context | — |
| `0x00290400` | Success | End the loan | — |
