#ifndef CRYWNLIB_HPP
#define CRYWNLIB_HPP
#include "crywnlib.h"
#include "cattrlib.hpp"
#include "crydplib.hpp"

namespace catalyst {
namespace window {

/* See crywnlib.h for shared contracts. */

/* -------------------------------------------------------------------------------------------------
 * C++ API :: WINDOW DEFINITIONS
 * ------------------------------------------------------------------------------------------------- */

/** A logical, interactive, visual or graphical window into the system. */
typedef ::CRYWNLIB_WINDOW WINDOW;
/** The fullscreen mode of a window. */
typedef ::CRYWNLIB_WINDOW_FULLSCREEN_MODE WINDOW_FULLSCREEN_MODE;

static const WINDOW_FULLSCREEN_MODE WINDOW_FULLSCREEN_MODE_WINDOWED = CRYWNLIB_WINDOW_FULLSCREEN_MODE_WINDOWED;
static const WINDOW_FULLSCREEN_MODE WINDOW_FULLSCREEN_MODE_BORDERLESS = CRYWNLIB_WINDOW_FULLSCREEN_MODE_BORDERLESS;
static const WINDOW_FULLSCREEN_MODE WINDOW_FULLSCREEN_MODE_FULLSCREEN = CRYWNLIB_WINDOW_FULLSCREEN_MODE_FULLSCREEN;

static const UINT WINDOW_DEFAULT_WIDTH = CRYWNLIB_WINDOW_DEFAULT_WIDTH;
static const UINT WINDOW_DEFAULT_HEIGHT = CRYWNLIB_WINDOW_DEFAULT_HEIGHT;
static const UTF8 WINDOW_DEFAULT_TITLE = (UTF8) CRYWNLIB_WINDOW_DEFAULT_TITLE;

/** An icon for a window, represented by RGBA pixels. */
typedef ::CRYWNLIB_WINDOW_ICON WINDOW_ICON;
/** Options for constructing a window. */
typedef ::CRYWNLIB_WINDOW_OPTIONS WINDOW_OPTIONS;

/* -------------------------------------------------------------------------------------------------
 * C++ API :: WINDOW EVENTS
 * ------------------------------------------------------------------------------------------------- */

/** Events owned by a window. */
typedef ::CRYWNLIB_WINDOW_EVENTS WINDOW_EVENTS;
/** Arguments passed to errored subscribers. */
typedef ::CRYWNLIB_WINDOW_ERROR_ARGS WINDOW_ERROR_ARGS;
/** Arguments passed to closing subscribers. */
typedef ::CRYWNLIB_WINDOW_CLOSING_ARGS WINDOW_CLOSING_ARGS;

/* -------------------------------------------------------------------------------------------------
 * C++ API :: LIFETIME OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Initialize writable options with defaults; dispatcher is initially null. */
inline void window_options_init(WINDOW_OPTIONS* options) {
    ::crywn_window_options_init(options);
}

/** Allocate a logical window and its events, copying title and icons; requires a live dispatcher. Failure outputs null unless cleanup fails (free only). */
inline RESULT window_init(WINDOW** window, const WINDOW_OPTIONS* options) {
    return ::crywn_window_init(window, options);
}

/** Create the native window; raise created before processing window events. Failure permits free only. */
inline RESULT window_create(WINDOW* window) {
    return ::crywn_window_create(window);
}

/** Release an initialized, closed or failed window after all borrowers finish; retain the pointer for cleanup retry only on failure. */
inline RESULT window_free(WINDOW* window) {
    return ::crywn_window_free(window);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: EVENT OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Borrow events until free; change subscriptions only at quiescence. Do not independently initialize, invoke, free or replace them. */
inline WINDOW_EVENTS* window_get_events(WINDOW* window) {
    return ::crywn_window_get_events(window);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: PROPERTY OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Borrow the associated dispatcher. */
inline DISPATCHER* window_get_dispatcher(const WINDOW* window) {
    return ::crywn_window_get_dispatcher(window);
}

/** Borrow native handles, primary first, until replacement or teardown; outputs null and zero count without a native window. */
inline void window_get_native_handles(const WINDOW* window, const NINT** handles, NUINT* count) {
    ::crywn_window_get_native_handles(window, handles, count);
}

/** Retrieve the polling interval: zero is passive, positive values are milliseconds, CATALYST_USHORT_MAX is unlimited. */
inline USHORT window_get_poll_rate(const WINDOW* window) {
    return ::crywn_window_get_poll_rate(window);
}

/** Set the polling rate; see crywn_window_get_poll_rate. */
inline RESULT window_set_poll_rate(WINDOW* window, USHORT rate) {
    return ::crywn_window_set_poll_rate(window, rate);
}

/** Borrow a window-owned display snapshot until the next retrieval or close; do not free it. Absence or failure outputs null. */
inline RESULT window_get_display(const WINDOW* window, const display::DISPLAY** display) {
    return ::crywn_window_get_display(window, display);
}

/** Retrieve a borrowed terminated UTF-8 title, valid until title replacement or free. */
inline RESULT window_get_title(const WINDOW* window, UTF8* title) {
    return ::crywn_window_get_title(window, title);
}

/** Set the title from terminated UTF-8; retain no caller-owned title storage. */
inline RESULT window_set_title(WINDOW* window, UTF8 title) {
    return ::crywn_window_set_title(window, title);
}

/** Retrieve the position relative to the top-left of the primary display, in desktop coordinate units. */
inline RESULT window_get_position(const WINDOW* window, DOUBLE* x, DOUBLE* y) {
    return ::crywn_window_get_position(window, x, y);
}

/** Retrieve current window dimensions. */
inline RESULT window_get_size(const WINDOW* window, UINT* width, UINT* height) {
    return ::crywn_window_get_size(window, width, height);
}

/** Retrieve minimum and maximum window dimensions. */
inline RESULT window_get_size_limits(const WINDOW* window, UINT* min_width, UINT* min_height, UINT* max_width, UINT* max_height) {
    return ::crywn_window_get_size_limits(window, min_width, min_height, max_width, max_height);
}

/** Retrieve the current fullscreen mode. */
inline RESULT window_get_fullscreen_mode(const WINDOW* window, WINDOW_FULLSCREEN_MODE* mode) {
    return ::crywn_window_get_fullscreen_mode(window, mode);
}

/** Determine whether the user can resize the window. */
inline BOOL window_is_resizable(const WINDOW* window) {
    return ::crywn_window_is_resizable(window);
}

/** Determine whether the window has system decorations. */
inline BOOL window_is_decorated(const WINDOW* window) {
    return ::crywn_window_is_decorated(window);
}

/** Determine whether the window has input focus. */
inline BOOL window_is_focused(const WINDOW* window) {
    return ::crywn_window_is_focused(window);
}

/** Determine whether the window lacks input focus. */
inline BOOL window_is_unfocused(const WINDOW* window) {
    return ::crywn_window_is_unfocused(window);
}

/** Determine whether the window is minimized. */
inline BOOL window_is_minimized(const WINDOW* window) {
    return ::crywn_window_is_minimized(window);
}

/** Determine whether the window is maximized. */
inline BOOL window_is_maximized(const WINDOW* window) {
    return ::crywn_window_is_maximized(window);
}

/** Determine whether the window is shown, distinct from minimization. */
inline BOOL window_is_visible(const WINDOW* window) {
    return ::crywn_window_is_visible(window);
}

/** Determine whether the window is hidden, distinct from minimization. */
inline BOOL window_is_hidden(const WINDOW* window) {
    return ::crywn_window_is_hidden(window);
}

/** Determine whether native teardown has completed; valid until free. */
inline BOOL window_is_closed(const WINDOW* window) {
    return ::crywn_window_is_closed(window);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: WINDOW OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Set position relative to the top-left of the primary display, in desktop coordinate units. */
inline RESULT window_set_position(WINDOW* window, DOUBLE x, DOUBLE y) {
    return ::crywn_window_set_position(window, x, y);
}

/** Set the window dimensions. */
inline RESULT window_set_size(WINDOW* window, UINT width, UINT height) {
    return ::crywn_window_set_size(window, width, height);
}

/** Set minimum and maximum window dimensions. */
inline RESULT window_set_size_limits(WINDOW* window, UINT min_width, UINT min_height, UINT max_width, UINT max_height) {
    return ::crywn_window_set_size_limits(window, min_width, min_height, max_width, max_height);
}

/** Set fullscreen mode; null display selects the current display, zero dimensions select display defaults. Keep the supplied snapshot live through the call. */
inline RESULT window_set_fullscreen(WINDOW* window, WINDOW_FULLSCREEN_MODE mode, const display::DISPLAY* display, UINT width, UINT height) {
    return ::crywn_window_set_fullscreen(window, mode, display, width, height);
}

/** Set icons from readable RGBA data without retaining caller storage; null icons are allowed when count is zero. */
inline RESULT window_set_icons(WINDOW* window, const WINDOW_ICON* icons, NUINT count) {
    return ::crywn_window_set_icons(window, icons, count);
}

/** Request input focus; system policy may deny the request. */
inline RESULT window_request_focus(WINDOW* window) {
    return ::crywn_window_request_focus(window);
}

/** Request the user's attention. */
inline RESULT window_request_attention(WINDOW* window) {
    return ::crywn_window_request_attention(window);
}

/** Minimize the window. */
inline RESULT window_minimize(WINDOW* window) {
    return ::crywn_window_minimize(window);
}

/** Maximize the window. */
inline RESULT window_maximize(WINDOW* window) {
    return ::crywn_window_maximize(window);
}

/** Restore a minimized or maximized window. */
inline RESULT window_restore(WINDOW* window) {
    return ::crywn_window_restore(window);
}

/** Show a hidden window. */
inline RESULT window_show(WINDOW* window) {
    return ::crywn_window_show(window);
}

/** Hide a shown window. */
inline RESULT window_hide(WINDOW* window) {
    return ::crywn_window_hide(window);
}

/** Request native closure, allowing closing subscribers to cancel where supported. */
inline RESULT window_close(WINDOW* window) {
    return ::crywn_window_close(window);
}

/** Close the native window without invoking closing; retain the logical window until free. */
inline RESULT window_exit(WINDOW* window) {
    return ::crywn_window_exit(window);
}

/** Wait for closure while the owning thread services native events and dispatcher work; do not block its progress from a callback. */
inline RESULT window_wait(WINDOW* window) {
    return ::crywn_window_wait(window);
}

} /* namespace window */
} /* namespace catalyst */
#endif /* CRYWNLIB_HPP */
