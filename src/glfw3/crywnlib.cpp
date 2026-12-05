#include "../crywnlib.internal.hpp"
#include "catmmlib.hpp"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

using namespace catalyst;

struct CRYWNLIB_NATIVE_WINDOW {
    GLFWwindow* window;
    CRYWNLIB_NATIVE_WINDOW* next;
    UINT id;
    BOOL resized;
    BOOL close_requested;
    BOOL visible;
};

static CRYWNLIB_NATIVE_HOST* hosts = 0;
static CRYWNLIB_NATIVE_WINDOW* native_windows = 0;
static UINT next_id = 1;

BOOL crywn_native_is_host_thread() {
    // GLFW has no main-thread query; the caller establishes the native main thread.
    if (hosts == 0) return TRUE;
    THREAD* owner = hosts->thread;
    THREAD current;
    RESULT capture = cattr_thread_current(&current, owner->process);
    if (!status_code_is_success(capture.status)) return FALSE;
    BOOL same = cattr_thread_equals(owner, &current);
    RESULT release = cattr_thread_free(&current);
    return same && status_code_is_success(release.status) ? TRUE : FALSE;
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

static void native_resize(GLFWwindow* window, int, int) {
    CRYWNLIB_NATIVE_WINDOW* native = (CRYWNLIB_NATIVE_WINDOW*) glfwGetWindowUserPointer(window);
    native->resized = TRUE;
}

static void native_close_requested(GLFWwindow* window) {
    CRYWNLIB_NATIVE_WINDOW* native = (CRYWNLIB_NATIVE_WINDOW*) glfwGetWindowUserPointer(window);
    glfwSetWindowShouldClose(window, GLFW_FALSE);
    native->close_requested = TRUE;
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

static BOOL native_initialize() {
#if CRYWNLIB_GLFW3_NULL
    glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_NULL);
#else
    glfwInitHint(GLFW_PLATFORM, GLFW_ANY_PLATFORM);
#endif
    return glfwInit() == GLFW_TRUE ? TRUE : FALSE;
}

RESULT crywn_native_create(CRYWNLIB_NATIVE_WINDOW** output, const CRYWNLIB_WINDOW_OPTIONS* options, UINT* id) {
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
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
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
    native->resized = FALSE;
    native->close_requested = FALSE;
    native->visible = crywn_native_is_visible(native);
    glfwSetWindowUserPointer(window, native);
    glfwSetWindowSizeCallback(window, native_resize);
    glfwSetWindowCloseCallback(window, native_close_requested);
    native->next = native_windows;
    native_windows = native;
    *id = identifier;
    *output = native;
    return RESULT(STATUS_CODE_SUCCESS, 0x01, 0x07, 0);
}

void crywn_native_destroy(CRYWNLIB_NATIVE_WINDOW* native) {
    CRYWNLIB_NATIVE_WINDOW** link = &native_windows;
    while (*link != native) link = &(*link)->next;
    *link = native->next;
    glfwDestroyWindow(native->window);
    catmm_free(native);
    if (native_windows == 0) glfwTerminate();
}

BOOL crywn_native_set_title(CRYWNLIB_NATIVE_WINDOW* native, UTF8 title) {
    glfwGetError(0);
    glfwSetWindowTitle(native->window, (const char*) title);
    return glfwGetError(0) == GLFW_NO_ERROR ? TRUE : FALSE;
}

UTF8 crywn_native_get_title(CRYWNLIB_NATIVE_WINDOW* native) {
    return (UTF8) glfwGetWindowTitle(native->window);
}

BOOL crywn_native_get_size(CRYWNLIB_NATIVE_WINDOW* native, UINT* width, UINT* height) {
    int nativeWidth = 0;
    int nativeHeight = 0;
    glfwGetError(0);
    glfwGetWindowSize(native->window, &nativeWidth, &nativeHeight);
    if (glfwGetError(0) != GLFW_NO_ERROR || nativeWidth < 0 || nativeHeight < 0) return FALSE;
    *width = (UINT) nativeWidth;
    *height = (UINT) nativeHeight;
    return TRUE;
}

BOOL crywn_native_set_size(CRYWNLIB_NATIVE_WINDOW* native, UINT width, UINT height) {
    glfwGetError(0);
    glfwSetWindowSize(native->window, (int) width, (int) height);
    return glfwGetError(0) == GLFW_NO_ERROR ? TRUE : FALSE;
}

BOOL crywn_native_set_visible(CRYWNLIB_NATIVE_WINDOW* native, BOOL visible) {
    glfwGetError(0);
    if (visible) glfwShowWindow(native->window);
    else glfwHideWindow(native->window);
    return glfwGetError(0) == GLFW_NO_ERROR ? TRUE : FALSE;
}

BOOL crywn_native_is_visible(CRYWNLIB_NATIVE_WINDOW* native) {
    return glfwGetWindowAttrib(native->window, GLFW_VISIBLE) == GLFW_TRUE ? TRUE : FALSE;
}

BOOL crywn_native_pump() {
    glfwGetError(0);
    glfwPollEvents();
    return glfwGetError(0) == GLFW_NO_ERROR ? TRUE : FALSE;
}

BOOL crywn_native_poll(UINT* id, BYTE* event) {
    for (CRYWNLIB_NATIVE_WINDOW* native = native_windows; native != 0; native = native->next) {
        BYTE kind;
        if (native->close_requested) {
            native->close_requested = FALSE;
            kind = CRYWNLIB_NATIVE_EVENT_CLOSE;
        } else if (native->resized) {
            native->resized = FALSE;
            kind = CRYWNLIB_NATIVE_EVENT_RESIZED;
        } else {
            BOOL visible = crywn_native_is_visible(native);
            if (visible == native->visible) continue;
            native->visible = visible;
            kind = visible ? CRYWNLIB_NATIVE_EVENT_SHOWN : CRYWNLIB_NATIVE_EVENT_HIDDEN;
        }
        *id = native->id;
        *event = kind;
        return TRUE;
    }
    return FALSE;
}
