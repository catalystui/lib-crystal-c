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
