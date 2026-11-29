#ifndef CRYWNLIB_H
#define CRYWNLIB_H
#include "catalyst.h"
/** Ensure required platform support for CRYWNLIB. */
#if !CATALYST_SUPPORTS_16BIT
    #error "CRYWNLIB requires 16-bit support."
#endif
#if !CATALYST_SUPPORTS_32BIT
    #error "CRYWNLIB requires 32-bit support."
#endif
#if !CATALYST_SUPPORTS_DOUBLE
    #error "CRYWNLIB requires double precision support."
#endif

#include "cattrlib.h"
#include "crydplib.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Export API */
#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(CRYWNLIB_EXPORTS)
        #define CRYWNLIB_API __declspec(dllexport)
    #elif defined(CRYWNLIB_USE_DLL)
        #define CRYWNLIB_API __declspec(dllimport)
    #else
        #define CRYWNLIB_API
    #endif
#else
    #define CRYWNLIB_API
#endif

/* -------------------------------------------------------------------------------------------------
 * C API :: WINDOW DEFINITIONS
 * ------------------------------------------------------------------------------------------------- */

/** A logical, interactive, visual or graphical window into the system. */
typedef struct CRYWNLIB_WINDOW CRYWNLIB_WINDOW;

/** The fullscreen mode of a window. */
typedef CATALYST_BYTE CRYWNLIB_WINDOW_FULLSCREEN_MODE;

#define CRYWNLIB_WINDOW_FULLSCREEN_MODE_WINDOWED   0x00
#define CRYWNLIB_WINDOW_FULLSCREEN_MODE_BORDERLESS 0x01
#define CRYWNLIB_WINDOW_FULLSCREEN_MODE_FULLSCREEN 0x02

#if CATALYST_SUPPORTS_16BIT && CATALYST_SUPPORTS_32BIT && CATALYST_SUPPORTS_DOUBLE

#define CRYWNLIB_WINDOW_DEFAULT_WIDTH  800
#define CRYWNLIB_WINDOW_DEFAULT_HEIGHT 450
#define CRYWNLIB_WINDOW_DEFAULT_TITLE  "Catalyst Window"

/** An icon for a window; pixels contain width * height consecutive RGBA byte tuples. */
typedef struct CRYWNLIB_WINDOW_ICON {
    CATALYST_UINT width;
    CATALYST_UINT height;
    const CATALYST_BYTE* pixels;
    CATALYST_NUINT size; /* Readable pixel byte extent. */
} CRYWNLIB_WINDOW_ICON;

/** Options for constructing a window. */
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

/* -------------------------------------------------------------------------------------------------
 * C API :: WINDOW EVENTS
 * ------------------------------------------------------------------------------------------------- */

/** Events owned by a window. Interacted is reserved until its payload is defined. */
typedef struct CRYWNLIB_WINDOW_EVENTS {
    CATTRLIB_EVENT errored;
    CATTRLIB_EVENT created;
    CATTRLIB_EVENT repositioned;
    CATTRLIB_EVENT resized;
    CATTRLIB_EVENT refresh;
    CATTRLIB_EVENT redraw;
    CATTRLIB_EVENT focused;
    CATTRLIB_EVENT unfocused;
    CATTRLIB_EVENT minimized;
    CATTRLIB_EVENT maximized;
    CATTRLIB_EVENT restored;
    CATTRLIB_EVENT shown;
    CATTRLIB_EVENT hidden;
    CATTRLIB_EVENT closing;
    CATTRLIB_EVENT disposing;
    CATTRLIB_EVENT closed;
    CATTRLIB_EVENT interacted;
} CRYWNLIB_WINDOW_EVENTS;

/** Arguments passed to errored subscribers. */
typedef struct CRYWNLIB_WINDOW_ERROR_ARGS {
    CRYWNLIB_WINDOW* window;
    CATALYST_RESULT result;
} CRYWNLIB_WINDOW_ERROR_ARGS;

/** Arguments passed to closing subscribers. Subscribers may set cancel to true, but never clear it. */
typedef struct CRYWNLIB_WINDOW_CLOSING_ARGS {
    CRYWNLIB_WINDOW* window;
    CATALYST_BOOL cancel;
} CRYWNLIB_WINDOW_CLOSING_ARGS;

/* Event arguments are borrowed for the duration of invocation. Ordinary
 * events receive the window pointer; errored and closing receive the
 * corresponding argument record. Disposing precedes native teardown;
 * closed follows teardown. The logical window remains live until free.
 * All subscribers return normally; do not destroy the window during
 * invocation. Keep the dispatcher, associated thread and subscriber
 * contexts live throughout their use.
 *
 * Native operations respect the owning thread's affinity, including the
 * main-thread requirement on Darwin. Serialize access and release against
 * other users. Unless stated otherwise, native operations require a
 * created window; output arguments must be writable and distinct.
 */

/* -------------------------------------------------------------------------------------------------
 * C API :: LIFETIME OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Initialize writable options with defaults; dispatcher is initially null. */
CRYWNLIB_API void crywn_window_options_init(CRYWNLIB_WINDOW_OPTIONS* options);

/** Allocate a logical window and initialize events without creating the native window.
 * Options specify a live dispatcher. Copy title and icon data before returning.
 * Failure outputs null unless cleanup fails, in which case free only. */
CRYWNLIB_API CATALYST_RESULT crywn_window_init(CRYWNLIB_WINDOW** window, const CRYWNLIB_WINDOW_OPTIONS* options);

/** Create the native window; raise created before processing window events. Failure permits free only. */
CRYWNLIB_API CATALYST_RESULT crywn_window_create(CRYWNLIB_WINDOW* window);

/** Release an initialized, closed or failed window after all borrowers finish.
 * On cleanup failure retain the pointer for retry; do not otherwise use it. */
CRYWNLIB_API CATALYST_RESULT crywn_window_free(CRYWNLIB_WINDOW* window);

/* -------------------------------------------------------------------------------------------------
 * C API :: EVENT OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Borrow owned events until free; subscribe or unsubscribe only at quiescence.
 * Do not independently initialize, invoke, free or replace these events. */
CRYWNLIB_API CRYWNLIB_WINDOW_EVENTS* crywn_window_get_events(CRYWNLIB_WINDOW* window);

/* -------------------------------------------------------------------------------------------------
 * C API :: PROPERTY OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Borrow the associated dispatcher. */
CRYWNLIB_API CATTRLIB_DISPATCHER* crywn_window_get_dispatcher(const CRYWNLIB_WINDOW* window);

/** Borrow native handles, primary first, until replacement or native teardown.
 * Output null and zero count when no native window exists. */
CRYWNLIB_API void crywn_window_get_native_handles(
    const CRYWNLIB_WINDOW* window,
    const CATALYST_NINT** handles,
    CATALYST_NUINT* count
);

/** Retrieve the polling interval: zero is passive, positive values are milliseconds,
 * CATALYST_USHORT_MAX is unlimited polling. */
CRYWNLIB_API CATALYST_USHORT crywn_window_get_poll_rate(const CRYWNLIB_WINDOW* window);

/** Set the polling rate; see crywn_window_get_poll_rate. */
CRYWNLIB_API CATALYST_RESULT crywn_window_set_poll_rate(CRYWNLIB_WINDOW* window, CATALYST_USHORT rate);

/** Retrieve a read-only window-owned display snapshot, borrowed until the next display retrieval or close.
 * Do not release it through CRYDPLIB. Absence or failure outputs null. */
CRYWNLIB_API CATALYST_RESULT crywn_window_get_display(const CRYWNLIB_WINDOW* window, const CRYDPLIB_DISPLAY** display);

/** Retrieve a borrowed terminated UTF-8 title, valid until title replacement or free. */
CRYWNLIB_API CATALYST_RESULT crywn_window_get_title(const CRYWNLIB_WINDOW* window, CATALYST_UTF8* title);

/** Set the title from terminated UTF-8; retain no caller-owned title storage. */
CRYWNLIB_API CATALYST_RESULT crywn_window_set_title(CRYWNLIB_WINDOW* window, CATALYST_UTF8 title);

/** Retrieve the position relative to the top-left of the primary display, in desktop coordinate units. */
CRYWNLIB_API CATALYST_RESULT crywn_window_get_position(
    const CRYWNLIB_WINDOW* window,
    CATALYST_DOUBLE* x,
    CATALYST_DOUBLE* y
);

/** Retrieve current window dimensions. */
CRYWNLIB_API CATALYST_RESULT crywn_window_get_size(
    const CRYWNLIB_WINDOW* window,
    CATALYST_UINT* width,
    CATALYST_UINT* height
);

/** Retrieve minimum and maximum window dimensions. */
CRYWNLIB_API CATALYST_RESULT crywn_window_get_size_limits(
    const CRYWNLIB_WINDOW* window,
    CATALYST_UINT* min_width,
    CATALYST_UINT* min_height,
    CATALYST_UINT* max_width,
    CATALYST_UINT* max_height
);

/** Retrieve the current fullscreen mode. */
CRYWNLIB_API CATALYST_RESULT crywn_window_get_fullscreen_mode(
    const CRYWNLIB_WINDOW* window,
    CRYWNLIB_WINDOW_FULLSCREEN_MODE* mode
);

/** Determine whether the user can resize the window. */
CRYWNLIB_API CATALYST_BOOL crywn_window_is_resizable(const CRYWNLIB_WINDOW* window);

/** Determine whether the window has system decorations. */
CRYWNLIB_API CATALYST_BOOL crywn_window_is_decorated(const CRYWNLIB_WINDOW* window);

/** Determine whether the window has input focus. */
CRYWNLIB_API CATALYST_BOOL crywn_window_is_focused(const CRYWNLIB_WINDOW* window);

/** Determine whether the window lacks input focus. */
CRYWNLIB_API CATALYST_BOOL crywn_window_is_unfocused(const CRYWNLIB_WINDOW* window);

/** Determine whether the window is minimized. */
CRYWNLIB_API CATALYST_BOOL crywn_window_is_minimized(const CRYWNLIB_WINDOW* window);

/** Determine whether the window is maximized. */
CRYWNLIB_API CATALYST_BOOL crywn_window_is_maximized(const CRYWNLIB_WINDOW* window);

/** Determine whether the window is shown, distinct from minimization. */
CRYWNLIB_API CATALYST_BOOL crywn_window_is_visible(const CRYWNLIB_WINDOW* window);

/** Determine whether the window is hidden, distinct from minimization. */
CRYWNLIB_API CATALYST_BOOL crywn_window_is_hidden(const CRYWNLIB_WINDOW* window);

/** Determine whether native teardown has completed; valid until free. */
CRYWNLIB_API CATALYST_BOOL crywn_window_is_closed(const CRYWNLIB_WINDOW* window);

/* -------------------------------------------------------------------------------------------------
 * C API :: WINDOW OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Set position relative to the top-left of the primary display, in desktop coordinate units. */
CRYWNLIB_API CATALYST_RESULT crywn_window_set_position(CRYWNLIB_WINDOW* window, CATALYST_DOUBLE x, CATALYST_DOUBLE y);

/** Set the window dimensions. */
CRYWNLIB_API CATALYST_RESULT crywn_window_set_size(CRYWNLIB_WINDOW* window, CATALYST_UINT width, CATALYST_UINT height);

/** Set minimum and maximum window dimensions. */
CRYWNLIB_API CATALYST_RESULT crywn_window_set_size_limits(
    CRYWNLIB_WINDOW* window,
    CATALYST_UINT min_width,
    CATALYST_UINT min_height,
    CATALYST_UINT max_width,
    CATALYST_UINT max_height
);

/** Set the fullscreen mode. Null display selects the current display; zero dimensions select display defaults.
 * Keep any supplied display snapshot live through the call. */
CRYWNLIB_API CATALYST_RESULT crywn_window_set_fullscreen(
    CRYWNLIB_WINDOW* window,
    CRYWNLIB_WINDOW_FULLSCREEN_MODE mode,
    const CRYDPLIB_DISPLAY* display,
    CATALYST_UINT width,
    CATALYST_UINT height
);

/** Set icons from readable RGBA data; retain no caller-owned pixel storage.
 * Icons may be null when count is zero. */
CRYWNLIB_API CATALYST_RESULT crywn_window_set_icons(
    CRYWNLIB_WINDOW* window,
    const CRYWNLIB_WINDOW_ICON* icons,
    CATALYST_NUINT count
);

/** Request input focus; system policy may deny the request. */
CRYWNLIB_API CATALYST_RESULT crywn_window_request_focus(CRYWNLIB_WINDOW* window);

/** Request the user's attention. */
CRYWNLIB_API CATALYST_RESULT crywn_window_request_attention(CRYWNLIB_WINDOW* window);

/** Minimize the window. */
CRYWNLIB_API CATALYST_RESULT crywn_window_minimize(CRYWNLIB_WINDOW* window);

/** Maximize the window. */
CRYWNLIB_API CATALYST_RESULT crywn_window_maximize(CRYWNLIB_WINDOW* window);

/** Restore a minimized or maximized window. */
CRYWNLIB_API CATALYST_RESULT crywn_window_restore(CRYWNLIB_WINDOW* window);

/** Show a hidden window. */
CRYWNLIB_API CATALYST_RESULT crywn_window_show(CRYWNLIB_WINDOW* window);

/** Hide a shown window. */
CRYWNLIB_API CATALYST_RESULT crywn_window_hide(CRYWNLIB_WINDOW* window);

/** Request native closure, allowing closing subscribers to cancel where supported. */
CRYWNLIB_API CATALYST_RESULT crywn_window_close(CRYWNLIB_WINDOW* window);

/** Close the native window without invoking closing; retain the logical window until free. */
CRYWNLIB_API CATALYST_RESULT crywn_window_exit(CRYWNLIB_WINDOW* window);

/** Wait until the window closes. The owning thread must continue servicing native events
 * and dispatcher work; do not block its progress from a callback. */
CRYWNLIB_API CATALYST_RESULT crywn_window_wait(CRYWNLIB_WINDOW* window);

#endif

#ifdef __cplusplus
} /* extern C */
#endif
#endif /* CRYWNLIB_H */
