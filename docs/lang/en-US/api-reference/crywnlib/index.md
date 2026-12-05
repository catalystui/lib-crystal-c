# CRYWNLIB

The desktop window module provides optional SDL3 and GLFW3 backends. Its public ABI does not use backend types.

**Headers:** `crywnlib.h`, `crywnlib.hpp`\
**C++ namespace:** `catalyst::window`\
**Library:** `crywn`\
**Dependencies:** CATALYST, CATTRLIB, CATMMLIB, private SDL 3.4.20 or GLFW 3.4

## Usage Notes

- Enable one of `CATALYST_CRYSTAL_BUILD_SDL3_WINDOW` or `CATALYST_CRYSTAL_BUILD_GLFW3_WINDOW` in the source build and link `Catalyst::crywn_static` or `Catalyst::crywn_shared`. These are desktop backends; mobile, native handle access, automatic waiting, positioning, and rendering are not part of this interface. On Linux, GLFW uses its configured X11 and/or Wayland platforms and their build prerequisites. Select `CATALYST_CRYSTAL_GLFW3_NULL` explicitly for headless verification; it cannot create visible desktop windows and is never an automatic fallback.
- Call init, free, and pump on the native host thread. Options select an owned dispatcher on that thread by default or borrow a live dispatcher associated with the same thread. Do not close or free an owned dispatcher yourself. Service dispatcher work with Core polling independently of the nonblocking native pump; cross-thread reporting operations wait for the host to service their request. Never block that host waiting for a thread whose work needs host progress. Crystal owns the selected backend’s event loop, ignores unsupported event kinds and windows, and must not share the same backend instance with another consumer. GLFW requires the platform main thread; Crystal checks subsequent calls against the thread already bound by a live window object, not against an OS main-thread query.
- Before free, quiesce users and exclude further access. Subscriber operations use Core's `void (CATMMLIB_POINTERW, CATMMLIB_POINTERW)` convention. A borrowed subscriber context must remain live; duplicate subscriptions invoke in order. Ordinary events receive the window pointer; Closing receives a borrowed `CRYWNLIB_WINDOW_CLOSING_ARGS`. Handlers return normally and do not submit window operations, recursively pump, free, or change subscriptions. Host-thread observers may read current visibility or closed state.
- The platform determines actual window behavior. A successful resize request does not mean geometry has changed yet; get the observed logical dimensions and monitor Resized. Visibility is distinct from minimization. Until creation and after teardown, visibility and hidden are both false. After teardown the logical window remains live until free.
- GLFW stages native close and resize callbacks until Crystal pumps events; it observes visibility changes by reading the native window attribute. Multiple changes before a pump may be combined, including a show followed by a hide that leaves visibility unchanged.
- Title input is valid, terminated UTF-8. Init copies the supplied title and the backend takes its own copy when applying a title. A title reader borrows backend-owned data only for the synchronous call and must not reenter Crystal or retain the pointer.

## Type summary

- [CRYWNLIB_WINDOW](#crywnlib_window)
- [CRYWNLIB_WINDOW_OPTIONS](#crywnlib_window_options)
- [CRYWNLIB_WINDOW_EVENT](#crywnlib_window_event)
- [CRYWNLIB_WINDOW_CLOSING_ARGS](#crywnlib_window_closing_args)
- [CRYWNLIB_WINDOW_TITLE_READER](#crywnlib_window_title_reader)

## Constant summary

- `CRYWNLIB_WINDOW_DEFAULT_WIDTH` / `CRYWNLIB_WINDOW_DEFAULT_HEIGHT`: 800 × 450 logical units.
- `CRYWNLIB_WINDOW_DEFAULT_TITLE`: `Catalyst Window`.
- `CRYWNLIB_WINDOW_DEFAULT_DISPATCHER_CAPACITY`: 64 queued invocations.
- `CRYWNLIB_WINDOW_EVENT_CREATED`, `CRYWNLIB_WINDOW_EVENT_RESIZED`, `CRYWNLIB_WINDOW_EVENT_SHOWN`, `CRYWNLIB_WINDOW_EVENT_HIDDEN`, `CRYWNLIB_WINDOW_EVENT_CLOSING`, `CRYWNLIB_WINDOW_EVENT_DISPOSING`, and `CRYWNLIB_WINDOW_EVENT_CLOSED` are the supported event selectors.

## Types

### CRYWNLIB_WINDOW

Opaque logical window. C++: `WINDOW`.

### CRYWNLIB_WINDOW_OPTIONS

Options consumed during logical initialization. C++: `WINDOW_OPTIONS`.

**dispatcher:** Optional borrowed dispatcher on the native host thread.\
**width**, **height:** Initial dimensions in logical units, each in `1..CATALYST_INT_MAX`.\
**title:** Readable, terminated UTF-8.\
**hidden**, **resizable**, **decorated:** Initial native window settings.

### CRYWNLIB_WINDOW_EVENT

Byte-sized selector for an event owned by a window. C++: `WINDOW_EVENT`.

### CRYWNLIB_WINDOW_CLOSING_ARGS

Borrowed request passed to Closing subscribers. C++: `WINDOW_CLOSING_ARGS`.

**window:** The live window associated with the request.\
**cancel:** Initialized false; a subscriber may set true but must not clear a cancellation.

### CRYWNLIB_WINDOW_TITLE_READER

`void (CATMMLIB_POINTERW, CATALYST_UTF8)` callback with a borrowed context and a terminated title. C++: `WINDOW_TITLE_READER`.

## Function summary

- [crywn_window_options_init](#crywn_window_options_init)
- [crywn_window_init](#crywn_window_init)
- [crywn_window_create](#crywn_window_create)
- [crywn_window_free](#crywn_window_free)
- [crywn_window_subscribe](#crywn_window_subscribe)
- [crywn_window_unsubscribe](#crywn_window_unsubscribe)
- [crywn_window_get_dispatcher](#crywn_window_get_dispatcher)
- [crywn_window_get_title](#crywn_window_get_title)
- [crywn_window_set_title](#crywn_window_set_title)
- [crywn_window_get_size](#crywn_window_get_size)
- [crywn_window_is_visible](#crywn_window_is_visible)
- [crywn_window_is_hidden](#crywn_window_is_hidden)
- [crywn_window_is_closed](#crywn_window_is_closed)
- [crywn_window_set_size](#crywn_window_set_size)
- [crywn_window_show](#crywn_window_show)
- [crywn_window_hide](#crywn_window_hide)
- [crywn_window_close](#crywn_window_close)
- [crywn_window_exit](#crywn_window_exit)
- [crywn_window_pump](#crywn_window_pump)

## Functions

### crywn_window_options_init

```c
void crywn_window_options_init(CRYWNLIB_WINDOW_OPTIONS* options);
```

Initialize writable options with defaults, selecting a window-owned dispatcher.

**Parameters:**

**options:** Writable options for options initialization; optional for window initialization.

### crywn_window_init

```c
CATALYST_RESULT crywn_window_init(CRYWNLIB_WINDOW** window, const CRYWNLIB_WINDOW_OPTIONS* options);
```

Initialize a logical window; a nonnull failed output is retained for host-thread free retry only.

**Parameters:**

**window:** Live logical window, not concurrently freed.\
**options:** Writable options for options initialization; optional for window initialization.

**Context:** `0x01`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82010100` | Invalid state | Not the native host thread. | — |
| `0x82010200` | Invalid state | Borrowed dispatcher belongs to another thread. | — |
| `0x81010301` | Invalid argument | Invalid dimensions in options. | 1 (argument index) |
| `0x90010400` | Buffer overflow | Title extent is not representable. | — |
| `0xSS0105DD` | Preserved dependency status | Window allocation failed. | Preserved dependency detail |
| `0xSS0106DD` | Preserved dependency status | Title allocation failed. | Preserved dependency detail |
| `0xSS0107DD` | Preserved dependency status | Process capture failed. | Preserved dependency detail |
| `0xSS0108DD` | Preserved dependency status | Thread capture failed. | Preserved dependency detail |
| `0xSS0109DD` | Preserved dependency status | Dispatcher creation failed. | Preserved dependency detail |
| `0xSS010ADD` | Preserved dependency status | Initialization cleanup failed; output permits free only. | Preserved dependency detail |
| `0x00010B00` | Success | Logical window initialized. | — |

### crywn_window_create

```c
CATALYST_RESULT crywn_window_create(CRYWNLIB_WINDOW* window);
```

Create the native window once; native creation failure permits retry.

**Parameters:**

**window:** Live logical window, not concurrently freed.

**Context:** `0x02`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82020100` | Invalid state | A callback or cleanup is active. | — |
| `0x82020200` | Invalid state | Already created or closed. | — |
| `0x8A020300` | Dependency failure | Native video or window creation failed. | — |
| `0x90020300` | Buffer overflow | Native window identifiers are exhausted. | — |
| `0xSS0203DD` | Preserved dependency status | Native window state storage could not be allocated or cleaned up. | Preserved dependency detail |
| `0x00020400` | Success | Native window created. | — |
| `0xSS02FFDD` | Preserved dependency status | Core Dispatcher submission failed. | Preserved dependency detail |

### crywn_window_free

```c
CATALYST_RESULT crywn_window_free(CRYWNLIB_WINDOW* window);
```

Forcibly close if live and release resources; a failed release is retryable only.

**Parameters:**

**window:** Live logical window, not concurrently freed.

**Context:** `0x03`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82030100` | Invalid state | Not the dispatcher thread. | — |
| `0x82030200` | Invalid state | Callback is active. | — |
| `0xSS0304DD` | Preserved dependency status | Event release failed. | Preserved dependency detail |
| `0xSS0305DD` | Preserved dependency status | Dispatcher closure failed. | Preserved dependency detail |
| `0xSS0306DD` | Preserved dependency status | Dispatcher release failed. | Preserved dependency detail |
| `0xSS0307DD` | Preserved dependency status | Thread capture release failed. | Preserved dependency detail |
| `0xSS0308DD` | Preserved dependency status | Process capture release failed. | Preserved dependency detail |
| `0xSS0309DD` | Preserved dependency status | Title release failed. | Preserved dependency detail |
| `0xSS030ADD` | Preserved dependency status | Logical allocation release failed. | Preserved dependency detail |
| `0x00030B00` | Success | Window released. | — |

### crywn_window_subscribe

```c
CATALYST_RESULT crywn_window_subscribe(CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_EVENT event, CATTRLIB_POINTERX operation, CATMMLIB_POINTERW context);
```

Subscribe an operation and borrowed context to a window-owned event on its associated thread.

**Parameters:**

**window:** Live logical window, not concurrently freed.\
**event:** Supported numeric event selector.\
**operation:** Live Core event operation.\
**context:** Borrowed callback context.

**Context:** `0x04`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82040100` | Invalid state | A callback or cleanup is active. | — |
| `0x81040201` | Invalid argument | Event is not supported. | 1 (argument index) |
| `0xSS0403DD` | Preserved dependency status | Core subscription failed. | Preserved dependency detail |
| `0x00040400` | Success | Subscriber appended. | — |
| `0xSS04FFDD` | Preserved dependency status | Core Dispatcher submission failed. | Preserved dependency detail |

### crywn_window_unsubscribe

```c
CATALYST_RESULT crywn_window_unsubscribe(CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_EVENT event, CATTRLIB_POINTERX operation, CATMMLIB_POINTERW context);
```

Unsubscribe the last matching operation and context from a window-owned event, with absence a successful no-op.

**Parameters:**

**window:** Live logical window, not concurrently freed.\
**event:** Supported numeric event selector.\
**operation:** Live Core event operation.\
**context:** Borrowed callback context.

**Context:** `0x05`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82050100` | Invalid state | A callback or cleanup is active. | — |
| `0x81050201` | Invalid argument | Event is not supported. | 1 (argument index) |
| `0x01050300` | Success, no operation | No matching subscriber. | — |
| `0x00050400` | Success | Matching subscriber removed. | — |
| `0xSS05FFDD` | Preserved dependency status | Core Dispatcher submission failed. | Preserved dependency detail |

### crywn_window_get_dispatcher

```c
CATTRLIB_DISPATCHER* crywn_window_get_dispatcher(const CRYWNLIB_WINDOW* window);
```

Borrow the associated dispatcher until window release without independently closing or freeing a window-owned dispatcher.

**Parameters:**

**window:** Live logical window, not concurrently freed.

**Returns:** A borrowed dispatcher.

### crywn_window_get_title

```c
CATALYST_RESULT crywn_window_get_title(const CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_TITLE_READER reader, CATMMLIB_POINTERW context);
```

Invoke the title reader only on successful retrieval.

**Parameters:**

**window:** Live logical window, not concurrently freed.\
**reader:** Live synchronous title callback.\
**context:** Borrowed callback context.

**Context:** `0x06`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82060100` | Invalid state | A callback or cleanup is active. | — |
| `0x82060300` | Invalid state | There is no created native window. | — |
| `0x8A060400` | Dependency failure | Native title retrieval failed. | — |
| `0x00060500` | Success | Reader invoked. | — |
| `0xSS06FFDD` | Preserved dependency status | Core Dispatcher submission failed. | Preserved dependency detail |

### crywn_window_set_title

```c
CATALYST_RESULT crywn_window_set_title(CRYWNLIB_WINDOW* window, CATALYST_UTF8 title);
```

Set the title from terminated UTF-8; retain no caller-owned title storage.

**Parameters:**

**window:** Live logical window, not concurrently freed.\
**title:** Readable, terminated UTF-8 retained only through the operation.

**Context:** `0x07`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82070100` | Invalid state | A callback or cleanup is active. | — |
| `0x82070300` | Invalid state | There is no created native window. | — |
| `0x8A070400` | Dependency failure | Native title request failed. | — |
| `0x00070500` | Success | Native title request accepted. | — |
| `0xSS07FFDD` | Preserved dependency status | Core Dispatcher submission failed. | Preserved dependency detail |

### crywn_window_get_size

```c
CATALYST_RESULT crywn_window_get_size(const CRYWNLIB_WINDOW* window, CATALYST_UINT* width, CATALYST_UINT* height);
```

Write both dimensions only on success.

**Parameters:**

**window:** Live logical window, not concurrently freed.\
**width:** Writable logical width for get; requested width for set.\
**height:** Distinct writable logical height for get; requested height for set.

**Context:** `0x08`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82080100` | Invalid state | A callback or cleanup is active. | — |
| `0x82080300` | Invalid state | There is no created native window. | — |
| `0x8A080400` | Dependency failure | Native size retrieval failed. | — |
| `0x00080500` | Success | Dimensions written. | — |
| `0xSS08FFDD` | Preserved dependency status | Core Dispatcher submission failed. | Preserved dependency detail |

### crywn_window_is_visible

```c
CATALYST_BOOL crywn_window_is_visible(const CRYWNLIB_WINDOW* window);
```

Determine on the host thread whether the created window is shown.

**Parameters:**

**window:** Live logical window, not concurrently freed.

**Returns:** True when the condition holds, otherwise false.

### crywn_window_is_hidden

```c
CATALYST_BOOL crywn_window_is_hidden(const CRYWNLIB_WINDOW* window);
```

Determine on the host thread whether the created window is hidden.

**Parameters:**

**window:** Live logical window, not concurrently freed.

**Returns:** True when the condition holds, otherwise false.

### crywn_window_is_closed

```c
CATALYST_BOOL crywn_window_is_closed(const CRYWNLIB_WINDOW* window);
```

Determine on the host thread whether the window has completed native teardown.

**Parameters:**

**window:** Live logical window, not concurrently freed.

**Returns:** True when the condition holds, otherwise false.

### crywn_window_set_size

```c
CATALYST_RESULT crywn_window_set_size(CRYWNLIB_WINDOW* window, CATALYST_UINT width, CATALYST_UINT height);
```

Request a native resize; observe actual dimensions separately.

**Parameters:**

**window:** Live logical window, not concurrently freed.\
**width:** Writable logical width for get; requested width for set.\
**height:** Distinct writable logical height for get; requested height for set.

**Context:** `0x09`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82090100` | Invalid state | A callback or cleanup is active. | — |
| `0x82090300` | Invalid state | There is no created native window. | — |
| `0x81090401` | Invalid argument | Width is out of range. | 1 (argument index) |
| `0x81090502` | Invalid argument | Height is out of range. | 2 (argument index) |
| `0x8A090600` | Dependency failure | Native geometry request failed. | — |
| `0x00090700` | Success | Native geometry request accepted. | — |
| `0xSS09FFDD` | Preserved dependency status | Core Dispatcher submission failed. | Preserved dependency detail |

### crywn_window_show

```c
CATALYST_RESULT crywn_window_show(CRYWNLIB_WINDOW* window);
```

Show a hidden window.

**Parameters:**

**window:** Live logical window, not concurrently freed.

**Context:** `0x0A`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x820A0100` | Invalid state | A callback or cleanup is active. | — |
| `0x820A0300` | Invalid state | There is no created native window. | — |
| `0x010A0400` | Success, no operation | Window is already shown. | — |
| `0x8A0A0500` | Dependency failure | Native visibility request failed. | — |
| `0x000A0600` | Success | Native visibility request accepted. | — |
| `0xSS0AFFDD` | Preserved dependency status | Core Dispatcher submission failed. | Preserved dependency detail |

### crywn_window_hide

```c
CATALYST_RESULT crywn_window_hide(CRYWNLIB_WINDOW* window);
```

Hide a shown window.

**Parameters:**

**window:** Live logical window, not concurrently freed.

**Context:** `0x0B`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x820B0100` | Invalid state | A callback or cleanup is active. | — |
| `0x820B0300` | Invalid state | There is no created native window. | — |
| `0x010B0400` | Success, no operation | Window is already hidden. | — |
| `0x8A0B0500` | Dependency failure | Native visibility request failed. | — |
| `0x000B0600` | Success | Native visibility request accepted. | — |
| `0xSS0BFFDD` | Preserved dependency status | Core Dispatcher submission failed. | Preserved dependency detail |

### crywn_window_close

```c
CATALYST_RESULT crywn_window_close(CRYWNLIB_WINDOW* window);
```

Notify Closing; if accepted, notify Disposing, destroy the native window, then notify Closed.

**Parameters:**

**window:** Live logical window, not concurrently freed.

**Context:** `0x0C`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x820C0100` | Invalid state | A callback or cleanup is active. | — |
| `0x820C0300` | Invalid state | There is no created native window. | — |
| `0x010C0200` | Success, no operation | Window is already closed. | — |
| `0x010C0400` | Success, no operation | Closing was cancelled. | — |
| `0x000C0500` | Success | Window closed. | — |
| `0xSS0CFFDD` | Preserved dependency status | Core Dispatcher submission failed. | Preserved dependency detail |

### crywn_window_exit

```c
CATALYST_RESULT crywn_window_exit(CRYWNLIB_WINDOW* window);
```

Skip Closing, notify Disposing, destroy the native window, then notify Closed.

**Parameters:**

**window:** Live logical window, not concurrently freed.

**Context:** `0x0D`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x820D0100` | Invalid state | A callback or cleanup is active. | — |
| `0x820D0300` | Invalid state | There is no created native window. | — |
| `0x010D0200` | Success, no operation | Window is already closed. | — |
| `0x000D0400` | Success | Window closed. | — |
| `0xSS0DFFDD` | Preserved dependency status | Core Dispatcher submission failed. | Preserved dependency detail |

### crywn_window_pump

```c
CATALYST_RESULT crywn_window_pump(void);
```

Consume up to 64 pending native events and return without sleeping. Pump regularly until done.

**Context:** `0x0E`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x820E0100` | Invalid state | Not the native host thread. | — |
| `0x820E0200` | Invalid state | A callback or native pump is active. | — |
| `0x010E0300` | Success, no operation | There are no live native windows. | — |
| `0xSS0E04DD` | Preserved dependency status | Closing a window from a native request failed. | Preserved dependency detail |
| `0x8A0E0600` | Dependency failure | The native event pump failed. | — |
| `0x000E0500` | Success | Native event batch serviced. | — |
