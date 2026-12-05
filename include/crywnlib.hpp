#ifndef CRYWNLIB_HPP
#define CRYWNLIB_HPP
#include "crywnlib.h"
#include "cattrlib.hpp"

namespace catalyst {
namespace window {

/* See crywnlib.h for shared contracts. */

/* -------------------------------------------------------------------------------------------------
 * C++ API :: WINDOW DEFINITIONS
 * ------------------------------------------------------------------------------------------------- */

/** A logical, interactive, visual or graphical window into the system. */
typedef ::CRYWNLIB_WINDOW WINDOW;
static const UINT WINDOW_DEFAULT_WIDTH = CRYWNLIB_WINDOW_DEFAULT_WIDTH;
static const UINT WINDOW_DEFAULT_HEIGHT = CRYWNLIB_WINDOW_DEFAULT_HEIGHT;
static const UTF8 WINDOW_DEFAULT_TITLE = (UTF8) CRYWNLIB_WINDOW_DEFAULT_TITLE;
static const NUINT WINDOW_DEFAULT_DISPATCHER_CAPACITY = CRYWNLIB_WINDOW_DEFAULT_DISPATCHER_CAPACITY;

/** Options for constructing a window. */
typedef ::CRYWNLIB_WINDOW_OPTIONS WINDOW_OPTIONS;

/* -------------------------------------------------------------------------------------------------
 * C++ API :: WINDOW EVENTS
 * ------------------------------------------------------------------------------------------------- */

/** Identifies an event owned by a window. */
typedef ::CRYWNLIB_WINDOW_EVENT WINDOW_EVENT;

static const WINDOW_EVENT WINDOW_EVENT_CREATED = CRYWNLIB_WINDOW_EVENT_CREATED;
static const WINDOW_EVENT WINDOW_EVENT_RESIZED = CRYWNLIB_WINDOW_EVENT_RESIZED;
static const WINDOW_EVENT WINDOW_EVENT_SHOWN = CRYWNLIB_WINDOW_EVENT_SHOWN;
static const WINDOW_EVENT WINDOW_EVENT_HIDDEN = CRYWNLIB_WINDOW_EVENT_HIDDEN;
static const WINDOW_EVENT WINDOW_EVENT_CLOSING = CRYWNLIB_WINDOW_EVENT_CLOSING;
static const WINDOW_EVENT WINDOW_EVENT_DISPOSING = CRYWNLIB_WINDOW_EVENT_DISPOSING;
static const WINDOW_EVENT WINDOW_EVENT_CLOSED = CRYWNLIB_WINDOW_EVENT_CLOSED;
/** Arguments passed to closing subscribers. */
typedef ::CRYWNLIB_WINDOW_CLOSING_ARGS WINDOW_CLOSING_ARGS;

/* -------------------------------------------------------------------------------------------------
 * C++ API :: WINDOW PROPERTY READERS
 * ------------------------------------------------------------------------------------------------- */

/** Receives a window-owned title within a scoped callback. */
typedef ::CRYWNLIB_WINDOW_TITLE_READER WINDOW_TITLE_READER;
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

/** Read the window-owned terminated UTF-8 title within a scoped callback. */
inline RESULT window_get_title(const WINDOW* window, WINDOW_TITLE_READER reader, POINTERW context) {
    return ::crywn_window_get_title(window, reader, context);
}

/** Set the title from terminated UTF-8; retain no caller-owned title storage. */
inline RESULT window_set_title(WINDOW* window, UTF8 title) {
    return ::crywn_window_set_title(window, title);
}

/** Retrieve current window dimensions. */
inline RESULT window_get_size(const WINDOW* window, UINT* width, UINT* height) {
    return ::crywn_window_get_size(window, width, height);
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

/** Set the window dimensions. */
inline RESULT window_set_size(WINDOW* window, UINT width, UINT height) {
    return ::crywn_window_set_size(window, width, height);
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

/** Pump the desktop backend on the host thread without waiting. */
inline RESULT window_pump() {
    return ::crywn_window_pump();
}

} /* namespace window */
} /* namespace catalyst */
#endif /* CRYWNLIB_HPP */
