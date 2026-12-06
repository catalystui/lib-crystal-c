# CRYWNLIB

**Headers:** `crywnlib.h`, `crywnlib.hpp`\
**C++ namespace:** `catalyst::window`\
**Library:** `crywn_sdl3` or `crywn_glfw3`\
**Dependencies:** CATALYST, CATTRLIB, CATMMLIB, CRYDPLIB, private SDL 3.4.20 or GLFW 3.4

The [original window contract](../index.md) remains the design baseline. Draft backend builds do not establish full conformance to that contract.

On supported desktop platforms SDL3 builds by default. Link either `Catalyst::crywn_sdl3_static` or `Catalyst::crywn_sdl3_shared`. Disable this variant with `-DCATALYST_CRYSTAL_BUILD_SDL3_WINDOW=OFF`.

GLFW3 also builds by default on supported desktops. Link either `Catalyst::crywn_glfw3_static` or `Catalyst::crywn_glfw3_shared`. Disable this variant with `-DCATALYST_CRYSTAL_BUILD_GLFW3_WINDOW=OFF`. Choose one backend when linking an application.

The desktop backends synchronize the shared window-state snapshot with a Core monitor. A parent-provided or installed Core must include the monitor API. Scalar reads do not call the platform backend or dispatch to the host thread.

When the associated thread calls [`crywn_window_wait`](#crywn_window_wait), it services native events and dispatcher work. A call from another thread sleeps without dispatching and wakes once native teardown is complete. Window closure remains observable by callers arriving after the wake. The `Closed` event still notifies subscribers on the associated thread; returning from an off-thread wait does not guarantee those callbacks have finished.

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

Create the native window and its GLFW-managed OpenGL context. Call instead of `crywn_window_create`; the default create path still requests no client API. Version and profile follow GLFW defaults. The context is not made current by creation.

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
