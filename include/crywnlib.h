#ifndef CRYWNLIB_H
#define CRYWNLIB_H
#include "catalyst.h"

#if !CATALYST_SUPPORTS_32BIT
    #error "CRYWNLIB requires 32-bit support."
#endif

#include "cattrlib.h"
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
#elif defined(CRYWNLIB_EXPORTS) && (defined(__GNUC__) || defined(__clang__))
    #define CRYWNLIB_API __attribute__((visibility("default")))
#else
    #define CRYWNLIB_API
#endif

/* -------------------------------------------------------------------------------------------------
 * C API :: WINDOW DEFINITIONS
 * ------------------------------------------------------------------------------------------------- */

/** A logical, interactive, visual or graphical window into the system. */
typedef struct CRYWNLIB_WINDOW CRYWNLIB_WINDOW;

#define CRYWNLIB_WINDOW_DEFAULT_WIDTH  800
#define CRYWNLIB_WINDOW_DEFAULT_HEIGHT 450
#define CRYWNLIB_WINDOW_DEFAULT_TITLE  "Catalyst Window"
#define CRYWNLIB_WINDOW_DEFAULT_DISPATCHER_CAPACITY 64

/** Options for constructing a window. */
typedef struct CRYWNLIB_WINDOW_OPTIONS {
    CATTRLIB_DISPATCHER* dispatcher;
    CATALYST_UINT width;
    CATALYST_UINT height;
    CATALYST_UTF8 title;
    CATALYST_BOOL hidden;
    CATALYST_BOOL resizable;
    CATALYST_BOOL decorated;
} CRYWNLIB_WINDOW_OPTIONS;

/* -------------------------------------------------------------------------------------------------
 * C API :: WINDOW EVENTS
 * ------------------------------------------------------------------------------------------------- */

/** Identifies an event owned by a window. */
typedef CATALYST_BYTE CRYWNLIB_WINDOW_EVENT;

#define CRYWNLIB_WINDOW_EVENT_CREATED     0x01
#define CRYWNLIB_WINDOW_EVENT_RESIZED     0x03
#define CRYWNLIB_WINDOW_EVENT_SHOWN       0x0B
#define CRYWNLIB_WINDOW_EVENT_HIDDEN      0x0C
#define CRYWNLIB_WINDOW_EVENT_CLOSING     0x0D
#define CRYWNLIB_WINDOW_EVENT_DISPOSING   0x0E
#define CRYWNLIB_WINDOW_EVENT_CLOSED      0x0F

/** Arguments passed to closing subscribers, who may set cancel to true but never clear it. */
typedef struct CRYWNLIB_WINDOW_CLOSING_ARGS {
    CRYWNLIB_WINDOW* window;
    CATALYST_BOOL cancel;
} CRYWNLIB_WINDOW_CLOSING_ARGS;

/* -------------------------------------------------------------------------------------------------
 * C API :: WINDOW PROPERTY READERS
 * ------------------------------------------------------------------------------------------------- */

/** Receives window-owned terminated UTF-8 valid for the duration of the callback. */
typedef void (*CRYWNLIB_WINDOW_TITLE_READER)(CATMMLIB_POINTERW context, CATALYST_UTF8 title);

/* -------------------------------------------------------------------------------------------------
 * C API :: LIFETIME OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Initialize writable options with defaults, selecting a window-owned dispatcher. */
CRYWNLIB_API void crywn_window_options_init(CRYWNLIB_WINDOW_OPTIONS* options);

/** Allocate a logical window and its resources, using defaults for null options and owning a dispatcher on the calling thread unless one is supplied; failure outputs null unless cleanup fails (free only). */
CRYWNLIB_API CATALYST_RESULT crywn_window_init(CRYWNLIB_WINDOW** window, const CRYWNLIB_WINDOW_OPTIONS* options);

/** Create the native window on the host thread and raise Created before processing its native events. */
CRYWNLIB_API CATALYST_RESULT crywn_window_create(CRYWNLIB_WINDOW* window);

/** Release the window and all owned resources on its associated thread after users finish, forcing native closure if necessary; failure retains the pointer for cleanup retry only. */
CRYWNLIB_API CATALYST_RESULT crywn_window_free(CRYWNLIB_WINDOW* window);

/* -------------------------------------------------------------------------------------------------
 * C API :: EVENT OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Subscribe an operation and borrowed context to a window-owned event on its associated thread. */
CRYWNLIB_API CATALYST_RESULT crywn_window_subscribe(CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_EVENT event, CATTRLIB_POINTERX operation, CATMMLIB_POINTERW context);

/** Unsubscribe the last matching operation and context from a window-owned event, with absence a successful no-op. */
CRYWNLIB_API CATALYST_RESULT crywn_window_unsubscribe(CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_EVENT event, CATTRLIB_POINTERX operation, CATMMLIB_POINTERW context);

/* -------------------------------------------------------------------------------------------------
 * C API :: PROPERTY OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Borrow the associated dispatcher until window release without independently closing or freeing a window-owned dispatcher. */
CRYWNLIB_API CATTRLIB_DISPATCHER* crywn_window_get_dispatcher(const CRYWNLIB_WINDOW* window);

/** Read the window-owned terminated UTF-8 title within a scoped callback. */
CRYWNLIB_API CATALYST_RESULT crywn_window_get_title(const CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_TITLE_READER reader, CATMMLIB_POINTERW context);

/** Set the title from terminated UTF-8; retain no caller-owned title storage. */
CRYWNLIB_API CATALYST_RESULT crywn_window_set_title(CRYWNLIB_WINDOW* window, CATALYST_UTF8 title);

/** Retrieve current window dimensions in logical desktop units. */
CRYWNLIB_API CATALYST_RESULT crywn_window_get_size(const CRYWNLIB_WINDOW* window, CATALYST_UINT* width, CATALYST_UINT* height);

/** Determine on the host thread whether the created window is shown. */
CRYWNLIB_API CATALYST_BOOL crywn_window_is_visible(const CRYWNLIB_WINDOW* window);

/** Determine on the host thread whether the created window is hidden. */
CRYWNLIB_API CATALYST_BOOL crywn_window_is_hidden(const CRYWNLIB_WINDOW* window);

/** Determine on the host thread whether the window has completed native teardown. */
CRYWNLIB_API CATALYST_BOOL crywn_window_is_closed(const CRYWNLIB_WINDOW* window);

/* -------------------------------------------------------------------------------------------------
 * C API :: WINDOW OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Set the window dimensions. */
CRYWNLIB_API CATALYST_RESULT crywn_window_set_size(CRYWNLIB_WINDOW* window, CATALYST_UINT width, CATALYST_UINT height);

/** Show a hidden window. */
CRYWNLIB_API CATALYST_RESULT crywn_window_show(CRYWNLIB_WINDOW* window);

/** Hide a shown window. */
CRYWNLIB_API CATALYST_RESULT crywn_window_hide(CRYWNLIB_WINDOW* window);

/** Request native closure, allowing closing subscribers to cancel where supported. */
CRYWNLIB_API CATALYST_RESULT crywn_window_close(CRYWNLIB_WINDOW* window);

/** Close the native window without invoking closing; retain the logical window until free. */
CRYWNLIB_API CATALYST_RESULT crywn_window_exit(CRYWNLIB_WINDOW* window);

/** Pump up to 64 native events on the host thread without waiting. */
CRYWNLIB_API CATALYST_RESULT crywn_window_pump(void);

#ifdef __cplusplus
} /* extern C */
#endif
#endif /* CRYWNLIB_H */
