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

#define CRYWNLIB_WINDOW_DEFAULT_WIDTH  800
#define CRYWNLIB_WINDOW_DEFAULT_HEIGHT 450
#define CRYWNLIB_WINDOW_DEFAULT_TITLE  "Catalyst Window"
#define CRYWNLIB_WINDOW_DEFAULT_DISPATCHER_CAPACITY 64

/** An icon for a window; pixels contain width * height consecutive RGBA byte tuples; size is the readable byte extent. */
typedef struct CRYWNLIB_WINDOW_ICON {
    CATALYST_UINT width;
    CATALYST_UINT height;
    const CATALYST_BYTE* pixels;
    CATALYST_NUINT size;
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

/** Identifies an event owned by a window; interacted is reserved until its payload is defined. */
typedef CATALYST_BYTE CRYWNLIB_WINDOW_EVENT;

#define CRYWNLIB_WINDOW_EVENT_ERRORED     0x00
#define CRYWNLIB_WINDOW_EVENT_CREATED     0x01
#define CRYWNLIB_WINDOW_EVENT_REPOSITIONED 0x02
#define CRYWNLIB_WINDOW_EVENT_RESIZED     0x03
#define CRYWNLIB_WINDOW_EVENT_REFRESH     0x04
#define CRYWNLIB_WINDOW_EVENT_REDRAW      0x05
#define CRYWNLIB_WINDOW_EVENT_FOCUSED     0x06
#define CRYWNLIB_WINDOW_EVENT_UNFOCUSED   0x07
#define CRYWNLIB_WINDOW_EVENT_MINIMIZED   0x08
#define CRYWNLIB_WINDOW_EVENT_MAXIMIZED   0x09
#define CRYWNLIB_WINDOW_EVENT_RESTORED    0x0A
#define CRYWNLIB_WINDOW_EVENT_SHOWN       0x0B
#define CRYWNLIB_WINDOW_EVENT_HIDDEN      0x0C
#define CRYWNLIB_WINDOW_EVENT_CLOSING     0x0D
#define CRYWNLIB_WINDOW_EVENT_DISPOSING   0x0E
#define CRYWNLIB_WINDOW_EVENT_CLOSED      0x0F
#define CRYWNLIB_WINDOW_EVENT_INTERACTED  0x10

/** Arguments passed to errored subscribers. */
typedef struct CRYWNLIB_WINDOW_ERROR_ARGS {
    CRYWNLIB_WINDOW* window;
    CATALYST_RESULT result;
} CRYWNLIB_WINDOW_ERROR_ARGS;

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

/** Receives window-owned native handle values valid for the duration of the callback. */
typedef void (*CRYWNLIB_WINDOW_NATIVE_HANDLES_READER)(CATMMLIB_POINTERW context, const CATALYST_NINT* handles, CATALYST_NUINT count);

/** Receives a window-owned display snapshot or null for ordinary absence. */
typedef void (*CRYWNLIB_WINDOW_DISPLAY_READER)(CATMMLIB_POINTERW context, const CRYDPLIB_DISPLAY* display);

/* See the draft window contracts in the API Reference for shared lifecycle and thread requirements. */

/* -------------------------------------------------------------------------------------------------
 * C API :: LIFETIME OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Initialize writable options with defaults, selecting a window-owned dispatcher. */
CRYWNLIB_API void crywn_window_options_init(CRYWNLIB_WINDOW_OPTIONS* options);

/** Allocate a logical window and its resources, using defaults for null options and owning a dispatcher on the calling thread unless one is supplied; failure outputs null unless cleanup fails (free only). */
CRYWNLIB_API CATALYST_RESULT crywn_window_init(CRYWNLIB_WINDOW** window, const CRYWNLIB_WINDOW_OPTIONS* options);

/** Create the native window on its associated thread and raise created before processing window events; failure permits free only. */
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

/** Read window-owned native handles, primary first, within a scoped callback receiving null and zero count without a native window. */
CRYWNLIB_API CATALYST_RESULT crywn_window_get_native_handles(const CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_NATIVE_HANDLES_READER reader, CATMMLIB_POINTERW context);

/** Retrieve the polling interval: zero is passive, positive values are milliseconds, CATALYST_USHORT_MAX is unlimited. */
CRYWNLIB_API CATALYST_USHORT crywn_window_get_poll_rate(const CRYWNLIB_WINDOW* window);

/** Set the polling rate; see crywn_window_get_poll_rate. */
CRYWNLIB_API CATALYST_RESULT crywn_window_set_poll_rate(CRYWNLIB_WINDOW* window, CATALYST_USHORT rate);

/** Read a window-owned display snapshot within a scoped callback receiving null for ordinary absence. */
CRYWNLIB_API CATALYST_RESULT crywn_window_get_display(const CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_DISPLAY_READER reader, CATMMLIB_POINTERW context);

/** Read the window-owned terminated UTF-8 title within a scoped callback. */
CRYWNLIB_API CATALYST_RESULT crywn_window_get_title(const CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_TITLE_READER reader, CATMMLIB_POINTERW context);

/** Set the title from terminated UTF-8; retain no caller-owned title storage. */
CRYWNLIB_API CATALYST_RESULT crywn_window_set_title(CRYWNLIB_WINDOW* window, CATALYST_UTF8 title);

/** Retrieve the position relative to the top-left of the primary display, in desktop coordinate units. */
CRYWNLIB_API CATALYST_RESULT crywn_window_get_position(const CRYWNLIB_WINDOW* window, CATALYST_DOUBLE* x, CATALYST_DOUBLE* y);

/** Retrieve current window dimensions. */
CRYWNLIB_API CATALYST_RESULT crywn_window_get_size(const CRYWNLIB_WINDOW* window, CATALYST_UINT* width, CATALYST_UINT* height);

/** Retrieve minimum and maximum window dimensions. */
CRYWNLIB_API CATALYST_RESULT crywn_window_get_size_limits(const CRYWNLIB_WINDOW* window, CATALYST_UINT* min_width, CATALYST_UINT* min_height, CATALYST_UINT* max_width, CATALYST_UINT* max_height);

/** Retrieve the current fullscreen mode. */
CRYWNLIB_API CRYWNLIB_WINDOW_FULLSCREEN_MODE crywn_window_get_fullscreen_mode(const CRYWNLIB_WINDOW* window);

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
CRYWNLIB_API CATALYST_RESULT crywn_window_set_size_limits(CRYWNLIB_WINDOW* window, CATALYST_UINT min_width, CATALYST_UINT min_height, CATALYST_UINT max_width, CATALYST_UINT max_height);

/** Set fullscreen mode with a live snapshot (null selects the current display) and dimensions (zero selects display defaults). */
CRYWNLIB_API CATALYST_RESULT crywn_window_set_fullscreen(CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_FULLSCREEN_MODE mode, const CRYDPLIB_DISPLAY* display, CATALYST_UINT width, CATALYST_UINT height);

/** Set icons from readable RGBA data without retaining caller storage; null icons are allowed when count is zero. */
CRYWNLIB_API CATALYST_RESULT crywn_window_set_icons(CRYWNLIB_WINDOW* window, const CRYWNLIB_WINDOW_ICON* icons, CATALYST_NUINT count);

/** Request input focus; system policy may deny the request. */
CRYWNLIB_API CATALYST_RESULT crywn_window_request_focus(CRYWNLIB_WINDOW* window);

/** Request the user's attention. */
CRYWNLIB_API CATALYST_RESULT crywn_window_request_attention(CRYWNLIB_WINDOW* window);

#if defined(CRYWNLIB_SDL3_ATTENTION)
/** The mode of an SDL3 attention request. */
typedef CATALYST_BYTE CRYWNLIB_SDL3_ATTENTION_MODE;

#define CRYWNLIB_SDL3_ATTENTION_CANCEL        0x00
#define CRYWNLIB_SDL3_ATTENTION_BRIEFLY       0x01
#define CRYWNLIB_SDL3_ATTENTION_UNTIL_FOCUSED 0x02

/** Request or cancel attention using the specified SDL3 mode. */
CRYWNLIB_API CATALYST_RESULT crywn_sdl3_window_request_attention(CRYWNLIB_WINDOW* window, CRYWNLIB_SDL3_ATTENTION_MODE mode);
#endif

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

/** Wait for closure, servicing native events and dispatcher work on the owning thread or waiting for completion on another thread; invalid from callbacks. */
CRYWNLIB_API CATALYST_RESULT crywn_window_wait(CRYWNLIB_WINDOW* window);

/* -------------------------------------------------------------------------------------------------
 * C API :: GLFW OPENGL CONNECTOR
 * ------------------------------------------------------------------------------------------------- */

/** Create the window with a GLFW-managed OpenGL context instead of the default no-client-API window. */
CRYWNLIB_API CATALYST_RESULT crywn_glfw_window_create_opengl(CRYWNLIB_WINDOW* window);

/** Make the window's OpenGL context current on the owning thread. */
CRYWNLIB_API CATALYST_RESULT crywn_glfw_opengl_make_current(CRYWNLIB_WINDOW* window);

/** Read the native framebuffer width and height in pixels. */
CRYWNLIB_API CATALYST_RESULT crywn_glfw_opengl_get_framebuffer_size(CRYWNLIB_WINDOW* window, CATALYST_UINT* width, CATALYST_UINT* height);

/** Present the window's current OpenGL framebuffer. */
CRYWNLIB_API CATALYST_RESULT crywn_glfw_opengl_present(CRYWNLIB_WINDOW* window);

/** Make the window context current and request a swap interval of one or zero. */
CRYWNLIB_API CATALYST_RESULT crywn_glfw_opengl_set_vsync(CRYWNLIB_WINDOW* window, CATALYST_BOOL enabled);

#if CATALYST_SUPPORTS_64BIT
/** Read the monotonic GLFW timer value and its frequency in ticks per second. */
CRYWNLIB_API CATALYST_RESULT crywn_glfw_opengl_get_time(CATALYST_ULONG* ticks, CATALYST_ULONG* frequency);
#endif

/** Service one nonblocking turn of native events and dispatcher work on the owning thread. */
CRYWNLIB_API CATALYST_RESULT crywn_glfw_opengl_pump(CRYWNLIB_WINDOW* window);

#if (defined(__linux__) && defined(__x86_64__) && !defined(__ILP32__) && !defined(__ANDROID__)) || (defined(__APPLE__) && defined(__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__) && (defined(__aarch64__) || defined(__arm64__)))
/** A window context borrowed exclusively by one render thread. */
typedef struct CRYWNLIB_GLFW_OPENGL_CONTEXT CRYWNLIB_GLFW_OPENGL_CONTEXT;

/** An OpenGL entry point with its native signature erased until cast by the caller. */
typedef void (*CRYWNLIB_GLFW_OPENGL_PROC)(void);

/** A fixed selector for a diagnostic entry point. */
typedef CATALYST_BYTE CRYWNLIB_GLFW_OPENGL_DIAGNOSTIC_PROC;

/** A fixed selector for an OpenGL debug extension. */
typedef CATALYST_BYTE CRYWNLIB_GLFW_OPENGL_DEBUG_EXTENSION;

#define CRYWNLIB_GLFW_OPENGL_PROC_GET_INTEGER                0x01
#define CRYWNLIB_GLFW_OPENGL_PROC_ENABLE                     0x02
#define CRYWNLIB_GLFW_OPENGL_PROC_CHECK_FRAMEBUFFER_STATUS   0x03
#define CRYWNLIB_GLFW_OPENGL_PROC_DEBUG_MESSAGE_CALLBACK     0x04
#define CRYWNLIB_GLFW_OPENGL_PROC_DEBUG_MESSAGE_CONTROL      0x05
#define CRYWNLIB_GLFW_OPENGL_PROC_DEBUG_MESSAGE_CALLBACK_ARB 0x06
#define CRYWNLIB_GLFW_OPENGL_PROC_DEBUG_MESSAGE_CONTROL_ARB  0x07
#define CRYWNLIB_GLFW_OPENGL_PROC_DISABLE                    0x08

#define CRYWNLIB_GLFW_OPENGL_EXTENSION_KHR_DEBUG             0x01
#define CRYWNLIB_GLFW_OPENGL_EXTENSION_ARB_DEBUG_OUTPUT      0x02
#define CRYWNLIB_GLFW_OPENGL_EXTENSION_ARB_FRAMEBUFFER_OBJECT 0x03

/** Lend the native OpenGL context to one render thread. */
CRYWNLIB_API CATALYST_RESULT crywn_glfw_opengl_context_acquire(CRYWNLIB_WINDOW* window, CRYWNLIB_GLFW_OPENGL_CONTEXT** context);

/** Bind the borrowed context on the render thread. */
CRYWNLIB_API CATALYST_RESULT crywn_glfw_opengl_context_bind(CRYWNLIB_GLFW_OPENGL_CONTEXT* context);

/** Find a fixed diagnostic entry point for the current borrowed context. */
CRYWNLIB_API CRYWNLIB_GLFW_OPENGL_PROC crywn_glfw_opengl_get_diagnostic_proc(CRYWNLIB_GLFW_OPENGL_CONTEXT* context, CRYWNLIB_GLFW_OPENGL_DIAGNOSTIC_PROC selector);

/** Query a fixed debug extension for the current borrowed context. */
CRYWNLIB_API CATALYST_BOOL crywn_glfw_opengl_has_debug_extension(CRYWNLIB_GLFW_OPENGL_CONTEXT* context, CRYWNLIB_GLFW_OPENGL_DEBUG_EXTENSION selector);

/** Request a swap interval on the bound render context. */
CRYWNLIB_API CATALYST_RESULT crywn_glfw_opengl_context_set_vsync(CRYWNLIB_GLFW_OPENGL_CONTEXT* context, CATALYST_BOOL enabled);

/** Present the borrowed context's framebuffer. */
CRYWNLIB_API CATALYST_RESULT crywn_glfw_opengl_context_present(CRYWNLIB_GLFW_OPENGL_CONTEXT* context);

/** Detach the borrowed context from the render thread. */
CRYWNLIB_API CATALYST_RESULT crywn_glfw_opengl_context_detach(CRYWNLIB_GLFW_OPENGL_CONTEXT* context);

/** Return the detached context to the owner after rendering has joined. */
CRYWNLIB_API CATALYST_RESULT crywn_glfw_opengl_context_release(CRYWNLIB_WINDOW* window, CRYWNLIB_GLFW_OPENGL_CONTEXT* context);

#endif

#ifdef __cplusplus
} /* extern C */
#endif
#endif /* CRYWNLIB_H */
