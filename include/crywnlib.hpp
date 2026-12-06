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
static const NUINT WINDOW_DEFAULT_DISPATCHER_CAPACITY = CRYWNLIB_WINDOW_DEFAULT_DISPATCHER_CAPACITY;

/** An icon for a window, represented by RGBA pixels. */
typedef ::CRYWNLIB_WINDOW_ICON WINDOW_ICON;
/** Options for constructing a window. */
typedef ::CRYWNLIB_WINDOW_OPTIONS WINDOW_OPTIONS;

/* -------------------------------------------------------------------------------------------------
 * C++ API :: WINDOW EVENTS
 * ------------------------------------------------------------------------------------------------- */

/** Identifies an event owned by a window. */
typedef ::CRYWNLIB_WINDOW_EVENT WINDOW_EVENT;

static const WINDOW_EVENT WINDOW_EVENT_ERRORED = CRYWNLIB_WINDOW_EVENT_ERRORED;
static const WINDOW_EVENT WINDOW_EVENT_CREATED = CRYWNLIB_WINDOW_EVENT_CREATED;
static const WINDOW_EVENT WINDOW_EVENT_REPOSITIONED = CRYWNLIB_WINDOW_EVENT_REPOSITIONED;
static const WINDOW_EVENT WINDOW_EVENT_RESIZED = CRYWNLIB_WINDOW_EVENT_RESIZED;
static const WINDOW_EVENT WINDOW_EVENT_REFRESH = CRYWNLIB_WINDOW_EVENT_REFRESH;
static const WINDOW_EVENT WINDOW_EVENT_REDRAW = CRYWNLIB_WINDOW_EVENT_REDRAW;
static const WINDOW_EVENT WINDOW_EVENT_FOCUSED = CRYWNLIB_WINDOW_EVENT_FOCUSED;
static const WINDOW_EVENT WINDOW_EVENT_UNFOCUSED = CRYWNLIB_WINDOW_EVENT_UNFOCUSED;
static const WINDOW_EVENT WINDOW_EVENT_MINIMIZED = CRYWNLIB_WINDOW_EVENT_MINIMIZED;
static const WINDOW_EVENT WINDOW_EVENT_MAXIMIZED = CRYWNLIB_WINDOW_EVENT_MAXIMIZED;
static const WINDOW_EVENT WINDOW_EVENT_RESTORED = CRYWNLIB_WINDOW_EVENT_RESTORED;
static const WINDOW_EVENT WINDOW_EVENT_SHOWN = CRYWNLIB_WINDOW_EVENT_SHOWN;
static const WINDOW_EVENT WINDOW_EVENT_HIDDEN = CRYWNLIB_WINDOW_EVENT_HIDDEN;
static const WINDOW_EVENT WINDOW_EVENT_CLOSING = CRYWNLIB_WINDOW_EVENT_CLOSING;
static const WINDOW_EVENT WINDOW_EVENT_DISPOSING = CRYWNLIB_WINDOW_EVENT_DISPOSING;
static const WINDOW_EVENT WINDOW_EVENT_CLOSED = CRYWNLIB_WINDOW_EVENT_CLOSED;
static const WINDOW_EVENT WINDOW_EVENT_INTERACTED = CRYWNLIB_WINDOW_EVENT_INTERACTED;
/** Arguments passed to errored subscribers. */
typedef ::CRYWNLIB_WINDOW_ERROR_ARGS WINDOW_ERROR_ARGS;
/** Arguments passed to closing subscribers. */
typedef ::CRYWNLIB_WINDOW_CLOSING_ARGS WINDOW_CLOSING_ARGS;

/* -------------------------------------------------------------------------------------------------
 * C++ API :: WINDOW PROPERTY READERS
 * ------------------------------------------------------------------------------------------------- */

/** Receives a window-owned title within a scoped callback. */
typedef ::CRYWNLIB_WINDOW_TITLE_READER WINDOW_TITLE_READER;
/** Receives window-owned native handles within a scoped callback. */
typedef ::CRYWNLIB_WINDOW_NATIVE_HANDLES_READER WINDOW_NATIVE_HANDLES_READER;
/** Receives a window-owned display snapshot within a scoped callback. */
typedef ::CRYWNLIB_WINDOW_DISPLAY_READER WINDOW_DISPLAY_READER;

/* -------------------------------------------------------------------------------------------------
 * C++ API :: LIFETIME OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Initialize writable options with defaults, selecting a window-owned dispatcher. */
inline void window_options_init(WINDOW_OPTIONS* options) {
    ::crywn_window_options_init(options);
}

/** Allocate a logical window and its resources, using defaults for null options and owning a dispatcher on the calling thread unless one is supplied; failure outputs null unless cleanup fails (free only). */
inline RESULT window_init(WINDOW** window, const WINDOW_OPTIONS* options) {
    return ::crywn_window_init(window, options);
}

/** Create the native window on its associated thread and raise created before processing window events; failure permits free only. */
inline RESULT window_create(WINDOW* window) {
    return ::crywn_window_create(window);
}

/** Release the window and all owned resources on its associated thread after users finish, forcing native closure if necessary; failure retains the pointer for cleanup retry only. */
inline RESULT window_free(WINDOW* window) {
    return ::crywn_window_free(window);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: EVENT OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Subscribe an operation and borrowed context to a window-owned event on its associated thread. */
inline RESULT window_subscribe(WINDOW* window, WINDOW_EVENT event, POINTERX operation, POINTERW context) {
    return ::crywn_window_subscribe(window, event, operation, context);
}

/** Unsubscribe the last matching operation and context from a window-owned event, with absence a successful no-op. */
inline RESULT window_unsubscribe(WINDOW* window, WINDOW_EVENT event, POINTERX operation, POINTERW context) {
    return ::crywn_window_unsubscribe(window, event, operation, context);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: PROPERTY OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Borrow the associated dispatcher until window release without independently closing or freeing a window-owned dispatcher. */
inline DISPATCHER* window_get_dispatcher(const WINDOW* window) {
    return ::crywn_window_get_dispatcher(window);
}

/** Read window-owned native handles, primary first, within a scoped callback receiving null and zero count without a native window. */
inline RESULT window_get_native_handles(const WINDOW* window, WINDOW_NATIVE_HANDLES_READER reader, POINTERW context) {
    return ::crywn_window_get_native_handles(window, reader, context);
}

/** Retrieve the polling interval: zero is passive, positive values are milliseconds, CATALYST_USHORT_MAX is unlimited. */
inline USHORT window_get_poll_rate(const WINDOW* window) {
    return ::crywn_window_get_poll_rate(window);
}

/** Set the polling rate; see crywn_window_get_poll_rate. */
inline RESULT window_set_poll_rate(WINDOW* window, USHORT rate) {
    return ::crywn_window_set_poll_rate(window, rate);
}

/** Read a window-owned display snapshot within a scoped callback receiving null for ordinary absence. */
inline RESULT window_get_display(const WINDOW* window, WINDOW_DISPLAY_READER reader, POINTERW context) {
    return ::crywn_window_get_display(window, reader, context);
}

/** Read the window-owned terminated UTF-8 title within a scoped callback. */
inline RESULT window_get_title(const WINDOW* window, WINDOW_TITLE_READER reader, POINTERW context) {
    return ::crywn_window_get_title(window, reader, context);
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
inline WINDOW_FULLSCREEN_MODE window_get_fullscreen_mode(const WINDOW* window) {
    return ::crywn_window_get_fullscreen_mode(window);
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

/** Set fullscreen mode with a live snapshot (null selects the current display) and dimensions (zero selects display defaults). */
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

#if defined(CRYWNLIB_SDL3_ATTENTION)
/** The mode of an SDL3 attention request. */
typedef ::CRYWNLIB_SDL3_ATTENTION_MODE SDL3_ATTENTION_MODE;

static const SDL3_ATTENTION_MODE SDL3_ATTENTION_CANCEL = CRYWNLIB_SDL3_ATTENTION_CANCEL;
static const SDL3_ATTENTION_MODE SDL3_ATTENTION_BRIEFLY = CRYWNLIB_SDL3_ATTENTION_BRIEFLY;
static const SDL3_ATTENTION_MODE SDL3_ATTENTION_UNTIL_FOCUSED = CRYWNLIB_SDL3_ATTENTION_UNTIL_FOCUSED;

/** Request or cancel attention using the specified SDL3 mode. */
inline RESULT sdl3_window_request_attention(WINDOW* window, SDL3_ATTENTION_MODE mode) {
    return ::crywn_sdl3_window_request_attention(window, mode);
}
#endif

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

/** Wait for closure, servicing native events and dispatcher work on the owning thread or waiting for completion on another thread; invalid from callbacks. */
inline RESULT window_wait(WINDOW* window) {
    return ::crywn_window_wait(window);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: GLFW OPENGL CONNECTOR
 * ------------------------------------------------------------------------------------------------- */

/** Create the window with a GLFW-managed OpenGL context instead of the default no-client-API window. */
inline RESULT glfw_window_create_opengl(WINDOW* window) {
    return ::crywn_glfw_window_create_opengl(window);
}

/** Make the window's OpenGL context current on the owning thread. */
inline RESULT glfw_opengl_make_current(WINDOW* window) {
    return ::crywn_glfw_opengl_make_current(window);
}

/** Read the native framebuffer width and height in pixels. */
inline RESULT glfw_opengl_get_framebuffer_size(WINDOW* window, UINT* width, UINT* height) {
    return ::crywn_glfw_opengl_get_framebuffer_size(window, width, height);
}

/** Present the window's current OpenGL framebuffer. */
inline RESULT glfw_opengl_present(WINDOW* window) {
    return ::crywn_glfw_opengl_present(window);
}

/** Make the window context current and request a swap interval of one or zero. */
inline RESULT glfw_opengl_set_vsync(WINDOW* window, BOOL enabled) {
    return ::crywn_glfw_opengl_set_vsync(window, enabled);
}

#if CATALYST_SUPPORTS_64BIT
/** Read the monotonic GLFW timer value and its frequency in ticks per second. */
inline RESULT glfw_opengl_get_time(ULONG* ticks, ULONG* frequency) {
    return ::crywn_glfw_opengl_get_time(ticks, frequency);
}
#endif

/** Service one nonblocking turn of native events and dispatcher work on the owning thread. */
inline RESULT glfw_opengl_pump(WINDOW* window) {
    return ::crywn_glfw_opengl_pump(window);
}

#if (defined(__linux__) && defined(__x86_64__) && !defined(__ILP32__) && !defined(__ANDROID__)) || (defined(__APPLE__) && defined(__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__) && (defined(__aarch64__) || defined(__arm64__)))
/** A window context borrowed exclusively by one render thread. */
typedef ::CRYWNLIB_GLFW_OPENGL_CONTEXT GLFW_OPENGL_CONTEXT;
typedef ::CRYWNLIB_GLFW_OPENGL_PROC GLFW_OPENGL_PROC;
typedef ::CRYWNLIB_GLFW_OPENGL_DIAGNOSTIC_PROC GLFW_OPENGL_DIAGNOSTIC_PROC;
typedef ::CRYWNLIB_GLFW_OPENGL_DEBUG_EXTENSION GLFW_OPENGL_DEBUG_EXTENSION;

const GLFW_OPENGL_DIAGNOSTIC_PROC GLFW_OPENGL_PROC_GET_INTEGER = CRYWNLIB_GLFW_OPENGL_PROC_GET_INTEGER;
const GLFW_OPENGL_DIAGNOSTIC_PROC GLFW_OPENGL_PROC_ENABLE = CRYWNLIB_GLFW_OPENGL_PROC_ENABLE;
const GLFW_OPENGL_DIAGNOSTIC_PROC GLFW_OPENGL_PROC_CHECK_FRAMEBUFFER_STATUS = CRYWNLIB_GLFW_OPENGL_PROC_CHECK_FRAMEBUFFER_STATUS;
const GLFW_OPENGL_DIAGNOSTIC_PROC GLFW_OPENGL_PROC_DEBUG_MESSAGE_CALLBACK = CRYWNLIB_GLFW_OPENGL_PROC_DEBUG_MESSAGE_CALLBACK;
const GLFW_OPENGL_DIAGNOSTIC_PROC GLFW_OPENGL_PROC_DEBUG_MESSAGE_CONTROL = CRYWNLIB_GLFW_OPENGL_PROC_DEBUG_MESSAGE_CONTROL;
const GLFW_OPENGL_DIAGNOSTIC_PROC GLFW_OPENGL_PROC_DEBUG_MESSAGE_CALLBACK_ARB = CRYWNLIB_GLFW_OPENGL_PROC_DEBUG_MESSAGE_CALLBACK_ARB;
const GLFW_OPENGL_DIAGNOSTIC_PROC GLFW_OPENGL_PROC_DEBUG_MESSAGE_CONTROL_ARB = CRYWNLIB_GLFW_OPENGL_PROC_DEBUG_MESSAGE_CONTROL_ARB;
const GLFW_OPENGL_DIAGNOSTIC_PROC GLFW_OPENGL_PROC_DISABLE = CRYWNLIB_GLFW_OPENGL_PROC_DISABLE;

const GLFW_OPENGL_DEBUG_EXTENSION GLFW_OPENGL_EXTENSION_KHR_DEBUG = CRYWNLIB_GLFW_OPENGL_EXTENSION_KHR_DEBUG;
const GLFW_OPENGL_DEBUG_EXTENSION GLFW_OPENGL_EXTENSION_ARB_DEBUG_OUTPUT = CRYWNLIB_GLFW_OPENGL_EXTENSION_ARB_DEBUG_OUTPUT;
const GLFW_OPENGL_DEBUG_EXTENSION GLFW_OPENGL_EXTENSION_ARB_FRAMEBUFFER_OBJECT = CRYWNLIB_GLFW_OPENGL_EXTENSION_ARB_FRAMEBUFFER_OBJECT;

/** Lend the native OpenGL context to one render thread. */
inline RESULT glfw_opengl_context_acquire(WINDOW* window, GLFW_OPENGL_CONTEXT** context) {
    return ::crywn_glfw_opengl_context_acquire(window, context);
}

/** Bind the borrowed context on the render thread. */
inline RESULT glfw_opengl_context_bind(GLFW_OPENGL_CONTEXT* context) {
    return ::crywn_glfw_opengl_context_bind(context);
}

/** Find a fixed diagnostic entry point for the current borrowed context. */
inline GLFW_OPENGL_PROC glfw_opengl_get_diagnostic_proc(GLFW_OPENGL_CONTEXT* context, GLFW_OPENGL_DIAGNOSTIC_PROC selector) {
    return ::crywn_glfw_opengl_get_diagnostic_proc(context, selector);
}

/** Query a fixed debug extension for the current borrowed context. */
inline BOOL glfw_opengl_has_debug_extension(GLFW_OPENGL_CONTEXT* context, GLFW_OPENGL_DEBUG_EXTENSION selector) {
    return ::crywn_glfw_opengl_has_debug_extension(context, selector);
}

/** Request a swap interval on the bound render context. */
inline RESULT glfw_opengl_context_set_vsync(GLFW_OPENGL_CONTEXT* context, BOOL enabled) {
    return ::crywn_glfw_opengl_context_set_vsync(context, enabled);
}

/** Present the borrowed context's framebuffer. */
inline RESULT glfw_opengl_context_present(GLFW_OPENGL_CONTEXT* context) {
    return ::crywn_glfw_opengl_context_present(context);
}

/** Detach the borrowed context from the render thread. */
inline RESULT glfw_opengl_context_detach(GLFW_OPENGL_CONTEXT* context) {
    return ::crywn_glfw_opengl_context_detach(context);
}

/** Return the detached context to the owner after rendering has joined. */
inline RESULT glfw_opengl_context_release(WINDOW* window, GLFW_OPENGL_CONTEXT* context) {
    return ::crywn_glfw_opengl_context_release(window, context);
}

#endif

} /* namespace window */
} /* namespace catalyst */
#endif /* CRYWNLIB_HPP */
