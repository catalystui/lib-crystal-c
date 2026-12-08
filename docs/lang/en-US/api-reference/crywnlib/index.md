# CRYWNLIB

Portable logical windows, native event delivery and synchronous thread-affine window operations.

**C Header:** `crywnlib.h`\
**C++ Header:** `crywnlib.hpp`\
**Namespace:** `catalyst::window`\
**Library:** `CRYWNLIB.GLFW`\
**Dependencies:** Core CATTRLIB and CATMMLIB, Crystal CRYDPLIB, and GLFW 3.4.

## Usage Notes

The headers require 16-bit and 32-bit Catalyst integers and double precision. Enable `CATALYST_CRYSTAL_BUILD_GLFW_WINDOW` and provide GLFW 3.4 as the CMake target `glfw` or an installed package. Link `Catalyst::crywn_glfw3_static` or `Catalyst::crywn_glfw3_shared`.

Each window owns its logical and native window resources, copied title and icons, native handle array, display snapshot, event collections, and temporary operation arguments. Null options select defaults. A null options dispatcher selects an owned dispatcher with capacity 64 on a capture of the calling process and thread; Crystal releases these captures and the dispatcher at free without terminating the thread. An explicitly supplied dispatcher is borrowed, remains live through free, and is not closed or released by Crystal. Native thread requirements still apply, including Darwin's main-thread requirement. The dispatcher getter borrows the associated dispatcher until free; do not independently close, free, or replace a window-owned dispatcher.

Window operations synchronize access to established state. Native operations and event subscription changes use synchronous Core Dispatcher submissions, which execute directly on the associated thread or queue from other threads. Report dispatch failures separately from operation results; direct submissions do not raise Dispatcher lifecycle events. The associated thread must continue servicing native events and dispatcher work, including during passive polling. Scalar getters return synchronized established state without dispatch. Unless stated otherwise, native operations require a created window and distinct writable outputs. Init copies title and icon input, and setters copy or consume input within the call without retaining caller storage; fullscreen display input remains live through the call. Subscriber contexts are borrowed until unsubscribed and outstanding callbacks finish. Caller-owned dependencies, inputs and contexts are not freed by Crystal.

Title, native handle and display readers run synchronously on the associated thread and receive read-only window-owned storage valid only during the callback; do not retain or free that storage or reenter the window or dispatcher from a reader. Native handles remain subject to native lifetime and affinity requirements. A reader is called once on successful retrieval, including a valid partial display snapshot; ordinary absence supplies null (and zero count for handles), and failed retrieval does not invoke the reader. The reader context is borrowed through the call. No property retrieval transfers ownership or requires a caller allocation.

Events are private to the window; subscribe and unsubscribe use numeric event identifiers and Core's operation/context convention. Duplicate subscriptions are allowed and unsubscription removes the last matching pair. Unsubscribing an absent pair is a successful no-op. Subscription mutation from an active event callback is invalid; a cross-thread request is serialized after invocation. Interacted remains reserved. Ordinary events receive the window pointer; errored and closing receive their argument records, borrowed during invocation. Closing subscribers may set cancellation but never clear it. Subscribers return normally and must not free the window, wait for its closure, or block its associated thread waiting on another thread that needs window progress.

Disposing precedes native teardown, closed follows teardown, and the logical window remains live until free. Wait on the associated thread services events and work until closure; on another thread it waits for closure without servicing the associated thread. Neither wait nor free may be called from window callbacks. The caller establishes quiescence before free on the associated thread, including completion of submitted window operations and callbacks, and prevents new access. Free forcibly closes a still-created window without a cancellable closing event, then releases owned resources; failure permits cleanup retry only. No additional window-property cleanup is required.

Use the GLFW main thread as the associated native thread. The passive pump checks pending work, polls native events, and sleeps in a finite GLFW event wait. Submissions to an owned dispatcher post an empty GLFW event. A borrowed dispatcher retains its own subscriptions. Its passive wait uses a 50 ms timeout when no native event arrives. Scheduling and callbacks can add latency. A positive interval waits on the Core dispatcher for work up to the requested interval in milliseconds. The unlimited setting polls without sleeping.

Once closure is published, queued operations requiring a live window report interruption. The owner continues servicing previously admitted window requests before its wait returns. The caller keeps a borrowed dispatcher live and continues servicing other windows that use it. A successful wait from another thread observes closure. Free requires the quiescence described above.

GLFW delivers window positions and sizes in desktop coordinate units. A windowed display query selects the monitor with the greatest positive overlap, using enumeration order for ties. Fullscreen uses the attached monitor. A display snapshot is matched by its desktop origin. The native reader lends one platform window handle: Cocoa window object, Win32 HWND, X11 Window, or Wayland surface.

The four Result bytes are status, context, operation, and detail. In the tables, `SS` and `DD` denote the dependency's applicable status and detail. GLFW error sites return the low byte of the GLFW error in detail. Out-of-memory maps to allocation failed, unavailable capabilities to system not supported, unimplemented features to not implemented, and missing initialization or context to invalid state. Other native errors report dependency failure. Failed getters leave outputs unspecified and failed scoped reads do not call the reader. Ordinary absence calls the reader with null.

## Summary

| Type | Purpose |
| --- | --- |
| [CRYWNLIB_WINDOW](#crywnlib_window) | Opaque logical window |
| [CRYWNLIB_WINDOW_FULLSCREEN_MODE](#crywnlib_window_fullscreen_mode) | Windowed, borderless or fullscreen mode |
| [CRYWNLIB_WINDOW_ICON](#crywnlib_window_icon) | RGBA image input |
| [CRYWNLIB_WINDOW_OPTIONS](#crywnlib_window_options) | Construction options |
| [CRYWNLIB_WINDOW_EVENT](#crywnlib_window_event) | Event identifier |
| [CRYWNLIB_WINDOW_ERROR_ARGS](#crywnlib_window_error_args) | Failed operation and window |
| [CRYWNLIB_WINDOW_CLOSING_ARGS](#crywnlib_window_closing_args) | Cancellable close notification |
| [CRYWNLIB_WINDOW_TITLE_READER](#crywnlib_window_title_reader) | Scoped UTF-8 reader |
| [CRYWNLIB_WINDOW_NATIVE_HANDLES_READER](#crywnlib_window_native_handles_reader) | Scoped platform handle reader |
| [CRYWNLIB_WINDOW_DISPLAY_READER](#crywnlib_window_display_reader) | Scoped display reader |

| Function | Purpose |
| --- | --- |
| [`crywn_window_options_init`](#crywn_window_options_init) | Initialize writable options with defaults, selecting a window-owned dispatcher. |
| [`crywn_window_init`](#crywn_window_init) | Allocate a logical window and its resources, using defaults for null options and owning a dispatcher on the calling thread unless one is supplied; failure outputs null unless cleanup fails (free only). |
| [`crywn_window_create`](#crywn_window_create) | Create the native window on its associated thread and raise created before processing window events; failure permits free only. |
| [`crywn_window_free`](#crywn_window_free) | Release the window and all owned resources on its associated thread after users finish, forcing native closure if necessary; failure retains the pointer for cleanup retry only. |
| [`crywn_window_subscribe`](#crywn_window_subscribe) | Subscribe an operation and borrowed context to a window-owned event on its associated thread. |
| [`crywn_window_unsubscribe`](#crywn_window_unsubscribe) | Unsubscribe the last matching operation and context from a window-owned event, with absence a successful no-op. |
| [`crywn_window_get_dispatcher`](#crywn_window_get_dispatcher) | Borrow the associated dispatcher until window release without independently closing or freeing a window-owned dispatcher. |
| [`crywn_window_get_native_handles`](#crywn_window_get_native_handles) | Read window-owned native handles, primary first, within a scoped callback receiving null and zero count without a native window. |
| [`crywn_window_get_poll_rate`](#crywn_window_get_poll_rate) | Retrieve the polling interval: zero is passive, positive values are milliseconds, CATALYST_USHORT_MAX is unlimited. |
| [`crywn_window_set_poll_rate`](#crywn_window_set_poll_rate) | Set the polling rate; see crywn_window_get_poll_rate. |
| [`crywn_window_get_display`](#crywn_window_get_display) | Read a window-owned display snapshot within a scoped callback receiving null for ordinary absence. |
| [`crywn_window_get_title`](#crywn_window_get_title) | Read the window-owned terminated UTF-8 title within a scoped callback. |
| [`crywn_window_set_title`](#crywn_window_set_title) | Set the title from terminated UTF-8; retain no caller-owned title storage. |
| [`crywn_window_get_position`](#crywn_window_get_position) | Retrieve the position relative to the top-left of the primary display, in desktop coordinate units. |
| [`crywn_window_get_size`](#crywn_window_get_size) | Retrieve current window dimensions. |
| [`crywn_window_get_size_limits`](#crywn_window_get_size_limits) | Retrieve minimum and maximum window dimensions. |
| [`crywn_window_get_fullscreen_mode`](#crywn_window_get_fullscreen_mode) | Retrieve the current fullscreen mode. |
| [`crywn_window_is_resizable`](#crywn_window_is_resizable) | Determine whether the user can resize the window. |
| [`crywn_window_is_decorated`](#crywn_window_is_decorated) | Determine whether the window has system decorations. |
| [`crywn_window_is_focused`](#crywn_window_is_focused) | Determine whether the window has input focus. |
| [`crywn_window_is_unfocused`](#crywn_window_is_unfocused) | Determine whether the window lacks input focus. |
| [`crywn_window_is_minimized`](#crywn_window_is_minimized) | Determine whether the window is minimized. |
| [`crywn_window_is_maximized`](#crywn_window_is_maximized) | Determine whether the window is maximized. |
| [`crywn_window_is_visible`](#crywn_window_is_visible) | Determine whether the window is shown, distinct from minimization. |
| [`crywn_window_is_hidden`](#crywn_window_is_hidden) | Determine whether the window is hidden, distinct from minimization. |
| [`crywn_window_is_closed`](#crywn_window_is_closed) | Determine whether native teardown has completed; valid until free. |
| [`crywn_window_set_position`](#crywn_window_set_position) | Set position relative to the top-left of the primary display, in desktop coordinate units. |
| [`crywn_window_set_size`](#crywn_window_set_size) | Set the window dimensions. |
| [`crywn_window_set_size_limits`](#crywn_window_set_size_limits) | Set minimum and maximum window dimensions. |
| [`crywn_window_set_fullscreen`](#crywn_window_set_fullscreen) | Set fullscreen mode with a live snapshot (null selects the current display) and dimensions (zero selects display defaults). |
| [`crywn_window_set_icons`](#crywn_window_set_icons) | Set icons from readable RGBA data without retaining caller storage; null icons are allowed when count is zero. |
| [`crywn_window_request_focus`](#crywn_window_request_focus) | Request input focus; system policy may deny the request. |
| [`crywn_window_request_attention`](#crywn_window_request_attention) | Request the user's attention. |
| [`crywn_window_minimize`](#crywn_window_minimize) | Minimize the window. |
| [`crywn_window_maximize`](#crywn_window_maximize) | Maximize the window. |
| [`crywn_window_restore`](#crywn_window_restore) | Restore a minimized or maximized window. |
| [`crywn_window_show`](#crywn_window_show) | Show a hidden window. |
| [`crywn_window_hide`](#crywn_window_hide) | Hide a shown window. |
| [`crywn_window_close`](#crywn_window_close) | Request native closure, allowing closing subscribers to cancel where supported. |
| [`crywn_window_exit`](#crywn_window_exit) | Close the native window without invoking closing; retain the logical window until free. |
| [`crywn_window_wait`](#crywn_window_wait) | Wait for closure, servicing native events and dispatcher work on the owning thread or waiting for completion on another thread; invalid from callbacks. |

## Types and constants

`CRYWNLIB_API` annotates public declarations for shared-library export and import. C++ equivalents are available in `catalyst::window` with the `CRYWNLIB_` prefix removed.

### CRYWNLIB_WINDOW

A logical, interactive, visual or graphical window into the system.

```c
typedef struct CRYWNLIB_WINDOW CRYWNLIB_WINDOW;
```

### CRYWNLIB_WINDOW_FULLSCREEN_MODE

The fullscreen mode of a window.

```c
typedef CATALYST_BYTE CRYWNLIB_WINDOW_FULLSCREEN_MODE;
```

### CRYWNLIB_WINDOW_ICON

An icon for a window; pixels contain width * height consecutive RGBA byte tuples; size is the readable byte extent.

```c
typedef struct CRYWNLIB_WINDOW_ICON {
    CATALYST_UINT width;
    CATALYST_UINT height;
    const CATALYST_BYTE* pixels;
    CATALYST_NUINT size;
} CRYWNLIB_WINDOW_ICON;
```

### CRYWNLIB_WINDOW_OPTIONS

Initialize this record with `crywn_window_options_init` before overriding fields. `dispatcher` selects a borrowed dispatcher or null for an owned dispatcher. `width` and `height` default to 800 and 450. `title` defaults to the terminated UTF-8 text “Catalyst Window”. `hidden` defaults to false. `resizable` and `decorated` default to true. `fullscreen_mode` defaults to windowed. `poll_rate` defaults to passive. `icons` and `icon_count` default to null and zero.

```c
typedef struct CRYWNLIB_WINDOW_OPTIONS {
    CATTRLIB_DISPATCHER* dispatcher;
    CATALYST_UINT width;
    CATALYST_UINT height;
    CATALYST_UTF8 title;
    CATALYST_BOOL hidden;
    CATALYST_BOOL resizable;
    CATALYST_BOOL decorated;
    CRYWNLIB_WINDOW_FULLSCREEN_MODE fullscreen_mode;
    CATALYST_USHORT poll_rate;
    const CRYWNLIB_WINDOW_ICON* icons;
    CATALYST_NUINT icon_count;
} CRYWNLIB_WINDOW_OPTIONS;
```

### CRYWNLIB_WINDOW_EVENT

Identifies an event owned by a window; interacted is reserved until its payload is defined.

```c
typedef CATALYST_BYTE CRYWNLIB_WINDOW_EVENT;
```

### CRYWNLIB_WINDOW_ERROR_ARGS

Arguments passed to errored subscribers.

```c
typedef struct CRYWNLIB_WINDOW_ERROR_ARGS {
    CRYWNLIB_WINDOW* window;
    CATALYST_RESULT result;
} CRYWNLIB_WINDOW_ERROR_ARGS;
```

### CRYWNLIB_WINDOW_CLOSING_ARGS

Arguments passed to closing subscribers, who may set cancel to true but never clear it.

```c
typedef struct CRYWNLIB_WINDOW_CLOSING_ARGS {
    CRYWNLIB_WINDOW* window;
    CATALYST_BOOL cancel;
} CRYWNLIB_WINDOW_CLOSING_ARGS;
```

### CRYWNLIB_WINDOW_TITLE_READER

Receives window-owned terminated UTF-8 valid for the duration of the callback.

```c
typedef void (*CRYWNLIB_WINDOW_TITLE_READER)(CATMMLIB_POINTERW context, CATALYST_UTF8 title);
```

### CRYWNLIB_WINDOW_NATIVE_HANDLES_READER

Receives window-owned native handle values valid for the duration of the callback.

```c
typedef void (*CRYWNLIB_WINDOW_NATIVE_HANDLES_READER)(CATMMLIB_POINTERW context, const CATALYST_NINT* handles, CATALYST_NUINT count);
```

### CRYWNLIB_WINDOW_DISPLAY_READER

Receives a window-owned display snapshot or null for ordinary absence.

```c
typedef void (*CRYWNLIB_WINDOW_DISPLAY_READER)(CATMMLIB_POINTERW context, const CRYDPLIB_DISPLAY* display);
```

| Constant | Value |
| --- | --- |
| `CRYWNLIB_WINDOW_FULLSCREEN_MODE_WINDOWED` | `0x00` |
| `CRYWNLIB_WINDOW_FULLSCREEN_MODE_BORDERLESS` | `0x01` |
| `CRYWNLIB_WINDOW_FULLSCREEN_MODE_FULLSCREEN` | `0x02` |
| `CRYWNLIB_WINDOW_DEFAULT_WIDTH` | `800` |
| `CRYWNLIB_WINDOW_DEFAULT_HEIGHT` | `450` |
| `CRYWNLIB_WINDOW_DEFAULT_TITLE` | `"Catalyst Window"` |
| `CRYWNLIB_WINDOW_DEFAULT_DISPATCHER_CAPACITY` | `64` |
| `CRYWNLIB_WINDOW_EVENT_ERRORED` | `0x00` |
| `CRYWNLIB_WINDOW_EVENT_CREATED` | `0x01` |
| `CRYWNLIB_WINDOW_EVENT_REPOSITIONED` | `0x02` |
| `CRYWNLIB_WINDOW_EVENT_RESIZED` | `0x03` |
| `CRYWNLIB_WINDOW_EVENT_REFRESH` | `0x04` |
| `CRYWNLIB_WINDOW_EVENT_REDRAW` | `0x05` |
| `CRYWNLIB_WINDOW_EVENT_FOCUSED` | `0x06` |
| `CRYWNLIB_WINDOW_EVENT_UNFOCUSED` | `0x07` |
| `CRYWNLIB_WINDOW_EVENT_MINIMIZED` | `0x08` |
| `CRYWNLIB_WINDOW_EVENT_MAXIMIZED` | `0x09` |
| `CRYWNLIB_WINDOW_EVENT_RESTORED` | `0x0A` |
| `CRYWNLIB_WINDOW_EVENT_SHOWN` | `0x0B` |
| `CRYWNLIB_WINDOW_EVENT_HIDDEN` | `0x0C` |
| `CRYWNLIB_WINDOW_EVENT_CLOSING` | `0x0D` |
| `CRYWNLIB_WINDOW_EVENT_DISPOSING` | `0x0E` |
| `CRYWNLIB_WINDOW_EVENT_CLOSED` | `0x0F` |
| `CRYWNLIB_WINDOW_EVENT_INTERACTED` | `0x10` |


### crywn_window_options_init

```c
void crywn_window_options_init(CRYWNLIB_WINDOW_OPTIONS* options);
```

Initialize writable options with defaults, selecting a window-owned dispatcher.

**Parameters:**\
`options` — Writable options record.


### crywn_window_init

```c
CATALYST_RESULT crywn_window_init(CRYWNLIB_WINDOW** window, const CRYWNLIB_WINDOW_OPTIONS* options);
```

Allocate a logical window and its resources, using defaults for null options and owning a dispatcher on the calling thread unless one is supplied; failure outputs null unless cleanup fails (free only).

**Parameters:**\
`window` — Writable output. Failure returns null unless cleanup needs a retry.\
`options` — Borrowed construction options, or null for defaults.

**Context:** `0x01`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81010101` | Invalid argument | Validate arguments | Argument 1 |
| `0xSS0102DD` | Dependency result | Allocate window | Dependency detail |
| `0xSS0103DD` | Dependency result | Create monitor | Dependency detail |
| `0xSS0104DD` | Dependency result | Copy title | Dependency detail |
| `0xSS0105DD` | Dependency result | Copy icons | Dependency detail |
| `0xSS0106DD` | Dependency result | Capture process | Dependency detail |
| `0xSS0107DD` | Dependency result | Capture thread | Dependency detail |
| `0xSS0108DD` | Dependency result | Create dispatcher | Dependency detail |
| `0xSS010ADD` | Dependency result | Roll back initialization | Dependency detail |
| `0xSS010BDD` | Dependency result | Subscribe wake handler | Dependency detail |
| `0x00010900` | Success | Publish initialized window | — |

### crywn_window_create

```c
CATALYST_RESULT crywn_window_create(CRYWNLIB_WINDOW* window);
```

Create the native window on its associated thread and raise created before processing window events; failure permits free only.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Context:** `0x02`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82020100` | Invalid state | Window already closed | — |
| `0x89020300` | Interrupted | Window closed after admission | — |
| `0xSS0202DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS0204DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x82021000` | Invalid state | Reject repeated creation | — |
| `0xSS0211DD` | Dependency result | Initialize GLFW | GLFW error detail |
| `0x88021200` | Not found | Select fullscreen monitor | — |
| `0xSS0213DD` | Dependency result | Read video mode | GLFW error detail |
| `0xSS0214DD` | Dependency result | Create native window | GLFW error detail |
| `0xSS0215DD` | Dependency result | Configure window | GLFW error detail |
| `0x00021600` | Success | Publish created event | — |

### crywn_window_free

```c
CATALYST_RESULT crywn_window_free(CRYWNLIB_WINDOW* window);
```

Release the window and all owned resources on its associated thread after users finish, forcing native closure if necessary; failure retains the pointer for cleanup retry only.

**Parameters:**\
`window` — Live or cleanup-only window on its associated thread, with all users quiescent.

**Context:** `0x03`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0xSS0301DD` | Dependency result | Close owned dispatcher | Dependency detail |
| `0xSS0302DD` | Dependency result | Release dispatcher | Dependency detail |
| `0xSS0303DD` | Dependency result | Release thread | Dependency detail |
| `0xSS0304DD` | Dependency result | Release process | Dependency detail |
| `0xSS0305DD` | Dependency result | Release monitor | Dependency detail |
| `0xSS0306DD` | Dependency result | Release title | Dependency detail |
| `0xSS0307DD` | Dependency result | Release icons | Dependency detail |
| `0xSS0308DD` | Dependency result | Release display snapshots | Dependency detail |
| `0xSS0309DD` | Dependency result | Release event storage | Dependency detail |
| `0xSS030ADD` | Dependency result | Release window | Dependency detail |
| `0xSS030CDD` | Dependency result | Release spare title | Dependency detail |
| `0xSS030DDD` | Native release failure | Destroy native window | GLFW error detail |
| `0xSS030EDD` | Native release failure | Terminate GLFW after last reference | GLFW error detail |
| `0x00030B00` | Success | Release complete | — |

### crywn_window_subscribe

```c
CATALYST_RESULT crywn_window_subscribe(CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_EVENT event, CATTRLIB_POINTERX operation, CATMMLIB_POINTERW context);
```

Subscribe an operation and borrowed context to a window-owned event on its associated thread.

**Parameters:**\
`window` — Live window, kept valid throughout the call.\
`event` — Window event identifier. Interacted is reserved.\
`operation` — Core subscriber operation accepting its context and the event arguments.\
`context` — Borrowed callback context.

**Context:** `0x04`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82040100` | Invalid state | Window already closed | — |
| `0x89040300` | Interrupted | Window closed after admission | — |
| `0xSS0402DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS0404DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x81041001` | Invalid argument | Validate arguments | Argument 1 |
| `0xSS0411DD` | Dependency result | Append subscriber | Dependency detail |
| `0xSS041CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x00041D00` | Success | Operation complete | — |

### crywn_window_unsubscribe

```c
CATALYST_RESULT crywn_window_unsubscribe(CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_EVENT event, CATTRLIB_POINTERX operation, CATMMLIB_POINTERW context);
```

Unsubscribe the last matching operation and context from a window-owned event, with absence a successful no-op.

**Parameters:**\
`window` — Live window, kept valid throughout the call.\
`event` — Window event identifier. Interacted is reserved.\
`operation` — Core subscriber operation accepting its context and the event arguments.\
`context` — Borrowed callback context.

**Context:** `0x05`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82050100` | Invalid state | Window already closed | — |
| `0x89050300` | Interrupted | Window closed after admission | — |
| `0xSS0502DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS0504DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x81051001` | Invalid argument | Validate arguments | Argument 1 |
| `0x01051200` | Successful no-op | No matching subscriber | — |
| `0xSS051CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x00051D00` | Success | Operation complete | — |

### crywn_window_get_dispatcher

```c
CATTRLIB_DISPATCHER* crywn_window_get_dispatcher(const CRYWNLIB_WINDOW* window);
```

Borrow the associated dispatcher until window release without independently closing or freeing a window-owned dispatcher.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Returns:** Borrowed dispatcher, live until free.

### crywn_window_get_native_handles

```c
CATALYST_RESULT crywn_window_get_native_handles(const CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_NATIVE_HANDLES_READER reader, CATMMLIB_POINTERW context);
```

Read window-owned native handles, primary first, within a scoped callback receiving null and zero count without a native window.

**Parameters:**\
`window` — Live window, kept valid throughout the call.\
`reader` — Synchronous scoped callback. Its borrowed values remain valid until it returns.\
`context` — Borrowed callback context.

**Context:** `0x1B`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0xSS1B02DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS1B04DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x001B2000` | Success | Report ordinary absence | — |
| `0xSS1B21DD` | Dependency result | Read platform handle | Dependency detail |
| `0xSS1B1CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x001B1D00` | Success | Operation complete | — |

### crywn_window_get_poll_rate

```c
CATALYST_USHORT crywn_window_get_poll_rate(const CRYWNLIB_WINDOW* window);
```

Retrieve the polling interval: zero is passive, positive values are milliseconds, CATALYST_USHORT_MAX is unlimited.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Returns:** Polling interval or the unlimited sentinel.

### crywn_window_set_poll_rate

```c
CATALYST_RESULT crywn_window_set_poll_rate(CRYWNLIB_WINDOW* window, CATALYST_USHORT rate);
```

Set the polling rate; see crywn_window_get_poll_rate.

**Parameters:**\
`window` — Live window, kept valid throughout the call.\
`rate` — Interval in milliseconds, zero for passive service or the unsigned-short maximum for unlimited service.

**Context:** `0x06`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82060100` | Invalid state | Window already closed | — |
| `0x89060300` | Interrupted | Window closed after admission | — |
| `0xSS0602DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS0604DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0xSS061CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x00061D00` | Success | Operation complete | — |

### crywn_window_get_display

```c
CATALYST_RESULT crywn_window_get_display(const CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_DISPLAY_READER reader, CATMMLIB_POINTERW context);
```

Read a window-owned display snapshot within a scoped callback receiving null for ordinary absence.

**Parameters:**\
`window` — Live window, kept valid throughout the call.\
`reader` — Synchronous scoped callback. Its borrowed values remain valid until it returns.\
`context` — Borrowed callback context.

**Context:** `0x19`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0xSS1902DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS1904DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0xSS1920DD` | Dependency result | Select monitor | GLFW error detail |
| `0x00192100` | Success | Report ordinary absence | — |
| `0xSS1922DD` | Dependency result | Release prior collection | Dependency detail |
| `0xSS1923DD` | Dependency result | Capture display collection | Dependency detail |
| `0xSS1924DD` | Dependency result | Read monitor origin | GLFW error detail |
| `0x00192500` | Success | Lend matching snapshot | — |
| `0x411925DD` | Partial snapshot | Lend partial snapshot | Capture detail |
| `0x00192600` | Success | No matching snapshot | — |

### crywn_window_get_title

```c
CATALYST_RESULT crywn_window_get_title(const CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_TITLE_READER reader, CATMMLIB_POINTERW context);
```

Read the window-owned terminated UTF-8 title within a scoped callback.

**Parameters:**\
`window` — Live window, kept valid throughout the call.\
`reader` — Synchronous scoped callback. Its borrowed values remain valid until it returns.\
`context` — Borrowed callback context.

**Context:** `0x07`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0xSS0702DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS0704DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0xSS071CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x00071D00` | Success | Operation complete | — |

### crywn_window_set_title

```c
CATALYST_RESULT crywn_window_set_title(CRYWNLIB_WINDOW* window, CATALYST_UTF8 title);
```

Set the title from terminated UTF-8; retain no caller-owned title storage.

**Parameters:**\
`window` — Live window, kept valid throughout the call.\
`title` — Readable, terminated UTF-8 text.

**Context:** `0x08`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82080100` | Invalid state | Window already closed | — |
| `0x89080300` | Interrupted | Window closed after admission | — |
| `0xSS0802DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS0804DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0xSS0813DD` | Dependency result | Copy new title | Dependency detail |
| `0xSS081FDD` | Dependency result | Set native title | GLFW error detail |
| `0xSS0822DD` | Dependency result | Release previous title | Dependency detail |
| `0xSS081CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x00081D00` | Success | Operation complete | — |

### crywn_window_get_position

```c
CATALYST_RESULT crywn_window_get_position(const CRYWNLIB_WINDOW* window, CATALYST_DOUBLE* x, CATALYST_DOUBLE* y);
```

Retrieve the position relative to the top-left of the primary display, in desktop coordinate units.

**Parameters:**\
`window` — Live window, kept valid throughout the call.\
`x` — Distinct writable output. Horizontal desktop coordinate.\
`y` — Distinct writable output. Vertical desktop coordinate.

**Context:** `0x09`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82090100` | Invalid state | Window already closed | — |
| `0x89090300` | Interrupted | Window closed after admission | — |
| `0xSS0902DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS0904DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x82091400` | Invalid state | Native window absent | — |
| `0xSS0915DD` | Dependency result | Read native position | GLFW error detail |
| `0xSS091CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x00091D00` | Success | Operation complete | — |

### crywn_window_get_size

```c
CATALYST_RESULT crywn_window_get_size(const CRYWNLIB_WINDOW* window, CATALYST_UINT* width, CATALYST_UINT* height);
```

Retrieve current window dimensions.

**Parameters:**\
`window` — Live window, kept valid throughout the call.\
`width` — Distinct writable output. Horizontal size in desktop coordinate units.\
`height` — Distinct writable output. Vertical size in desktop coordinate units.

**Context:** `0x0A`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x820A0100` | Invalid state | Window already closed | — |
| `0x890A0300` | Interrupted | Window closed after admission | — |
| `0xSS0A02DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS0A04DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x820A1400` | Invalid state | Native window absent | — |
| `0xSS0A15DD` | Dependency result | Read native size | GLFW error detail |
| `0xSS0A1CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x000A1D00` | Success | Operation complete | — |

### crywn_window_get_size_limits

```c
CATALYST_RESULT crywn_window_get_size_limits(const CRYWNLIB_WINDOW* window, CATALYST_UINT* min_width, CATALYST_UINT* min_height, CATALYST_UINT* max_width, CATALYST_UINT* max_height);
```

Retrieve minimum and maximum window dimensions.

**Parameters:**\
`window` — Live window, kept valid throughout the call.\
`min_width` — Distinct writable output. Minimum width, with zero removing this limit.\
`min_height` — Distinct writable output. Minimum height, with zero removing this limit.\
`max_width` — Distinct writable output. Maximum width, with zero removing this limit.\
`max_height` — Distinct writable output. Maximum height, with zero removing this limit.

**Context:** `0x0B`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x820B0100` | Invalid state | Window already closed | — |
| `0x890B0300` | Interrupted | Window closed after admission | — |
| `0xSS0B02DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS0B04DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x820B1400` | Invalid state | Native window absent | — |
| `0xSS0B1CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x000B1D00` | Success | Operation complete | — |

### crywn_window_get_fullscreen_mode

```c
CRYWNLIB_WINDOW_FULLSCREEN_MODE crywn_window_get_fullscreen_mode(const CRYWNLIB_WINDOW* window);
```

Retrieve the current fullscreen mode.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Returns:** Synchronized fullscreen mode.

### crywn_window_is_resizable

```c
CATALYST_BOOL crywn_window_is_resizable(const CRYWNLIB_WINDOW* window);
```

Determine whether the user can resize the window.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Returns:** True when the window is resizable, otherwise false.

### crywn_window_is_decorated

```c
CATALYST_BOOL crywn_window_is_decorated(const CRYWNLIB_WINDOW* window);
```

Determine whether the window has system decorations.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Returns:** True when the window is decorated, otherwise false.

### crywn_window_is_focused

```c
CATALYST_BOOL crywn_window_is_focused(const CRYWNLIB_WINDOW* window);
```

Determine whether the window has input focus.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Returns:** True when the window is focused, otherwise false.

### crywn_window_is_unfocused

```c
CATALYST_BOOL crywn_window_is_unfocused(const CRYWNLIB_WINDOW* window);
```

Determine whether the window lacks input focus.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Returns:** True when the window is unfocused, otherwise false.

### crywn_window_is_minimized

```c
CATALYST_BOOL crywn_window_is_minimized(const CRYWNLIB_WINDOW* window);
```

Determine whether the window is minimized.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Returns:** True when the window is minimized, otherwise false.

### crywn_window_is_maximized

```c
CATALYST_BOOL crywn_window_is_maximized(const CRYWNLIB_WINDOW* window);
```

Determine whether the window is maximized.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Returns:** True when the window is maximized, otherwise false.

### crywn_window_is_visible

```c
CATALYST_BOOL crywn_window_is_visible(const CRYWNLIB_WINDOW* window);
```

Determine whether the window is shown, distinct from minimization.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Returns:** True when the window is visible, otherwise false.

### crywn_window_is_hidden

```c
CATALYST_BOOL crywn_window_is_hidden(const CRYWNLIB_WINDOW* window);
```

Determine whether the window is hidden, distinct from minimization.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Returns:** True when the window is hidden, otherwise false.

### crywn_window_is_closed

```c
CATALYST_BOOL crywn_window_is_closed(const CRYWNLIB_WINDOW* window);
```

Determine whether native teardown has completed; valid until free.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Returns:** True when the window is closed, otherwise false.

### crywn_window_set_position

```c
CATALYST_RESULT crywn_window_set_position(CRYWNLIB_WINDOW* window, CATALYST_DOUBLE x, CATALYST_DOUBLE y);
```

Set position relative to the top-left of the primary display, in desktop coordinate units.

**Parameters:**\
`window` — Live window, kept valid throughout the call.\
`x` — Horizontal desktop coordinate.\
`y` — Vertical desktop coordinate.

**Context:** `0x0C`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x820C0100` | Invalid state | Window already closed | — |
| `0x890C0300` | Interrupted | Window closed after admission | — |
| `0xSS0C02DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS0C04DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x820C1400` | Invalid state | Native window absent | — |
| `0x810C1601` | Invalid argument | Validate arguments | Argument 1 |
| `0x810C1E02` | Invalid argument | Validate arguments | Argument 2 |
| `0xSS0C1CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x000C1D00` | Success | Operation complete | — |

### crywn_window_set_size

```c
CATALYST_RESULT crywn_window_set_size(CRYWNLIB_WINDOW* window, CATALYST_UINT width, CATALYST_UINT height);
```

Set the window dimensions.

**Parameters:**\
`window` — Live window, kept valid throughout the call.\
`width` — Horizontal size in desktop coordinate units.\
`height` — Vertical size in desktop coordinate units.

**Context:** `0x0D`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x820D0100` | Invalid state | Window already closed | — |
| `0x890D0300` | Interrupted | Window closed after admission | — |
| `0xSS0D02DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS0D04DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x820D1400` | Invalid state | Native window absent | — |
| `0x810D1701` | Invalid argument | Validate arguments | Argument 1 |
| `0x810D1702` | Invalid argument | Validate arguments | Argument 2 |
| `0xSS0D1CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x000D1D00` | Success | Operation complete | — |

### crywn_window_set_size_limits

```c
CATALYST_RESULT crywn_window_set_size_limits(CRYWNLIB_WINDOW* window, CATALYST_UINT min_width, CATALYST_UINT min_height, CATALYST_UINT max_width, CATALYST_UINT max_height);
```

Set minimum and maximum window dimensions.

**Parameters:**\
`window` — Live window, kept valid throughout the call.\
`min_width` — Minimum width, with zero removing this limit.\
`min_height` — Minimum height, with zero removing this limit.\
`max_width` — Maximum width, with zero removing this limit.\
`max_height` — Maximum height, with zero removing this limit.

**Context:** `0x0E`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x820E0100` | Invalid state | Window already closed | — |
| `0x890E0300` | Interrupted | Window closed after admission | — |
| `0xSS0E02DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS0E04DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x820E1400` | Invalid state | Native window absent | — |
| `0x810E1801` | Invalid argument | Validate arguments | Argument 1 |
| `0x810E1802` | Invalid argument | Validate arguments | Argument 2 |
| `0x810E1803` | Invalid argument | Validate arguments | Argument 3 |
| `0x810E1804` | Invalid argument | Validate arguments | Argument 4 |
| `0x810E2003` | Invalid argument | Validate arguments | Argument 3 |
| `0x810E2104` | Invalid argument | Validate arguments | Argument 4 |
| `0xSS0E19DD` | Dependency result | Set native size limits | GLFW error detail |
| `0xSS0E1CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x000E1D00` | Success | Operation complete | — |

### crywn_window_set_fullscreen

```c
CATALYST_RESULT crywn_window_set_fullscreen(CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_FULLSCREEN_MODE mode, const CRYDPLIB_DISPLAY* display, CATALYST_UINT width, CATALYST_UINT height);
```

Set fullscreen mode with a live snapshot (null selects the current display) and dimensions (zero selects display defaults).

**Parameters:**\
`window` — Live window, kept valid throughout the call.\
`mode` — One of the fullscreen mode constants.\
`display` — Live borrowed display snapshot, or null for the window’s current display.\
`width` — Horizontal size in desktop coordinate units.\
`height` — Vertical size in desktop coordinate units.

**Context:** `0x1A`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x821A0100` | Invalid state | Window already closed | — |
| `0x891A0300` | Interrupted | Window closed after admission | — |
| `0xSS1A02DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS1A04DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x821A1400` | Invalid state | Native window absent | — |
| `0x811A2001` | Invalid argument | Validate arguments | Argument 1 |
| `0x811A2103` | Invalid argument | Validate arguments | Argument 3 |
| `0x811A2104` | Invalid argument | Validate arguments | Argument 4 |
| `0x881A2200` | Not found | Select monitor | — |
| `0xSS1A23DD` | Dependency result | Read video mode | GLFW error detail |
| `0x011A2400` | Successful no-op | Already windowed | — |
| `0xSS1A25DD` | Dependency result | Change monitor | GLFW error detail |
| `0x001A2600` | Success | Publish mode | — |

### crywn_window_set_icons

```c
CATALYST_RESULT crywn_window_set_icons(CRYWNLIB_WINDOW* window, const CRYWNLIB_WINDOW_ICON* icons, CATALYST_NUINT count);
```

Set icons from readable RGBA data without retaining caller storage; null icons are allowed when count is zero.

**Parameters:**\
`window` — Live window, kept valid throughout the call.\
`icons` — Readable array of icon records, or null for zero count.\
`count` — Number of icon records.

**Context:** `0x18`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82180100` | Invalid state | Window already closed | — |
| `0x89180300` | Interrupted | Window closed after admission | — |
| `0xSS1802DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS1804DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x82181400` | Invalid state | Native window absent | — |
| `0xSS181ADD` | Dependency result | Copy and validate icons | Dependency detail |
| `0xSS181CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x00181D00` | Success | Operation complete | — |

### crywn_window_request_focus

```c
CATALYST_RESULT crywn_window_request_focus(CRYWNLIB_WINDOW* window);
```

Request input focus; system policy may deny the request.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Context:** `0x0F`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x820F0100` | Invalid state | Window already closed | — |
| `0x890F0300` | Interrupted | Window closed after admission | — |
| `0xSS0F02DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS0F04DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x820F1400` | Invalid state | Native window absent | — |
| `0xSS0F1CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x000F1D00` | Success | Operation complete | — |

### crywn_window_request_attention

```c
CATALYST_RESULT crywn_window_request_attention(CRYWNLIB_WINDOW* window);
```

Request the user's attention.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Context:** `0x10`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82100100` | Invalid state | Window already closed | — |
| `0x89100300` | Interrupted | Window closed after admission | — |
| `0xSS1002DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS1004DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x82101400` | Invalid state | Native window absent | — |
| `0xSS101CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x00101D00` | Success | Operation complete | — |

### crywn_window_minimize

```c
CATALYST_RESULT crywn_window_minimize(CRYWNLIB_WINDOW* window);
```

Minimize the window.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Context:** `0x11`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82110100` | Invalid state | Window already closed | — |
| `0x89110300` | Interrupted | Window closed after admission | — |
| `0xSS1102DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS1104DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x82111400` | Invalid state | Native window absent | — |
| `0xSS111CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x00111D00` | Success | Operation complete | — |

### crywn_window_maximize

```c
CATALYST_RESULT crywn_window_maximize(CRYWNLIB_WINDOW* window);
```

Maximize the window.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Context:** `0x12`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82120100` | Invalid state | Window already closed | — |
| `0x89120300` | Interrupted | Window closed after admission | — |
| `0xSS1202DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS1204DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x82121400` | Invalid state | Native window absent | — |
| `0xSS121CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x00121D00` | Success | Operation complete | — |

### crywn_window_restore

```c
CATALYST_RESULT crywn_window_restore(CRYWNLIB_WINDOW* window);
```

Restore a minimized or maximized window.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Context:** `0x13`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82130100` | Invalid state | Window already closed | — |
| `0x89130300` | Interrupted | Window closed after admission | — |
| `0xSS1302DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS1304DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x82131400` | Invalid state | Native window absent | — |
| `0xSS131CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x00131D00` | Success | Operation complete | — |

### crywn_window_show

```c
CATALYST_RESULT crywn_window_show(CRYWNLIB_WINDOW* window);
```

Show a hidden window.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Context:** `0x14`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82140100` | Invalid state | Window already closed | — |
| `0x89140300` | Interrupted | Window closed after admission | — |
| `0xSS1402DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS1404DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x82141400` | Invalid state | Native window absent | — |
| `0xSS141CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x00141D00` | Success | Operation complete | — |

### crywn_window_hide

```c
CATALYST_RESULT crywn_window_hide(CRYWNLIB_WINDOW* window);
```

Hide a shown window.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Context:** `0x15`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82150100` | Invalid state | Window already closed | — |
| `0x89150300` | Interrupted | Window closed after admission | — |
| `0xSS1502DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS1504DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x82151400` | Invalid state | Native window absent | — |
| `0xSS151CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x00151D00` | Success | Operation complete | — |

### crywn_window_close

```c
CATALYST_RESULT crywn_window_close(CRYWNLIB_WINDOW* window);
```

Request native closure, allowing closing subscribers to cancel where supported.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Context:** `0x16`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82160100` | Invalid state | Window already closed | — |
| `0x89160300` | Interrupted | Window closed after admission | — |
| `0xSS1602DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS1604DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x82161400` | Invalid state | Native window absent | — |
| `0xSS161CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x00161D00` | Success | Operation complete | — |

### crywn_window_exit

```c
CATALYST_RESULT crywn_window_exit(CRYWNLIB_WINDOW* window);
```

Close the native window without invoking closing; retain the logical window until free.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Context:** `0x17`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82170100` | Invalid state | Window already closed | — |
| `0x89170300` | Interrupted | Window closed after admission | — |
| `0xSS1702DD` | Dependency result | Submit to associated dispatcher | Dependency detail |
| `0xSS1704DD` | Native release failure | Finish deferred native closure | GLFW error detail |
| `0x82171400` | Invalid state | Native window absent | — |
| `0xSS171CDD` | Dependency result | Check native error after operation | GLFW error detail |
| `0x00171D00` | Success | Operation complete | — |

### crywn_window_wait

```c
CATALYST_RESULT crywn_window_wait(CRYWNLIB_WINDOW* window);
```

Wait for closure, servicing native events and dispatcher work on the owning thread or waiting for completion on another thread; invalid from callbacks.

**Parameters:**\
`window` — Live window, kept valid throughout the call.

**Context:** `0x26`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0xSS2601DD` | Dependency result | Capture calling thread | Dependency detail |
| `0xSS2602DD` | Dependency result | Release thread capture | Dependency detail |
| `0xSS2603DD` | Dependency result | Wait for closure | Dependency detail |
| `0x00260400` | Success | Observed closure on another thread | — |
| `0x00260500` | Success | Owner finished servicing admitted requests | — |
| `0xSS2606DD` | Dependency result | Poll dispatcher | Dependency detail |
| `0xSS2607DD` | Dependency result | Poll native events | GLFW error detail |
| `0xSS2608DD` | Dependency result | Wait for native events | GLFW error detail |
| `0xSS260ADD` | Native release failure | Finish closures after polling | GLFW error detail |
| `0xSS260BDD` | Native release failure | Finish closures after waiting | GLFW error detail |
| `0xSS2609DD` | Dependency result | Wait for dispatch or interval | Dependency detail |
