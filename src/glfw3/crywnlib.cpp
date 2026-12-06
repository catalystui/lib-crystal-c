#include "../crywnlib.internal.hpp"
#include "catmmlib.hpp"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#if defined(_WIN32)
    #if defined(GLFW_APIENTRY_DEFINED)
        #undef APIENTRY
        #undef GLFW_APIENTRY_DEFINED
    #endif
    #include <windows.h>
    #define GLFW_EXPOSE_NATIVE_WIN32
#endif
#if CRYWNLIB_GLFW3_X11
    #include <X11/Xlib.h>
    #include <X11/extensions/Xrandr.h>
    #define GLFW_EXPOSE_NATIVE_X11
#endif
#if CRYWNLIB_GLFW3_WAYLAND
    #define GLFW_EXPOSE_NATIVE_WAYLAND
#endif
#define GLFW_NATIVE_INCLUDE_NONE
#include <GLFW/glfw3native.h>

using namespace catalyst;

#if defined(CRYWNLIB_GLFW_OPENGL_APPLE_SILICON)
void crywn_glfw_cocoa_hint_opengl();
#endif
#if defined(__APPLE__)
NINT crywn_glfw_cocoa_window(GLFWwindow* window);
CATALYST_BOOL crywn_glfw_cocoa_monitor_get_pixel_size(GLFWmonitor* monitor, UINT* width, UINT* height);
#endif

struct CRYWNLIB_NATIVE_WINDOW {
    GLFWwindow* window;
    CRYWNLIB_NATIVE_WINDOW* next;
    UINT id;
    UINT pending_events;
    GLFWmonitor* desktop_monitor;
    GLFWvidmode desktop_mode;
    int windowed_x;
    int windowed_y;
    int windowed_width;
    int windowed_height;
    CATALYST_BOOL close_requested;
    CATALYST_BOOL visible;
};

static CRYWNLIB_NATIVE_HOST* hosts = 0;
static CRYWNLIB_NATIVE_WINDOW* native_windows = 0;
static UINT next_id = 1;

CATALYST_BOOL crywn_native_is_host_thread() {
    // GLFW has no main-thread query; the caller establishes the native main thread.
    if (hosts == 0) return CATALYST_TRUE;
    THREAD* owner = hosts->thread;
    THREAD current;
    RESULT capture = cattr_thread_current(&current, owner->process);
    if (!status_code_is_success(capture.status)) return CATALYST_FALSE;
    CATALYST_BOOL same = cattr_thread_equals(owner, &current);
    RESULT release = cattr_thread_free(&current);
    return same && status_code_is_success(release.status) ? CATALYST_TRUE : CATALYST_FALSE;
}

void crywn_native_bind_host_thread(CRYWNLIB_NATIVE_HOST* host, THREAD* thread) {
    host->thread = thread;
    host->next = hosts;
    hosts = host;
}

void crywn_native_unbind_host_thread(CRYWNLIB_NATIVE_HOST* host) {
    CRYWNLIB_NATIVE_HOST** link = &hosts;
    while (*link != host) link = &(*link)->next;
    *link = host->next;
}

static void native_mark_event(GLFWwindow* window, BYTE event) {
    CRYWNLIB_NATIVE_WINDOW* native = (CRYWNLIB_NATIVE_WINDOW*) glfwGetWindowUserPointer(window);
    native->pending_events |= (UINT) 1 << event;
}

static void native_resize(GLFWwindow* window, int, int) {
    native_mark_event(window, CRYWNLIB_NATIVE_EVENT_RESIZED);
}

static void native_framebuffer_resize(GLFWwindow* window, int, int) {
    native_mark_event(window, CRYWNLIB_NATIVE_EVENT_REDRAW);
}

static void native_reposition(GLFWwindow* window, int, int) {
    native_mark_event(window, CRYWNLIB_NATIVE_EVENT_REPOSITIONED);
}

static void native_refresh(GLFWwindow* window) {
    native_mark_event(window, CRYWNLIB_NATIVE_EVENT_REFRESH);
}

static void native_focus(GLFWwindow* window, int focused) {
    native_mark_event(window, focused ? CRYWNLIB_NATIVE_EVENT_FOCUSED : CRYWNLIB_NATIVE_EVENT_UNFOCUSED);
}

static void native_iconify(GLFWwindow* window, int iconified) {
    native_mark_event(window, iconified ? CRYWNLIB_NATIVE_EVENT_MINIMIZED : CRYWNLIB_NATIVE_EVENT_RESTORED);
}

static void native_maximize(GLFWwindow* window, int maximized) {
    native_mark_event(window, maximized ? CRYWNLIB_NATIVE_EVENT_MAXIMIZED : CRYWNLIB_NATIVE_EVENT_RESTORED);
}

static void native_close_requested(GLFWwindow* window) {
    CRYWNLIB_NATIVE_WINDOW* native = (CRYWNLIB_NATIVE_WINDOW*) glfwGetWindowUserPointer(window);
    glfwSetWindowShouldClose(window, GLFW_FALSE);
    native->close_requested = CATALYST_TRUE;
}

static UINT native_available_id() {
    UINT first = next_id;
    do {
        UINT candidate = next_id;
        next_id = candidate == CATALYST_UINT_MAX ? (UINT) 1 : (UINT) (candidate + (UINT) 1);
        CRYWNLIB_NATIVE_WINDOW* native = native_windows;
        while (native != 0 && native->id != candidate) native = native->next;
        if (native == 0) return candidate;
    } while (next_id != first);
    return 0;
}

static CATALYST_BOOL native_initialize() {
#if CRYWNLIB_GLFW3_NULL
    glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_NULL);
#else
    glfwInitHint(GLFW_PLATFORM, GLFW_ANY_PLATFORM);
#endif
    return glfwInit() == GLFW_TRUE ? CATALYST_TRUE : CATALYST_FALSE;
}

RESULT crywn_native_create(CRYWNLIB_NATIVE_WINDOW** output, const CRYWNLIB_WINDOW_OPTIONS* options, UINT* id, CATALYST_BOOL opengl) {
    UINT identifier = native_available_id();
    if (identifier == 0) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x01, 0x01, 0);

    POINTERW memory;
    RESULT allocation = catmm_alloc(&memory, sizeof(CRYWNLIB_NATIVE_WINDOW));
    if (!status_code_is_success(allocation.status)) return RESULT(allocation.status, 0x01, 0x02, allocation.detail);
    CRYWNLIB_NATIVE_WINDOW* native = (CRYWNLIB_NATIVE_WINDOW*) memory;
    if (native_windows == 0 && !native_initialize()) {
        RESULT release = catmm_free(native);
        if (!status_code_is_success(release.status)) return RESULT(release.status, 0x01, 0x03, release.detail);
        return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, 0x01, 0x04, 0);
    }
    glfwDefaultWindowHints();
    glfwWindowHint(GLFW_CLIENT_API, opengl ? GLFW_OPENGL_API : GLFW_NO_API);
#if defined(CRYWNLIB_GLFW_OPENGL_APPLE_SILICON)
    if (opengl) crywn_glfw_cocoa_hint_opengl();
#endif
    glfwWindowHint(GLFW_VISIBLE, options->hidden ? GLFW_FALSE : GLFW_TRUE);
    glfwWindowHint(GLFW_RESIZABLE, options->resizable ? GLFW_TRUE : GLFW_FALSE);
    glfwWindowHint(GLFW_DECORATED, options->decorated ? GLFW_TRUE : GLFW_FALSE);
    GLFWwindow* window = glfwCreateWindow((int) options->width, (int) options->height, (const char*) options->title, 0, 0);
    if (window == 0) {
        if (native_windows == 0) glfwTerminate();
        RESULT release = catmm_free(native);
        if (!status_code_is_success(release.status)) return RESULT(release.status, 0x01, 0x05, release.detail);
        return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, 0x01, 0x06, 0);
    }
    native->window = window;
    native->id = identifier;
    native->pending_events = 0;
    native->desktop_monitor = 0;
    native->windowed_x = 0;
    native->windowed_y = 0;
    native->windowed_width = (int) options->width;
    native->windowed_height = (int) options->height;
    native->close_requested = CATALYST_FALSE;
    native->visible = crywn_native_is_visible(native);
    glfwSetWindowUserPointer(window, native);
    glfwSetWindowSizeCallback(window, native_resize);
    glfwSetFramebufferSizeCallback(window, native_framebuffer_resize);
    glfwSetWindowCloseCallback(window, native_close_requested);
    glfwSetWindowPosCallback(window, native_reposition);
    glfwSetWindowRefreshCallback(window, native_refresh);
    glfwSetWindowFocusCallback(window, native_focus);
    glfwSetWindowIconifyCallback(window, native_iconify);
    glfwSetWindowMaximizeCallback(window, native_maximize);
    native->next = native_windows;
    native_windows = native;
    *id = identifier;
    *output = native;
    return RESULT(STATUS_CODE_SUCCESS, 0x01, 0x07, 0);
}

CATALYST_BOOL crywn_native_opengl_make_current(CRYWNLIB_NATIVE_WINDOW* native) {
    glfwGetError(0);
    glfwMakeContextCurrent(native->window);
    return glfwGetError(0) == GLFW_NO_ERROR ? CATALYST_TRUE : CATALYST_FALSE;
}

#if defined(CRYWNLIB_GLFW_OPENGL_LOAN)
CATALYST_BOOL crywn_native_opengl_detach() {
    glfwGetError(0);
    glfwMakeContextCurrent(0);
    return glfwGetError(0) == GLFW_NO_ERROR ? CATALYST_TRUE : CATALYST_FALSE;
}

CRYWNLIB_GLFW_OPENGL_PROC crywn_native_opengl_get_diagnostic_proc(CRYWNLIB_GLFW_OPENGL_DIAGNOSTIC_PROC selector) {
    switch (selector) {
        case CRYWNLIB_GLFW_OPENGL_PROC_GET_INTEGER: return glfwGetProcAddress("glGetIntegerv");
        case CRYWNLIB_GLFW_OPENGL_PROC_ENABLE: return glfwGetProcAddress("glEnable");
        case CRYWNLIB_GLFW_OPENGL_PROC_CHECK_FRAMEBUFFER_STATUS: return glfwGetProcAddress("glCheckFramebufferStatus");
        case CRYWNLIB_GLFW_OPENGL_PROC_DEBUG_MESSAGE_CALLBACK: return glfwGetProcAddress("glDebugMessageCallback");
        case CRYWNLIB_GLFW_OPENGL_PROC_DEBUG_MESSAGE_CONTROL: return glfwGetProcAddress("glDebugMessageControl");
        case CRYWNLIB_GLFW_OPENGL_PROC_DEBUG_MESSAGE_CALLBACK_ARB: return glfwGetProcAddress("glDebugMessageCallbackARB");
        case CRYWNLIB_GLFW_OPENGL_PROC_DEBUG_MESSAGE_CONTROL_ARB: return glfwGetProcAddress("glDebugMessageControlARB");
        case CRYWNLIB_GLFW_OPENGL_PROC_DISABLE: return glfwGetProcAddress("glDisable");
        default: return 0;
    }
}

CATALYST_BOOL crywn_native_opengl_has_debug_extension(CRYWNLIB_GLFW_OPENGL_DEBUG_EXTENSION selector) {
    switch (selector) {
        case CRYWNLIB_GLFW_OPENGL_EXTENSION_KHR_DEBUG: return glfwExtensionSupported("GL_KHR_debug") == GLFW_TRUE ? TRUE : FALSE;
        case CRYWNLIB_GLFW_OPENGL_EXTENSION_ARB_DEBUG_OUTPUT: return glfwExtensionSupported("GL_ARB_debug_output") == GLFW_TRUE ? TRUE : FALSE;
        case CRYWNLIB_GLFW_OPENGL_EXTENSION_ARB_FRAMEBUFFER_OBJECT: return glfwExtensionSupported("GL_ARB_framebuffer_object") == GLFW_TRUE ? TRUE : FALSE;
        default: return FALSE;
    }
}

#endif

CATALYST_BOOL crywn_native_opengl_get_framebuffer_size(CRYWNLIB_NATIVE_WINDOW* native, UINT* width, UINT* height) {
    int nativeWidth = 0;
    int nativeHeight = 0;
    glfwGetError(0);
    glfwGetFramebufferSize(native->window, &nativeWidth, &nativeHeight);
    if (glfwGetError(0) != GLFW_NO_ERROR || nativeWidth < 0 || nativeHeight < 0) return CATALYST_FALSE;
    *width = (UINT) nativeWidth;
    *height = (UINT) nativeHeight;
    return CATALYST_TRUE;
}

CATALYST_BOOL crywn_native_opengl_present(CRYWNLIB_NATIVE_WINDOW* native) {
    glfwGetError(0);
    glfwSwapBuffers(native->window);
    return glfwGetError(0) == GLFW_NO_ERROR ? CATALYST_TRUE : CATALYST_FALSE;
}

CATALYST_BOOL crywn_native_opengl_set_vsync(CATALYST_BOOL enabled) {
    glfwGetError(0);
    glfwSwapInterval(enabled ? 1 : 0);
    return glfwGetError(0) == GLFW_NO_ERROR ? CATALYST_TRUE : CATALYST_FALSE;
}

#if CATALYST_SUPPORTS_64BIT
CATALYST_RESULT crywn_glfw_opengl_get_time(CATALYST_ULONG* ticks, CATALYST_ULONG* frequency) {
    glfwGetError(0);
    const uint64_t nativeFrequency = glfwGetTimerFrequency();
    if (glfwGetError(0) != GLFW_NO_ERROR || nativeFrequency == 0) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, CRYWNLIB_GLFW_GET_TIME, 0x01, 0);
    const uint64_t nativeTicks = glfwGetTimerValue();
    if (glfwGetError(0) != GLFW_NO_ERROR) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, CRYWNLIB_GLFW_GET_TIME, 0x02, 0);
    *ticks = (ULONG) nativeTicks;
    *frequency = (ULONG) nativeFrequency;
    return RESULT(STATUS_CODE_SUCCESS, CRYWNLIB_GLFW_GET_TIME, 0x03, 0);
}
#endif

void crywn_native_destroy(CRYWNLIB_NATIVE_WINDOW* native) {
    CRYWNLIB_NATIVE_WINDOW** link = &native_windows;
    while (*link != native) link = &(*link)->next;
    *link = native->next;
    glfwDestroyWindow(native->window);
    catmm_free(native);
    if (native_windows == 0) glfwTerminate();
}

CATALYST_BOOL crywn_native_set_title(CRYWNLIB_NATIVE_WINDOW* native, UTF8 title) {
    glfwGetError(0);
    glfwSetWindowTitle(native->window, (const char*) title);
    return glfwGetError(0) == GLFW_NO_ERROR ? CATALYST_TRUE : CATALYST_FALSE;
}

UTF8 crywn_native_get_title(CRYWNLIB_NATIVE_WINDOW* native) {
    return (UTF8) glfwGetWindowTitle(native->window);
}

CATALYST_BOOL crywn_native_get_size(CRYWNLIB_NATIVE_WINDOW* native, UINT* width, UINT* height) {
    int nativeWidth = 0;
    int nativeHeight = 0;
    glfwGetError(0);
    glfwGetWindowSize(native->window, &nativeWidth, &nativeHeight);
    if (glfwGetError(0) != GLFW_NO_ERROR || nativeWidth < 0 || nativeHeight < 0) return CATALYST_FALSE;
    *width = (UINT) nativeWidth;
    *height = (UINT) nativeHeight;
    return CATALYST_TRUE;
}

CATALYST_BOOL crywn_native_set_size(CRYWNLIB_NATIVE_WINDOW* native, UINT width, UINT height) {
    glfwGetError(0);
    glfwSetWindowSize(native->window, (int) width, (int) height);
    return glfwGetError(0) == GLFW_NO_ERROR ? CATALYST_TRUE : CATALYST_FALSE;
}

CATALYST_BOOL crywn_native_set_visible(CRYWNLIB_NATIVE_WINDOW* native, CATALYST_BOOL visible) {
    glfwGetError(0);
    if (visible) glfwShowWindow(native->window);
    else glfwHideWindow(native->window);
    return glfwGetError(0) == GLFW_NO_ERROR ? CATALYST_TRUE : CATALYST_FALSE;
}

CATALYST_BOOL crywn_native_is_visible(CRYWNLIB_NATIVE_WINDOW* native) {
    return glfwGetWindowAttrib(native->window, GLFW_VISIBLE) == GLFW_TRUE ? CATALYST_TRUE : CATALYST_FALSE;
}

CATALYST_BOOL crywn_native_pump() {
    glfwGetError(0);
    glfwPollEvents();
    return glfwGetError(0) == GLFW_NO_ERROR ? CATALYST_TRUE : CATALYST_FALSE;
}

CATALYST_BOOL crywn_native_poll(UINT* id, BYTE* event) {
    for (CRYWNLIB_NATIVE_WINDOW* native = native_windows; native != 0; native = native->next) {
        BYTE kind;
        if (native->close_requested) {
            native->close_requested = CATALYST_FALSE;
            kind = CRYWNLIB_NATIVE_EVENT_CLOSE;
        } else if (native->pending_events != 0) {
            // A framebuffer redraw already emits Refresh before Redraw.
            if ((native->pending_events & ((UINT) 1 << CRYWNLIB_NATIVE_EVENT_REDRAW)) != 0) native->pending_events &= ~((UINT) 1 << CRYWNLIB_NATIVE_EVENT_REFRESH);
            // Coalesce notifications of the same kind within one backend pump.
            kind = 1;
            while ((native->pending_events & ((UINT) 1 << kind)) == 0) ++kind;
            native->pending_events &= ~((UINT) 1 << kind);
        } else {
            CATALYST_BOOL visible = crywn_native_is_visible(native);
            if (visible == native->visible) continue;
            native->visible = visible;
            kind = visible ? CRYWNLIB_NATIVE_EVENT_SHOWN : CRYWNLIB_NATIVE_EVENT_HIDDEN;
        }
        *id = native->id;
        *event = kind;
        return CATALYST_TRUE;
    }
    return CATALYST_FALSE;
}

static CATALYST_BOOL native_primary_origin(int* x, int* y) {
    glfwGetError(0);
    GLFWmonitor* primary = glfwGetPrimaryMonitor();
    if (primary == 0) return CATALYST_FALSE;
    glfwGetMonitorPos(primary, x, y);
    return glfwGetError(0) == GLFW_NO_ERROR ? CATALYST_TRUE : CATALYST_FALSE;
}

CATALYST_BOOL crywn_native_get_position(CRYWNLIB_NATIVE_WINDOW* native, DOUBLE* x, DOUBLE* y) {
    int origin_x, origin_y;
    if (!native_primary_origin(&origin_x, &origin_y)) return CATALYST_FALSE;
    int native_x, native_y;
    glfwGetWindowPos(native->window, &native_x, &native_y);
    if (glfwGetError(0) != GLFW_NO_ERROR) return CATALYST_FALSE;
    *x = (DOUBLE) native_x - (DOUBLE) origin_x;
    *y = (DOUBLE) native_y - (DOUBLE) origin_y;
    return CATALYST_TRUE;
}

static CATALYST_BOOL native_integral_coordinate(DOUBLE value, int* output) {
    if (!(value >= (DOUBLE) CATALYST_INT_MIN && value <= (DOUBLE) CATALYST_INT_MAX)) return CATALYST_FALSE;
    int coordinate = (int) value;
    if ((DOUBLE) coordinate != value) return CATALYST_FALSE;
    *output = coordinate;
    return CATALYST_TRUE;
}

CATALYST_BOOL crywn_native_set_position(CRYWNLIB_NATIVE_WINDOW* native, DOUBLE x, DOUBLE y) {
    if (glfwGetWindowMonitor(native->window) != 0) return CATALYST_FALSE;
    int origin_x, origin_y;
    if (!native_primary_origin(&origin_x, &origin_y)) return CATALYST_FALSE;
    int native_x, native_y;
    if (!native_integral_coordinate(x + (DOUBLE) origin_x, &native_x) ||
        !native_integral_coordinate(y + (DOUBLE) origin_y, &native_y)) return CATALYST_FALSE;
    glfwSetWindowPos(native->window, native_x, native_y);
    return glfwGetError(0) == GLFW_NO_ERROR ? CATALYST_TRUE : CATALYST_FALSE;
}

CATALYST_BOOL crywn_native_set_size_limits(CRYWNLIB_NATIVE_WINDOW* native, UINT min_width, UINT min_height, UINT max_width, UINT max_height) {
    if (min_width > (UINT) CATALYST_INT_MAX || min_height > (UINT) CATALYST_INT_MAX ||
        max_width > (UINT) CATALYST_INT_MAX || max_height > (UINT) CATALYST_INT_MAX) return CATALYST_FALSE;
    if ((max_width && min_width > max_width) || (max_height && min_height > max_height)) return CATALYST_FALSE;
    glfwGetError(0);
    glfwSetWindowSizeLimits(native->window,
        min_width ? (int) min_width : GLFW_DONT_CARE,
        min_height ? (int) min_height : GLFW_DONT_CARE,
        max_width ? (int) max_width : GLFW_DONT_CARE,
        max_height ? (int) max_height : GLFW_DONT_CARE);
    return glfwGetError(0) == GLFW_NO_ERROR ? CATALYST_TRUE : CATALYST_FALSE;
}

static GLFWmonitor* native_current_monitor(CRYWNLIB_NATIVE_WINDOW* native) {
    glfwGetError(0);
    GLFWmonitor* attached = glfwGetWindowMonitor(native->window);
    if (attached != 0) return attached;

    int x, y, width, height;
    glfwGetWindowPos(native->window, &x, &y);
    if (glfwGetError(0) != GLFW_NO_ERROR) return 0;
    glfwGetWindowSize(native->window, &width, &height);
    if (glfwGetError(0) != GLFW_NO_ERROR || width <= 0 || height <= 0) return 0;
    int count = 0;
    GLFWmonitor** monitors = glfwGetMonitors(&count);
    if (glfwGetError(0) != GLFW_NO_ERROR || monitors == 0) return 0;

    const DOUBLE right = (DOUBLE) x + (DOUBLE) width;
    const DOUBLE bottom = (DOUBLE) y + (DOUBLE) height;
    DOUBLE best_area = 0;
    GLFWmonitor* match = 0;
    for (int i = 0; i < count; ++i) {
        int monitor_x, monitor_y;
        glfwGetMonitorPos(monitors[i], &monitor_x, &monitor_y);
        const GLFWvidmode* mode = glfwGetVideoMode(monitors[i]);
        if (glfwGetError(0) != GLFW_NO_ERROR || mode == 0) return 0;

        const DOUBLE monitor_right = (DOUBLE) monitor_x + (DOUBLE) mode->width;
        const DOUBLE monitor_bottom = (DOUBLE) monitor_y + (DOUBLE) mode->height;
        const DOUBLE left = x > monitor_x ? (DOUBLE) x : (DOUBLE) monitor_x;
        const DOUBLE top = y > monitor_y ? (DOUBLE) y : (DOUBLE) monitor_y;
        const DOUBLE overlap_width = (right < monitor_right ? right : monitor_right) - left;
        const DOUBLE overlap_height = (bottom < monitor_bottom ? bottom : monitor_bottom) - top;
        if (overlap_width <= 0 || overlap_height <= 0) continue;

        const DOUBLE area = overlap_width * overlap_height;
        if (area > best_area) {
            best_area = area;
            match = monitors[i];
        }
    }
    return match;
}

static CATALYST_BOOL native_monitor_pixel_size(GLFWmonitor* monitor, UINT* width, UINT* height) {
#if defined(__APPLE__)
    // GLFW reports the Cocoa mode size in desktop coordinates, not snapshot pixels.
    if (glfwGetPlatform() == GLFW_PLATFORM_COCOA) return crywn_glfw_cocoa_monitor_get_pixel_size(monitor, width, height);
#endif
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    if (glfwGetError(0) != GLFW_NO_ERROR || mode == 0 || mode->width <= 0 || mode->height <= 0) return CATALYST_FALSE;
    *width = (UINT) mode->width;
    *height = (UINT) mode->height;
    return CATALYST_TRUE;
}

static CATALYST_BOOL native_monitor_geometry(GLFWmonitor* monitor, int origin_x, int origin_y, DOUBLE* x, DOUBLE* y, UINT* width, UINT* height) {
    int native_x, native_y;
    glfwGetMonitorPos(monitor, &native_x, &native_y);
    if (glfwGetError(0) != GLFW_NO_ERROR || !native_monitor_pixel_size(monitor, width, height)) return CATALYST_FALSE;
    *x = (DOUBLE) native_x - (DOUBLE) origin_x;
    *y = (DOUBLE) native_y - (DOUBLE) origin_y;
    return CATALYST_TRUE;
}

CATALYST_BOOL crywn_native_get_display_geometry(CRYWNLIB_NATIVE_WINDOW* native, DOUBLE* x, DOUBLE* y, UINT* width, UINT* height) {
    GLFWmonitor* monitor = native_current_monitor(native);
    if (monitor == 0) return CATALYST_FALSE;
    int origin_x, origin_y;
    if (!native_primary_origin(&origin_x, &origin_y)) return CATALYST_FALSE;
    return native_monitor_geometry(monitor, origin_x, origin_y, x, y, width, height);
}

static GLFWmonitor* native_find_monitor(const CRYDPLIB_DISPLAY* display) {
    int origin_x, origin_y;
    if (!native_primary_origin(&origin_x, &origin_y)) return 0;
    int count = 0;
    GLFWmonitor** monitors = glfwGetMonitors(&count);
    if (glfwGetError(0) != GLFW_NO_ERROR || monitors == 0) return 0;

    GLFWmonitor* match = 0;
    for (int i = 0; i < count; ++i) {
        DOUBLE x, y;
        UINT width, height;
        if (!native_monitor_geometry(monitors[i], origin_x, origin_y, &x, &y, &width, &height)) return 0;
        if (x == display->x && y == display->y && width == display->width && height == display->height) {
            if (match != 0) return 0;
            match = monitors[i];
        }
    }
    return match;
}

CATALYST_BOOL crywn_native_set_fullscreen(CRYWNLIB_NATIVE_WINDOW* native, CRYWNLIB_WINDOW_FULLSCREEN_MODE mode, const CRYDPLIB_DISPLAY* display, UINT width, UINT height) {
    if (width > (UINT) CATALYST_INT_MAX || height > (UINT) CATALYST_INT_MAX) return CATALYST_FALSE;
    if (mode == CRYWNLIB_WINDOW_FULLSCREEN_MODE_WINDOWED) {
        if (glfwGetWindowMonitor(native->window) == 0) return CATALYST_TRUE;
        glfwGetError(0);
        glfwSetWindowMonitor(native->window, 0, native->windowed_x, native->windowed_y,
            width ? (int) width : native->windowed_width,
            height ? (int) height : native->windowed_height, GLFW_DONT_CARE);
        if (glfwGetError(0) != GLFW_NO_ERROR) return CATALYST_FALSE;
        native->desktop_monitor = 0;
        return CATALYST_TRUE;
    }
    if (mode != CRYWNLIB_WINDOW_FULLSCREEN_MODE_FULLSCREEN && mode != CRYWNLIB_WINDOW_FULLSCREEN_MODE_BORDERLESS) return CATALYST_FALSE;

    // Wayland permits compositor fullscreen, not a switch to an exclusive display mode.
    if (glfwGetPlatform() == GLFW_PLATFORM_WAYLAND && mode == CRYWNLIB_WINDOW_FULLSCREEN_MODE_FULLSCREEN) return CATALYST_FALSE;
    GLFWmonitor* monitor = display != 0 ? native_find_monitor(display) : native_current_monitor(native);
    if (monitor == 0) return CATALYST_FALSE;
    GLFWmonitor* attached = glfwGetWindowMonitor(native->window);
    GLFWvidmode desktop;
    if (attached == monitor && native->desktop_monitor == monitor) {
        desktop = native->desktop_mode;
    } else {
        glfwGetError(0);
        const GLFWvidmode* current = glfwGetVideoMode(monitor);
        if (glfwGetError(0) != GLFW_NO_ERROR || current == 0) return CATALYST_FALSE;
        desktop = *current;
    }
    if (desktop.width <= 0 || desktop.height <= 0) return CATALYST_FALSE;
    if (mode == CRYWNLIB_WINDOW_FULLSCREEN_MODE_BORDERLESS &&
        ((width && width != (UINT) desktop.width) || (height && height != (UINT) desktop.height))) return CATALYST_FALSE;
    if (attached == 0) {
        if (glfwGetPlatform() != GLFW_PLATFORM_WAYLAND) {
            glfwGetWindowPos(native->window, &native->windowed_x, &native->windowed_y);
            if (glfwGetError(0) != GLFW_NO_ERROR) return CATALYST_FALSE;
        }
        glfwGetWindowSize(native->window, &native->windowed_width, &native->windowed_height);
        if (glfwGetError(0) != GLFW_NO_ERROR) return CATALYST_FALSE;
    }
    // GLFW implements borderless fullscreen by requesting the desktop video mode.
    glfwSetWindowMonitor(native->window, monitor, 0, 0,
        width ? (int) width : desktop.width, height ? (int) height : desktop.height,
        mode == CRYWNLIB_WINDOW_FULLSCREEN_MODE_BORDERLESS ? desktop.refreshRate : GLFW_DONT_CARE);
    if (glfwGetError(0) != GLFW_NO_ERROR) return CATALYST_FALSE;
    native->desktop_mode = desktop;
    native->desktop_monitor = monitor;
    return CATALYST_TRUE;
}

CATALYST_BOOL crywn_native_set_icons(CRYWNLIB_NATIVE_WINDOW* native, const CRYWNLIB_WINDOW_ICON* icons, NUINT count) {
    if (count > (NUINT) CATALYST_INT_MAX || count > CATALYST_NUINT_MAX / sizeof(GLFWimage)) return CATALYST_FALSE;
    UINT icon_words = 0;
    for (NUINT i = 0; i < count; ++i) {
        UINT width = icons[i].width, height = icons[i].height;
        if (width == 0 || height == 0 || width > (UINT) CATALYST_INT_MAX || height > (UINT) CATALYST_INT_MAX ||
            width > CATALYST_NUINT_MAX / (NUINT) 4 ||
            height > CATALYST_NUINT_MAX / ((NUINT) width * (NUINT) 4) ||
            (NUINT) width * (NUINT) height * (NUINT) 4 > icons[i].size || icons[i].pixels == 0) return CATALYST_FALSE;
        // GLFW X11 accumulates image dimensions in int and indexes RGBA with int.
        if (height > ((UINT) CATALYST_INT_MAX / (UINT) 4) / width) return CATALYST_FALSE;
        UINT words = (UINT) 2 + width * height;
        if (words > (UINT) CATALYST_INT_MAX - icon_words) return CATALYST_FALSE;
        icon_words += words;
    }
    GLFWimage* images = 0;
    if (count != 0) {
        POINTERW memory;
        RESULT allocation = catmm_alloc(&memory, count * sizeof(GLFWimage));
        if (!status_code_is_success(allocation.status)) return CATALYST_FALSE;
        images = (GLFWimage*) memory;
        for (NUINT i = 0; i < count; ++i) {
            images[i].width = (int) icons[i].width;
            images[i].height = (int) icons[i].height;
            // GLFW reads, but does not modify or retain, image pixel storage.
            images[i].pixels = (unsigned char*) icons[i].pixels;
        }
    }
    glfwGetError(0);
    glfwSetWindowIcon(native->window, (int) count, images);
    CATALYST_BOOL success = glfwGetError(0) == GLFW_NO_ERROR ? CATALYST_TRUE : CATALYST_FALSE;
    if (images != 0) {
        RESULT release = catmm_free(images);
        if (!status_code_is_success(release.status)) return CATALYST_FALSE;
    }
    return success;
}

CATALYST_BOOL crywn_native_request_focus(CRYWNLIB_NATIVE_WINDOW* native) {
    glfwGetError(0);
    glfwFocusWindow(native->window);
    return glfwGetError(0) == GLFW_NO_ERROR ? CATALYST_TRUE : CATALYST_FALSE;
}

CATALYST_BOOL crywn_native_request_attention(CRYWNLIB_NATIVE_WINDOW* native) {
    glfwGetError(0);
    glfwRequestWindowAttention(native->window);
    return glfwGetError(0) == GLFW_NO_ERROR ? CATALYST_TRUE : CATALYST_FALSE;
}

CATALYST_BOOL crywn_native_minimize(CRYWNLIB_NATIVE_WINDOW* native) {
    glfwGetError(0);
    glfwIconifyWindow(native->window);
    return glfwGetError(0) == GLFW_NO_ERROR ? CATALYST_TRUE : CATALYST_FALSE;
}

CATALYST_BOOL crywn_native_maximize(CRYWNLIB_NATIVE_WINDOW* native) {
    glfwGetError(0);
    glfwMaximizeWindow(native->window);
    return glfwGetError(0) == GLFW_NO_ERROR ? CATALYST_TRUE : CATALYST_FALSE;
}

CATALYST_BOOL crywn_native_restore(CRYWNLIB_NATIVE_WINDOW* native) {
    glfwGetError(0);
    glfwRestoreWindow(native->window);
    return glfwGetError(0) == GLFW_NO_ERROR ? CATALYST_TRUE : CATALYST_FALSE;
}

CATALYST_BOOL crywn_native_is_focused(CRYWNLIB_NATIVE_WINDOW* native) {
    return glfwGetWindowAttrib(native->window, GLFW_FOCUSED) == GLFW_TRUE ? CATALYST_TRUE : CATALYST_FALSE;
}

CATALYST_BOOL crywn_native_is_minimized(CRYWNLIB_NATIVE_WINDOW* native) {
    return glfwGetWindowAttrib(native->window, GLFW_ICONIFIED) == GLFW_TRUE ? CATALYST_TRUE : CATALYST_FALSE;
}

CATALYST_BOOL crywn_native_is_maximized(CRYWNLIB_NATIVE_WINDOW* native) {
    return glfwGetWindowAttrib(native->window, GLFW_MAXIMIZED) == GLFW_TRUE ? CATALYST_TRUE : CATALYST_FALSE;
}

NUINT crywn_native_get_handles(CRYWNLIB_NATIVE_WINDOW* native, NINT* handles, NUINT capacity) {
    if (capacity == 0) return 0;
    (void) native;
    (void) handles;
#if defined(GLFW_EXPOSE_NATIVE_WIN32)
    if (glfwGetPlatform() == GLFW_PLATFORM_WIN32) {
        HWND window = glfwGetWin32Window(native->window);
        if (window == 0) return 0;
        handles[0] = (NINT) window;
        return 1;
    }
#endif
#if defined(__APPLE__)
    if (glfwGetPlatform() == GLFW_PLATFORM_COCOA) {
        NINT window = crywn_glfw_cocoa_window(native->window);
        if (window == 0) return 0;
        handles[0] = window;
        return 1;
    }
#endif
#if defined(GLFW_EXPOSE_NATIVE_X11)
    if (glfwGetPlatform() == GLFW_PLATFORM_X11) {
        Window window = glfwGetX11Window(native->window);
        if (window == 0) return 0;
        handles[0] = (NINT) window;
        if (capacity < 2) return 1;
        Display* display = glfwGetX11Display();
        if (display == 0) return 1;
        handles[1] = (NINT) display;
        return 2;
    }
#endif
#if defined(GLFW_EXPOSE_NATIVE_WAYLAND)
    if (glfwGetPlatform() == GLFW_PLATFORM_WAYLAND) {
        struct wl_surface* surface = glfwGetWaylandWindow(native->window);
        if (surface == 0) return 0;
        handles[0] = (NINT) surface;
        if (capacity < 2) return 1;
        struct wl_display* display = glfwGetWaylandDisplay();
        if (display == 0) return 1;
        handles[1] = (NINT) display;
        return 2;
    }
#endif
    return 0;
}
