#ifndef CRYWNLIB_INTERNAL_HPP
#define CRYWNLIB_INTERNAL_HPP
#if defined(CRYWNLIB_EXPORTS) && !defined(_WIN32) && !defined(__CYGWIN__) && (defined(__GNUC__) || defined(__clang__))
    #pragma GCC visibility push(default)
    #include "crywnlib.h"
    #pragma GCC visibility pop
#else
    #include "crywnlib.h"
#endif
#include "cattrlib.hpp"

struct CRYWNLIB_NATIVE_WINDOW;

struct CRYWNLIB_NATIVE_HOST {
    catalyst::THREAD* thread;
    CRYWNLIB_NATIVE_HOST* next;
};

enum {
    CRYWNLIB_NATIVE_EVENT_NONE,
    CRYWNLIB_NATIVE_EVENT_RESIZED,
    CRYWNLIB_NATIVE_EVENT_SHOWN,
    CRYWNLIB_NATIVE_EVENT_HIDDEN,
    CRYWNLIB_NATIVE_EVENT_REPOSITIONED,
    CRYWNLIB_NATIVE_EVENT_REFRESH,
    CRYWNLIB_NATIVE_EVENT_REDRAW,
    CRYWNLIB_NATIVE_EVENT_FOCUSED,
    CRYWNLIB_NATIVE_EVENT_UNFOCUSED,
    CRYWNLIB_NATIVE_EVENT_MINIMIZED,
    CRYWNLIB_NATIVE_EVENT_MAXIMIZED,
    CRYWNLIB_NATIVE_EVENT_RESTORED,
    CRYWNLIB_NATIVE_EVENT_CLOSE
};

catalyst::BOOL crywn_native_is_host_thread();
void crywn_native_bind_host_thread(CRYWNLIB_NATIVE_HOST* host, catalyst::THREAD* thread);
void crywn_native_unbind_host_thread(CRYWNLIB_NATIVE_HOST* host);
catalyst::BOOL crywn_native_pump();
catalyst::RESULT crywn_native_create(CRYWNLIB_NATIVE_WINDOW** native, const CRYWNLIB_WINDOW_OPTIONS* options, catalyst::UINT* id, catalyst::BOOL opengl);
void crywn_native_destroy(CRYWNLIB_NATIVE_WINDOW* native);
catalyst::BOOL crywn_native_set_title(CRYWNLIB_NATIVE_WINDOW* native, catalyst::UTF8 title);
catalyst::UTF8 crywn_native_get_title(CRYWNLIB_NATIVE_WINDOW* native);
catalyst::BOOL crywn_native_get_size(CRYWNLIB_NATIVE_WINDOW* native, catalyst::UINT* width, catalyst::UINT* height);
catalyst::BOOL crywn_native_set_size(CRYWNLIB_NATIVE_WINDOW* native, catalyst::UINT width, catalyst::UINT height);
catalyst::BOOL crywn_native_set_visible(CRYWNLIB_NATIVE_WINDOW* native, catalyst::BOOL visible);
catalyst::BOOL crywn_native_is_visible(CRYWNLIB_NATIVE_WINDOW* native);
catalyst::BOOL crywn_native_poll(catalyst::UINT* id, catalyst::BYTE* event);

catalyst::BOOL crywn_native_get_position(CRYWNLIB_NATIVE_WINDOW* native, catalyst::DOUBLE* x, catalyst::DOUBLE* y);
catalyst::BOOL crywn_native_set_position(CRYWNLIB_NATIVE_WINDOW* native, catalyst::DOUBLE x, catalyst::DOUBLE y);
catalyst::BOOL crywn_native_set_size_limits(CRYWNLIB_NATIVE_WINDOW* native, catalyst::UINT min_width, catalyst::UINT min_height, catalyst::UINT max_width, catalyst::UINT max_height);
catalyst::BOOL crywn_native_set_fullscreen(CRYWNLIB_NATIVE_WINDOW* native, CRYWNLIB_WINDOW_FULLSCREEN_MODE mode, const CRYDPLIB_DISPLAY* display, catalyst::UINT width, catalyst::UINT height);
catalyst::BOOL crywn_native_set_icons(CRYWNLIB_NATIVE_WINDOW* native, const CRYWNLIB_WINDOW_ICON* icons, catalyst::NUINT count);
catalyst::BOOL crywn_native_request_focus(CRYWNLIB_NATIVE_WINDOW* native);
catalyst::BOOL crywn_native_request_attention(CRYWNLIB_NATIVE_WINDOW* native);
#if defined(CRYWNLIB_SDL3_ATTENTION)
catalyst::BOOL crywn_native_sdl3_request_attention(CRYWNLIB_NATIVE_WINDOW* native, CRYWNLIB_SDL3_ATTENTION_MODE mode);
#endif
catalyst::BOOL crywn_native_minimize(CRYWNLIB_NATIVE_WINDOW* native);
catalyst::BOOL crywn_native_maximize(CRYWNLIB_NATIVE_WINDOW* native);
catalyst::BOOL crywn_native_restore(CRYWNLIB_NATIVE_WINDOW* native);
catalyst::BOOL crywn_native_is_focused(CRYWNLIB_NATIVE_WINDOW* native);
catalyst::BOOL crywn_native_is_minimized(CRYWNLIB_NATIVE_WINDOW* native);
catalyst::BOOL crywn_native_is_maximized(CRYWNLIB_NATIVE_WINDOW* native);
catalyst::NUINT crywn_native_get_handles(CRYWNLIB_NATIVE_WINDOW* native, catalyst::NINT* handles, catalyst::NUINT capacity);
catalyst::BOOL crywn_native_get_display_geometry(CRYWNLIB_NATIVE_WINDOW* native, catalyst::DOUBLE* x, catalyst::DOUBLE* y, catalyst::UINT* width, catalyst::UINT* height);

#if defined(CRYWNLIB_GLFW_OPENGL)
enum { CRYWNLIB_GLFW_GET_TIME = 0x22 };
catalyst::BOOL crywn_native_opengl_make_current(CRYWNLIB_NATIVE_WINDOW* native);
catalyst::BOOL crywn_native_opengl_get_framebuffer_size(CRYWNLIB_NATIVE_WINDOW* native, catalyst::UINT* width, catalyst::UINT* height);
catalyst::BOOL crywn_native_opengl_present(CRYWNLIB_NATIVE_WINDOW* native);
catalyst::BOOL crywn_native_opengl_set_vsync(catalyst::BOOL enabled);
#endif

#if defined(CRYWNLIB_GLFW_OPENGL) && (defined(__APPLE__) && defined(__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__) && (defined(__aarch64__) || defined(__arm64__)))
    #define CRYWNLIB_GLFW_OPENGL_APPLE_SILICON 1
#endif
#if defined(CRYWNLIB_GLFW_OPENGL) && ((defined(__linux__) && defined(__x86_64__) && !defined(__ILP32__) && !defined(__ANDROID__)) || defined(CRYWNLIB_GLFW_OPENGL_APPLE_SILICON))
    #define CRYWNLIB_GLFW_OPENGL_LOAN 1
#endif
#if defined(CRYWNLIB_GLFW_OPENGL_LOAN)
catalyst::BOOL crywn_native_opengl_detach();
CRYWNLIB_GLFW_OPENGL_PROC crywn_native_opengl_get_diagnostic_proc(CRYWNLIB_GLFW_OPENGL_DIAGNOSTIC_PROC selector);
catalyst::BOOL crywn_native_opengl_has_debug_extension(CRYWNLIB_GLFW_OPENGL_DEBUG_EXTENSION selector);
#endif

#endif
