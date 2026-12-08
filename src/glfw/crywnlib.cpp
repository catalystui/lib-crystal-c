#include "crywnlib.hpp"
#include "crywnlib.internal.hpp"

using namespace catalyst;

RESULT crywn_glfw_error(BYTE context, BYTE operation, int error) {
    STATUS_CODE status;
    switch (error) {
        case GLFW_OUT_OF_MEMORY: status = STATUS_CODE_ERROR_ALLOCATION_FAILED; break;
        case GLFW_API_UNAVAILABLE:
        case GLFW_VERSION_UNAVAILABLE:
        case GLFW_FORMAT_UNAVAILABLE:
        case GLFW_FEATURE_UNAVAILABLE:
        case GLFW_PLATFORM_UNAVAILABLE: status = STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED; break;
        case GLFW_FEATURE_UNIMPLEMENTED: status = STATUS_CODE_ERROR_NOT_IMPLEMENTED; break;
        case GLFW_NOT_INITIALIZED:
        case GLFW_NO_WINDOW_CONTEXT:
        case GLFW_NO_CURRENT_CONTEXT: status = STATUS_CODE_ERROR_INVALID_STATE; break;
        default: status = STATUS_CODE_ERROR_DEPENDENCY_FAILURE; break;
    }
    return RESULT(status, context, operation, (BYTE) error);
}

void crywn_window_options_init(CRYWNLIB_WINDOW_OPTIONS* options) {
    options->dispatcher = 0;
    options->width = CRYWNLIB_WINDOW_DEFAULT_WIDTH;
    options->height = CRYWNLIB_WINDOW_DEFAULT_HEIGHT;
    options->title = (UTF8) CRYWNLIB_WINDOW_DEFAULT_TITLE;
    options->hidden = FALSE;
    options->resizable = TRUE;
    options->decorated = TRUE;
    options->fullscreen_mode = CRYWNLIB_WINDOW_FULLSCREEN_MODE_WINDOWED;
    options->poll_rate = 0;
    options->icons = 0;
    options->icon_count = 0;
}

struct CRYWNLIB_WINDOW {
    CATTRLIB_DISPATCHER* dispatcher;
    CATTRLIB_MONITOR monitor;
    GLFWwindow* native;
    NINT native_handle;
    CRYWNLIB_WINDOW* next_native;
    USHORT poll_rate;
    BOOL closed;
    NUINT active_requests;
    CATTRLIB_PROCESS process;
    CATTRLIB_THREAD thread;
    CATTRLIB_DISPATCHER owned_dispatcher;
    BOOL wake_enabled;
    BOOL owns_dispatcher;
    BOOL dispatcher_closed;
    CATTRLIB_EVENT events[CRYWNLIB_WINDOW_EVENT_INTERACTED];
    POINTERW title;
    POINTERW spare_title;
    POINTERW icon_storage;
    const GLFWimage* icons;
    int icon_count;
    UINT width;
    UINT height;
    BOOL hidden;
    BOOL decorated;
    BOOL resizable;
    BOOL focused;
    BOOL minimized;
    BOOL maximized;
    BYTE fullscreen;
    BOOL glfw_live;
    BOOL closing;
    BOOL close_requested;
    BOOL invoking_closing;
    BOOL reporting_error;
    UINT limits[4];
    int windowed_x;
    int windowed_y;
    int windowed_width;
    int windowed_height;
    const CRYDPLIB_DISPLAY* displays;
};

CATTRLIB_DISPATCHER* crywn_window_get_dispatcher(const CRYWNLIB_WINDOW* window) {
    return window->dispatcher;
}

CATALYST_USHORT crywn_window_get_poll_rate(const CRYWNLIB_WINDOW* window) {
    CATTRLIB_MONITOR* monitor = &const_cast<CRYWNLIB_WINDOW*>(window)->monitor;
    cattr_monitor_lock(monitor);
    USHORT rate = window->poll_rate;
    cattr_monitor_unlock(monitor);
    return rate;
}

CATALYST_BOOL crywn_window_is_closed(const CRYWNLIB_WINDOW* window) {
    CATTRLIB_MONITOR* monitor = &const_cast<CRYWNLIB_WINDOW*>(window)->monitor;
    cattr_monitor_lock(monitor);
    BOOL closed = window->closed;
    cattr_monitor_unlock(monitor);
    return closed;
}

/** Read the closure predicate while the window monitor is held. */
static BOOL crywn_closed(POINTERW context) {
    return ((CRYWNLIB_WINDOW*) context)->closed;
}

static RESULT crywn_finish_closures();

CATALYST_RESULT crywn_window_wait(CRYWNLIB_WINDOW* window) {
    CATTRLIB_THREAD caller;
    RESULT capture = cattr_thread_current(&caller, window->dispatcher->thread->process);
    if (!status_code_is_success(capture.status)) return RESULT(capture.status, 0x26, 0x01, capture.detail);
    BOOL owner = cattr_thread_equals(&caller, window->dispatcher->thread);
    RESULT release = cattr_thread_free(&caller);
    if (!status_code_is_success(release.status)) return RESULT(release.status, 0x26, 0x02, release.detail);
    if (!owner) {
        cattr_monitor_lock(&window->monitor);
        RESULT wait = cattr_monitor_wait(&window->monitor, (NUINT) -1, crywn_closed, window);
        cattr_monitor_unlock(&window->monitor);
        if (!status_code_is_success(wait.status)) return RESULT(wait.status, 0x26, 0x03, wait.detail);
        return RESULT(STATUS_CODE_SUCCESS, 0x26, 0x04, 0);
    }
    for (;;) {
        cattr_monitor_lock(&window->monitor);
        BOOL closed = window->closed;
        BOOL finished = closed && window->active_requests == 0 ? TRUE : FALSE;
        cattr_monitor_unlock(&window->monitor);
        if (finished && (!window->owns_dispatcher || !cattr_dispatcher_count(window->dispatcher))) return RESULT(STATUS_CODE_SUCCESS, 0x26, 0x05, 0);
        RESULT work = cattr_dispatcher_poll(window->dispatcher);
        if (!status_code_is_success(work.status)) return RESULT(work.status, 0x26, 0x06, work.detail);
        if (closed || crywn_window_is_closed(window)) continue;
        glfwGetError(0);
        glfwPollEvents();
        int error = glfwGetError(0);
        if (error != GLFW_NO_ERROR) return crywn_glfw_error(0x26, 0x07, error);
        RESULT closures = crywn_finish_closures();
        if (!status_code_is_success(closures.status)) return RESULT(closures.status, 0x26, 0x0A, closures.detail);
        if (crywn_window_is_closed(window) || cattr_dispatcher_count(window->dispatcher) != 0) continue;
        USHORT rate = crywn_window_get_poll_rate(window);
        if (rate == CATALYST_USHORT_MAX) continue;
        if (rate == 0) {
            // A borrowed dispatcher can receive work without notifying GLFW.
            // The finite native wait bounds the interval before the next queue check.
            glfwWaitEventsTimeout(window->owns_dispatcher ? 3.0 : 0.050);
            error = glfwGetError(0);
            if (error != GLFW_NO_ERROR) return crywn_glfw_error(0x26, 0x08, error);
            closures = crywn_finish_closures();
            if (!status_code_is_success(closures.status)) return RESULT(closures.status, 0x26, 0x0B, closures.detail);
        } else {
            RESULT wait = cattr_dispatcher_wait(window->dispatcher, rate);
            if (!status_code_is_success(wait.status) && wait.status != STATUS_CODE_ERROR_TIMEOUT) return RESULT(wait.status, 0x26, 0x09, wait.detail);
        }
    }
}

/* Only the GLFW owner thread acquires or releases a native-library reference. */
static NUINT crywn_glfw_users;
static NUINT crywn_callback_depth;
static CRYWNLIB_WINDOW* crywn_windows;

static void crywn_signal(CRYWNLIB_WINDOW* window, BYTE event) {
    ++crywn_callback_depth;
    cattr_event_invoke(&window->events[event], window);
    --crywn_callback_depth;
}

static RESULT crywn_destroy(CRYWNLIB_WINDOW* window) {
    window->closing = TRUE;
    crywn_signal(window, CRYWNLIB_WINDOW_EVENT_DISPOSING);
    CRYWNLIB_WINDOW** link = &crywn_windows;
    while (*link != window) link = &(*link)->next_native;
    *link = window->next_native;
    glfwGetError(0);
    glfwDestroyWindow(window->native);
    int error = glfwGetError(0);
    window->native = 0;
    cattr_monitor_lock(&window->monitor);
    window->closed = TRUE;
    cattr_monitor_notify_all(&window->monitor);
    cattr_monitor_unlock(&window->monitor);
    crywn_signal(window, CRYWNLIB_WINDOW_EVENT_CLOSED);
    if (error) return crywn_glfw_error(0x33, 0x01, error);
    return RESULT(STATUS_CODE_SUCCESS, 0x33, 0x02, 0);
}

/* GLFW may deliver an event for any live window while pumping another. */
static RESULT crywn_finish_closures() {
    if (!crywn_callback_depth) {
        for (CRYWNLIB_WINDOW* window = crywn_windows; window; window = window->next_native) {
            if (window->close_requested && !window->closing) {
                RESULT destroyed = crywn_destroy(window);
                if (!status_code_is_success(destroyed.status)) return RESULT(destroyed.status, 0x34, 0x01, destroyed.detail);
            }
        }
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x34, 0x02, 0);
}

static void crywn_wake(POINTERW context, POINTERW) {
    CRYWNLIB_WINDOW* window = (CRYWNLIB_WINDOW*) context;
    cattr_monitor_lock(&window->monitor);
    if (window->wake_enabled) glfwPostEmptyEvent();
    cattr_monitor_unlock(&window->monitor);
}

static RESULT crywn_copy_title(POINTERW* destination, UTF8 title) {
    NUINT size = 0;
    while (title[size]) ++size;
    RESULT copy = catmm_realloc(destination, size + 1);
    if (!status_code_is_success(copy.status)) return RESULT(copy.status, 0x30, 0x01, copy.detail);
    catmm_copy(*destination, title, size + 1);
    return RESULT(STATUS_CODE_SUCCESS, 0x30, 0x02, 0);
}

static RESULT crywn_copy_icons(CRYWNLIB_WINDOW* window, const CRYWNLIB_WINDOW_ICON* icons, NUINT count) {
    if (!count) {
        window->icon_count = 0;
        window->icons = 0;
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x31, 0x01, 0);
    }
    const NUINT limit = (NUINT) -1;
    if (count > (NUINT) 2147483647 || count > limit / sizeof(GLFWimage)) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x31, 0x02, 0);
    NUINT size = count * sizeof(GLFWimage);
    for (NUINT i = 0; i < count; ++i) {
        const CRYWNLIB_WINDOW_ICON* icon = &icons[i];
        if (!icon->width || !icon->height || icon->width > 2147483647 || icon->height > 2147483647) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x31, 0x03, 1);
        if ((NUINT) icon->width > limit / 4 || icon->height > (limit - size) / ((NUINT) icon->width * 4)) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x31, 0x04, 0);
        NUINT bytes = (NUINT) icon->width * 4 * icon->height;
        if (icon->size < bytes) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x31, 0x05, 1);
        size += bytes;
    }
    RESULT reserve = catmm_realloc(&window->icon_storage, size);
    if (!status_code_is_success(reserve.status)) return RESULT(reserve.status, 0x31, 0x06, reserve.detail);
    GLFWimage* images = (GLFWimage*) window->icon_storage;
    BYTE* pixels = (BYTE*) (images + count);
    for (NUINT i = 0; i < count; ++i) {
        images[i].width = (int) icons[i].width;
        images[i].height = (int) icons[i].height;
        images[i].pixels = pixels;
        NUINT bytes = (NUINT) icons[i].width * 4 * icons[i].height;
        catmm_copy(pixels, icons[i].pixels, bytes);
        pixels += bytes;
    }
    window->icons = images;
    window->icon_count = (int) count;
    return RESULT(STATUS_CODE_SUCCESS, 0x31, 0x07, 0);
}

CATALYST_RESULT crywn_window_free(CRYWNLIB_WINDOW* window) {
    if (window->native) {
        RESULT destroyed = crywn_destroy(window);
        if (!status_code_is_success(destroyed.status)) return RESULT(destroyed.status, 0x03, 0x0D, destroyed.detail);
    }
    if (window->glfw_live) {
        cattr_monitor_lock(&window->monitor);
        window->wake_enabled = FALSE;
        cattr_monitor_unlock(&window->monitor);
        --crywn_glfw_users;
        window->glfw_live = FALSE;
        if (!crywn_glfw_users) {
            glfwGetError(0);
            glfwTerminate();
            int error = glfwGetError(0);
            if (error) return crywn_glfw_error(0x03, 0x0E, error);
        }
    }
    RESULT release;
    if (window->owns_dispatcher && window->owned_dispatcher.state && !window->dispatcher_closed) {
        release = cattr_dispatcher_close(&window->owned_dispatcher);
        if (!status_code_is_success(release.status)) return RESULT(release.status, 0x03, 0x01, release.detail);
        window->dispatcher_closed = TRUE;
    }
    if (window->owned_dispatcher.state) {
        release = cattr_dispatcher_free(&window->owned_dispatcher);
        if (!status_code_is_success(release.status)) return RESULT(release.status, 0x03, 0x02, release.detail);
    }
    if (window->thread.state) {
        release = cattr_thread_free(&window->thread);
        if (!status_code_is_success(release.status)) return RESULT(release.status, 0x03, 0x03, release.detail);
    }
    if (window->process.state) {
        release = cattr_process_free(&window->process);
        if (!status_code_is_success(release.status)) return RESULT(release.status, 0x03, 0x04, release.detail);
    }
    if (window->monitor.state) {
        release = cattr_monitor_free(&window->monitor);
        if (!status_code_is_success(release.status)) return RESULT(release.status, 0x03, 0x05, release.detail);
    }
    if (window->title) {
        release = catmm_free(window->title);
        if (!status_code_is_success(release.status)) return RESULT(release.status, 0x03, 0x06, release.detail);
        window->title = 0;
    }
    if (window->spare_title) {
        release = catmm_free(window->spare_title);
        if (!status_code_is_success(release.status)) return RESULT(release.status, 0x03, 0x0C, release.detail);
        window->spare_title = 0;
    }
    if (window->icon_storage) {
        release = catmm_free(window->icon_storage);
        if (!status_code_is_success(release.status)) return RESULT(release.status, 0x03, 0x07, release.detail);
        window->icon_storage = 0;
    }
    if (window->displays) {
        release = crydp_displays_free(window->displays);
        if (!status_code_is_success(release.status)) return RESULT(release.status, 0x03, 0x08, release.detail);
        window->displays = 0;
    }
    for (BYTE i = 0; i < CRYWNLIB_WINDOW_EVENT_INTERACTED; ++i) {
        release = cattr_event_free(&window->events[i]);
        if (!status_code_is_success(release.status)) return RESULT(release.status, 0x03, 0x09, release.detail);
    }
    release = catmm_free(window);
    if (!status_code_is_success(release.status)) return RESULT(release.status, 0x03, 0x0A, release.detail);
    return RESULT(STATUS_CODE_SUCCESS, 0x03, 0x0B, 0);
}

CATALYST_RESULT crywn_window_init(CRYWNLIB_WINDOW** output, const CRYWNLIB_WINDOW_OPTIONS* options) {
    *output = 0;
    CRYWNLIB_WINDOW_OPTIONS defaults;
    if (!options) {
        crywn_window_options_init(&defaults);
        options = &defaults;
    }
    if (!options->width || !options->height || options->width > 2147483647 || options->height > 2147483647 || options->fullscreen_mode > CRYWNLIB_WINDOW_FULLSCREEN_MODE_FULLSCREEN) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x01, 0x01, 1);
    POINTERW memory;
    RESULT initialize = catmm_alloc(&memory, sizeof(CRYWNLIB_WINDOW));
    if (!status_code_is_success(initialize.status)) return RESULT(initialize.status, 0x01, 0x02, initialize.detail);
    CRYWNLIB_WINDOW* window = (CRYWNLIB_WINDOW*) memory;
    for (BYTE i = 0; i < CRYWNLIB_WINDOW_EVENT_INTERACTED; ++i) cattr_event_init(&window->events[i]);
    window->width = options->width;
    window->height = options->height;
    window->resizable = options->resizable;
    window->decorated = options->decorated;
    window->hidden = options->hidden;
    window->fullscreen = options->fullscreen_mode;
    window->poll_rate = options->poll_rate;
    window->dispatcher = options->dispatcher;
    BYTE site = 0x03;
    initialize = cattr_monitor_create(&window->monitor);
    if (!status_code_is_success(initialize.status)) goto failed;
    site = 0x04;
    initialize = crywn_copy_title(&window->title, options->title);
    if (!status_code_is_success(initialize.status)) goto failed;
    site = 0x05;
    initialize = crywn_copy_icons(window, options->icons, options->icon_count);
    if (!status_code_is_success(initialize.status)) goto failed;
    if (!window->dispatcher) {
        site = 0x06;
        initialize = cattr_process_current(&window->process);
        if (!status_code_is_success(initialize.status)) goto failed;
        site = 0x07;
        initialize = cattr_thread_current(&window->thread, &window->process);
        if (!status_code_is_success(initialize.status)) goto failed;
        site = 0x08;
        initialize = cattr_dispatcher_create(&window->owned_dispatcher, &window->thread, 0, CRYWNLIB_WINDOW_DEFAULT_DISPATCHER_CAPACITY);
        if (!status_code_is_success(initialize.status)) goto failed;
        window->dispatcher = &window->owned_dispatcher;
        window->owns_dispatcher = TRUE;
        site = 0x0B;
        initialize = cattr_event_subscribe(&window->dispatcher->submitted, (CATTRLIB_POINTERX) crywn_wake, window);
        if (!status_code_is_success(initialize.status)) goto failed;
    }
    *output = window;
    return RESULT(STATUS_CODE_SUCCESS, 0x01, 0x09, 0);
failed:
    RESULT cleanup = crywn_window_free(window);
    if (!status_code_is_success(cleanup.status)) {
        *output = window;
        return RESULT(cleanup.status, 0x01, 0x0A, cleanup.detail);
    }
    return RESULT(initialize.status, 0x01, site, initialize.status == STATUS_CODE_ERROR_INVALID_ARGUMENT ? 1 : initialize.detail);
}

enum CRYWN_OPERATION {
    CRYWN_CREATE = 0x02, CRYWN_SUBSCRIBE = 0x04, CRYWN_UNSUBSCRIBE, CRYWN_POLL_RATE,
    CRYWN_TITLE_READ, CRYWN_TITLE_WRITE, CRYWN_POSITION_READ, CRYWN_SIZE_READ, CRYWN_LIMITS_READ,
    CRYWN_POSITION, CRYWN_SIZE, CRYWN_LIMITS, CRYWN_FOCUS, CRYWN_ATTENTION,
    CRYWN_MINIMIZE, CRYWN_MAXIMIZE, CRYWN_RESTORE, CRYWN_SHOW, CRYWN_HIDE,
    CRYWN_CLOSE, CRYWN_EXIT, CRYWN_ICONS, CRYWN_DISPLAY, CRYWN_FULLSCREEN, CRYWN_HANDLES
};

struct CRYWN_REQUEST {
    CRYWNLIB_WINDOW* window;
    CRYWN_OPERATION operation;
    RESULT result;
    UINT dimensions[4];
    UINT* outputs[4];
    DOUBLE position[2];
    DOUBLE* coordinates[2];
    BYTE selector;
    UTF8 title;
    CRYWNLIB_WINDOW_TITLE_READER title_reader;
    CRYWNLIB_WINDOW_DISPLAY_READER display_reader;
    CRYWNLIB_WINDOW_NATIVE_HANDLES_READER handles_reader;
    POINTERW context;
    CATTRLIB_POINTERX callback;
    const CRYWNLIB_WINDOW_ICON* icons;
    NUINT count;
    const CRYDPLIB_DISPLAY* display;
};

static void crywn_refresh(CRYWNLIB_WINDOW* window) {
    GLFWwindow* native = window->native;
    BOOL hidden = glfwGetWindowAttrib(native, GLFW_VISIBLE) ? FALSE : TRUE;
    BOOL focused = glfwGetWindowAttrib(native, GLFW_FOCUSED) ? TRUE : FALSE;
    BOOL minimized = glfwGetWindowAttrib(native, GLFW_ICONIFIED) ? TRUE : FALSE;
    BOOL maximized = glfwGetWindowAttrib(native, GLFW_MAXIMIZED) ? TRUE : FALSE;
    cattr_monitor_lock(&window->monitor);
    window->hidden = hidden;
    window->focused = focused;
    window->minimized = minimized;
    window->maximized = maximized;
    cattr_monitor_unlock(&window->monitor);
}

static CRYWNLIB_WINDOW* crywn_from_native(GLFWwindow* native) {
    return (CRYWNLIB_WINDOW*) glfwGetWindowUserPointer(native);
}

static void crywn_on_position(GLFWwindow* native, int, int) {
    crywn_signal(crywn_from_native(native), CRYWNLIB_WINDOW_EVENT_REPOSITIONED);
}

static void crywn_on_size(GLFWwindow* native, int, int) {
    crywn_signal(crywn_from_native(native), CRYWNLIB_WINDOW_EVENT_RESIZED);
}

static void crywn_on_framebuffer(GLFWwindow* native, int, int) {
    crywn_signal(crywn_from_native(native), CRYWNLIB_WINDOW_EVENT_REDRAW);
}

static void crywn_on_refresh(GLFWwindow* native) {
    crywn_signal(crywn_from_native(native), CRYWNLIB_WINDOW_EVENT_REFRESH);
}

static void crywn_on_focus(GLFWwindow* native, int value) {
    CRYWNLIB_WINDOW* window = crywn_from_native(native);
    crywn_refresh(window);
    crywn_signal(window, value ? CRYWNLIB_WINDOW_EVENT_FOCUSED : CRYWNLIB_WINDOW_EVENT_UNFOCUSED);
}

static void crywn_on_minimize(GLFWwindow* native, int value) {
    CRYWNLIB_WINDOW* window = crywn_from_native(native);
    crywn_refresh(window);
    crywn_signal(window, value ? CRYWNLIB_WINDOW_EVENT_MINIMIZED : CRYWNLIB_WINDOW_EVENT_RESTORED);
}

static void crywn_on_maximize(GLFWwindow* native, int value) {
    CRYWNLIB_WINDOW* window = crywn_from_native(native);
    crywn_refresh(window);
    crywn_signal(window, value ? CRYWNLIB_WINDOW_EVENT_MAXIMIZED : CRYWNLIB_WINDOW_EVENT_RESTORED);
}

static void crywn_request_close(CRYWNLIB_WINDOW* window) {
    if (window->invoking_closing || window->close_requested || window->closing) return;
    window->invoking_closing = TRUE;
    CRYWNLIB_WINDOW_CLOSING_ARGS arguments = { window, FALSE };
    ++crywn_callback_depth;
    cattr_event_invoke(&window->events[CRYWNLIB_WINDOW_EVENT_CLOSING], &arguments);
    --crywn_callback_depth;
    window->invoking_closing = FALSE;
    if (!arguments.cancel) window->close_requested = TRUE;
    glfwSetWindowShouldClose(window->native, window->close_requested ? GLFW_TRUE : GLFW_FALSE);
}

static void crywn_on_close(GLFWwindow* native) {
    crywn_request_close(crywn_from_native(native));
}

static RESULT crywn_create_native(CRYWNLIB_WINDOW* window) {
    if (window->native || window->glfw_live || window->closed) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, 0x02, 0x10, 0);
    if (!crywn_glfw_users && !glfwInit()) return crywn_glfw_error(0x02, 0x11, glfwGetError(0));
    ++crywn_glfw_users;
    window->glfw_live = TRUE;
    cattr_monitor_lock(&window->monitor);
    window->wake_enabled = TRUE;
    cattr_monitor_unlock(&window->monitor);
    glfwDefaultWindowHints();
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_VISIBLE, !window->hidden);
    glfwWindowHint(GLFW_DECORATED, window->decorated);
    glfwWindowHint(GLFW_RESIZABLE, window->resizable);
    GLFWmonitor* monitor = window->fullscreen ? glfwGetPrimaryMonitor() : 0;
    int width = (int) window->width;
    int height = (int) window->height;
    if (window->fullscreen && !monitor) return RESULT(STATUS_CODE_ERROR_NOT_FOUND, 0x02, 0x12, 0);
    if (window->fullscreen == CRYWNLIB_WINDOW_FULLSCREEN_MODE_BORDERLESS) {
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);
        if (!mode) return crywn_glfw_error(0x02, 0x13, glfwGetError(0));
        width = mode->width;
        height = mode->height;
    }
    window->native = glfwCreateWindow(width, height, (const char*) window->title, monitor, 0);
    if (!window->native) return crywn_glfw_error(0x02, 0x14, glfwGetError(0));
    window->next_native = crywn_windows;
    crywn_windows = window;
    if (window->icon_count) glfwSetWindowIcon(window->native, window->icon_count, window->icons);
    glfwSetWindowUserPointer(window->native, window);
    glfwSetWindowPosCallback(window->native, crywn_on_position);
    glfwSetWindowSizeCallback(window->native, crywn_on_size);
    glfwSetFramebufferSizeCallback(window->native, crywn_on_framebuffer);
    glfwSetWindowRefreshCallback(window->native, crywn_on_refresh);
    glfwSetWindowFocusCallback(window->native, crywn_on_focus);
    glfwSetWindowIconifyCallback(window->native, crywn_on_minimize);
    glfwSetWindowMaximizeCallback(window->native, crywn_on_maximize);
    glfwSetWindowCloseCallback(window->native, crywn_on_close);
    crywn_refresh(window);
    int error = glfwGetError(0);
    if (error) return crywn_glfw_error(0x02, 0x15, error);
    window->windowed_width = (int) window->width;
    window->windowed_height = (int) window->height;
    crywn_signal(window, CRYWNLIB_WINDOW_EVENT_CREATED);
    return RESULT(STATUS_CODE_SUCCESS, 0x02, 0x16, 0);
}

/* Identify a windowed monitor by its greatest positive overlap in desktop units. */
static GLFWmonitor* crywn_current_monitor(GLFWwindow* native) {
    GLFWmonitor* attached = glfwGetWindowMonitor(native);
    if (attached) return attached;
    int x, y, width, height, count;
    glfwGetWindowPos(native, &x, &y);
    glfwGetWindowSize(native, &width, &height);
    GLFWmonitor** monitors = glfwGetMonitors(&count);
    DOUBLE largest = 0;
    GLFWmonitor* selected = 0;
    for (int i = 0; i < count; ++i) {
        int mx, my;
        glfwGetMonitorPos(monitors[i], &mx, &my);
        const GLFWvidmode* mode = glfwGetVideoMode(monitors[i]);
        if (!mode) continue;
        DOUBLE right = (DOUBLE) x + width;
        DOUBLE bottom = (DOUBLE) y + height;
        DOUBLE monitorRight = (DOUBLE) mx + mode->width;
        DOUBLE monitorBottom = (DOUBLE) my + mode->height;
        DOUBLE overlapX = (right < monitorRight ? right : monitorRight) - (x > mx ? x : mx);
        DOUBLE overlapY = (bottom < monitorBottom ? bottom : monitorBottom) - (y > my ? y : my);
        if (overlapX > 0 && overlapY > 0 && overlapX * overlapY > largest) {
            largest = overlapX * overlapY;
            selected = monitors[i];
        }
    }
    return selected;
}

static RESULT crywn_display(CRYWN_REQUEST* request) {
    CRYWNLIB_WINDOW* window = request->window;
    GLFWmonitor* monitor = window->native ? crywn_current_monitor(window->native) : 0;
    if (!monitor) {
        int error = glfwGetError(0);
        if (error) return crywn_glfw_error(CRYWN_DISPLAY, 0x20, error);
        request->display_reader(request->context, 0);
        return RESULT(STATUS_CODE_SUCCESS, CRYWN_DISPLAY, 0x21, 0);
    }
    if (window->displays) {
        RESULT release = crydp_displays_free(window->displays);
        if (!status_code_is_success(release.status)) return RESULT(release.status, CRYWN_DISPLAY, 0x22, release.detail);
        window->displays = 0;
    }
    NUINT count;
    RESULT capture = crydp_displays_get(&window->displays, &count);
    if (!status_code_is_success(capture.status) && !status_code_is_warning(capture.status)) return RESULT(capture.status, CRYWN_DISPLAY, 0x23, capture.detail);
    int x, y;
    glfwGetMonitorPos(monitor, &x, &y);
    int error = glfwGetError(0);
    if (error) return crywn_glfw_error(CRYWN_DISPLAY, 0x24, error);
    for (NUINT i = 0; i < count; ++i) {
        if (window->displays[i].x == x && window->displays[i].y == y) {
            request->display_reader(request->context, &window->displays[i]);
            return RESULT(capture.status, CRYWN_DISPLAY, 0x25, capture.detail);
        }
    }
    request->display_reader(request->context, 0);
    return RESULT(STATUS_CODE_SUCCESS, CRYWN_DISPLAY, 0x26, 0);
}

static RESULT crywn_fullscreen(CRYWN_REQUEST* request) {
    CRYWNLIB_WINDOW* window = request->window;
    if (request->selector > CRYWNLIB_WINDOW_FULLSCREEN_MODE_FULLSCREEN) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, CRYWN_FULLSCREEN, 0x20, 1);
    for (BYTE i = 0; i < 2; ++i) {
        if (request->dimensions[i] > 2147483647) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, CRYWN_FULLSCREEN, 0x21, (BYTE) (3 + i));
    }
    GLFWmonitor* monitor = 0;
    int width = window->windowed_width;
    int height = window->windowed_height;
    if (request->selector) {
        if (request->display) {
            int count;
            GLFWmonitor** monitors = glfwGetMonitors(&count);
            for (int i = 0; i < count; ++i) {
                int x, y;
                glfwGetMonitorPos(monitors[i], &x, &y);
                if (request->display->x == x && request->display->y == y) {
                    monitor = monitors[i];
                    break;
                }
            }
        } else monitor = crywn_current_monitor(window->native);
        if (!monitor) return RESULT(STATUS_CODE_ERROR_NOT_FOUND, CRYWN_FULLSCREEN, 0x22, 0);
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);
        if (!mode) return crywn_glfw_error(CRYWN_FULLSCREEN, 0x23, glfwGetError(0));
        width = request->selector == CRYWNLIB_WINDOW_FULLSCREEN_MODE_BORDERLESS || !request->dimensions[0] ? mode->width : (int) request->dimensions[0];
        height = request->selector == CRYWNLIB_WINDOW_FULLSCREEN_MODE_BORDERLESS || !request->dimensions[1] ? mode->height : (int) request->dimensions[1];
        if (!window->fullscreen) {
            glfwGetWindowPos(window->native, &window->windowed_x, &window->windowed_y);
            glfwGetWindowSize(window->native, &window->windowed_width, &window->windowed_height);
        }
    } else if (!window->fullscreen) return RESULT(STATUS_CODE_SUCCESS_NOOP, CRYWN_FULLSCREEN, 0x24, 0);
    glfwSetWindowMonitor(window->native, monitor, window->windowed_x, window->windowed_y, width, height, GLFW_DONT_CARE);
    int error = glfwGetError(0);
    if (error) return crywn_glfw_error(CRYWN_FULLSCREEN, 0x25, error);
    cattr_monitor_lock(&window->monitor);
    window->fullscreen = request->selector;
    cattr_monitor_unlock(&window->monitor);
    return RESULT(STATUS_CODE_SUCCESS, CRYWN_FULLSCREEN, 0x26, 0);
}

static RESULT crywn_apply(CRYWN_REQUEST* request) {
    CRYWNLIB_WINDOW* window = request->window;
    BYTE id = (BYTE) request->operation;
    GLFWwindow* native = window->native;
    if (window->closed && request->operation != CRYWN_HANDLES && request->operation != CRYWN_DISPLAY && request->operation != CRYWN_TITLE_READ) return RESULT(STATUS_CODE_ERROR_INTERRUPTED, id, 0x03, 0);
    BOOL previously_hidden = window->hidden;
    glfwGetError(0);
    switch (request->operation) {
        case CRYWN_CREATE:
            return crywn_create_native(window);
        case CRYWN_SUBSCRIBE:
        case CRYWN_UNSUBSCRIBE: {
            if (request->selector >= CRYWNLIB_WINDOW_EVENT_INTERACTED) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, id, 0x10, 1);
            CATTRLIB_EVENT* event = &window->events[request->selector];
            if (request->operation == CRYWN_SUBSCRIBE) {
                RESULT added = cattr_event_subscribe(event, request->callback, request->context);
                if (!status_code_is_success(added.status)) return RESULT(added.status, id, 0x11, added.detail);
            } else if (!cattr_event_unsubscribe(event, request->callback, request->context)) return RESULT(STATUS_CODE_SUCCESS_NOOP, id, 0x12, 0);
            break;
        }
        case CRYWN_POLL_RATE:
            cattr_monitor_lock(&window->monitor);
            window->poll_rate = (USHORT) request->dimensions[0];
            cattr_monitor_unlock(&window->monitor);
            break;
        case CRYWN_HANDLES: {
            if (!native) {
                request->handles_reader(request->context, 0, 0);
                return RESULT(STATUS_CODE_SUCCESS, id, 0x20, 0);
            }
            RESULT read = crywn_native_handle(native, &window->native_handle);
            if (!status_code_is_success(read.status)) return RESULT(read.status, id, 0x21, read.detail);
            request->handles_reader(request->context, &window->native_handle, 1);
            break;
        }
        case CRYWN_DISPLAY:
            return crywn_display(request);
        case CRYWN_TITLE_READ:
            request->title_reader(request->context, (UTF8) window->title);
            break;
        case CRYWN_TITLE_WRITE: {
            RESULT copy = crywn_copy_title(&window->spare_title, request->title);
            if (!status_code_is_success(copy.status)) return RESULT(copy.status, id, 0x13, copy.detail);
            if (native) {
                glfwSetWindowTitle(native, (const char*) window->spare_title);
                int error = glfwGetError(0);
                if (error) return crywn_glfw_error(id, 0x1F, error);
            }
            POINTERW previous = window->title;
            window->title = window->spare_title;
            window->spare_title = previous;
            RESULT released = catmm_free(previous);
            if (!status_code_is_success(released.status)) return RESULT(released.status, id, 0x22, released.detail);
            window->spare_title = 0;
            break;
        }
        default:
            if (!native) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, id, 0x14, 0);
            switch (request->operation) {
                case CRYWN_FULLSCREEN: return crywn_fullscreen(request);
                case CRYWN_POSITION_READ:
                case CRYWN_SIZE_READ: {
                    int x, y;
                    if (request->operation == CRYWN_POSITION_READ) glfwGetWindowPos(native, &x, &y);
                    else glfwGetWindowSize(native, &x, &y);
                    int error = glfwGetError(0);
                    if (error) return crywn_glfw_error(id, 0x15, error);
                    if (request->operation == CRYWN_POSITION_READ) {
                        *request->coordinates[0] = (DOUBLE) x;
                        *request->coordinates[1] = (DOUBLE) y;
                    } else {
                        *request->outputs[0] = (UINT) x;
                        *request->outputs[1] = (UINT) y;
                    }
                    break;
                }
                case CRYWN_POSITION:
                    if (!(request->position[0] >= -2147483648.0 && request->position[0] <= 2147483647.0)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, id, 0x16, 1);
                    if (!(request->position[1] >= -2147483648.0 && request->position[1] <= 2147483647.0)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, id, 0x1E, 2);
                    glfwSetWindowPos(native, (int) request->position[0], (int) request->position[1]);
                    break;
                case CRYWN_SIZE:
                    for (BYTE i = 0; i < 2; ++i) {
                        if (!request->dimensions[i] || request->dimensions[i] > 2147483647) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, id, 0x17, (BYTE) (i + 1));
                    }
                    glfwSetWindowSize(native, (int) request->dimensions[0], (int) request->dimensions[1]);
                    break;
                case CRYWN_LIMITS_READ:
                    for (BYTE i = 0; i < 4; ++i) *request->outputs[i] = window->limits[i];
                    break;
                case CRYWN_LIMITS: {
                    int limits[4];
                    for (BYTE i = 0; i < 4; ++i) {
                        if (request->dimensions[i] > 2147483647) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, id, 0x18, (BYTE) (i + 1));
                        limits[i] = request->dimensions[i] ? (int) request->dimensions[i] : GLFW_DONT_CARE;
                    }
                    if (limits[2] != GLFW_DONT_CARE && limits[0] > limits[2]) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, id, 0x20, 3);
                    if (limits[3] != GLFW_DONT_CARE && limits[1] > limits[3]) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, id, 0x21, 4);
                    glfwSetWindowSizeLimits(native, limits[0], limits[1], limits[2], limits[3]);
                    int error = glfwGetError(0);
                    if (error) return crywn_glfw_error(id, 0x19, error);
                    for (BYTE i = 0; i < 4; ++i) window->limits[i] = request->dimensions[i];
                    break;
                }
                case CRYWN_ICONS: {
                    RESULT copy = crywn_copy_icons(window, request->icons, request->count);
                    if (!status_code_is_success(copy.status)) return RESULT(copy.status, id, 0x1A, copy.detail);
                    glfwSetWindowIcon(native, (int) request->count, request->count ? window->icons : 0);
                    break;
                }
                case CRYWN_FOCUS: glfwFocusWindow(native); break;
                case CRYWN_ATTENTION: glfwRequestWindowAttention(native); break;
                case CRYWN_MINIMIZE: glfwIconifyWindow(native); break;
                case CRYWN_MAXIMIZE: glfwMaximizeWindow(native); break;
                case CRYWN_RESTORE: glfwRestoreWindow(native); break;
                case CRYWN_SHOW: glfwShowWindow(native); break;
                case CRYWN_HIDE: glfwHideWindow(native); break;
                case CRYWN_CLOSE: crywn_request_close(window); break;
                case CRYWN_EXIT:
                    window->close_requested = TRUE;
                    glfwSetWindowShouldClose(native, GLFW_TRUE);
                    break;
                default: return RESULT(STATUS_CODE_ERROR_NOT_IMPLEMENTED, id, 0x1B, 0);
            }
    }
    int error = glfwGetError(0);
    if (error) return crywn_glfw_error(id, 0x1C, error);
    if (native && (request->operation == CRYWN_SHOW || request->operation == CRYWN_HIDE)) {
        crywn_refresh(window);
        if (previously_hidden != window->hidden) crywn_signal(window, window->hidden ? CRYWNLIB_WINDOW_EVENT_HIDDEN : CRYWNLIB_WINDOW_EVENT_SHOWN);
    }
    return RESULT(STATUS_CODE_SUCCESS, id, 0x1D, 0);
}

static void crywn_execute(POINTERW arguments) {
    CRYWN_REQUEST* request = (CRYWN_REQUEST*) arguments;
    request->result = crywn_apply(request);
    CRYWNLIB_WINDOW* window = request->window;
    if ((status_code_is_error(request->result.status) || status_code_is_fatal(request->result.status)) && !window->reporting_error) {
        window->reporting_error = TRUE;
        CRYWNLIB_WINDOW_ERROR_ARGS arguments = { window, request->result };
        ++crywn_callback_depth;
        cattr_event_invoke(&window->events[CRYWNLIB_WINDOW_EVENT_ERRORED], &arguments);
        --crywn_callback_depth;
        window->reporting_error = FALSE;
    }
    RESULT closures = crywn_finish_closures();
    if (!status_code_is_success(closures.status)) request->result = RESULT(closures.status, (BYTE) request->operation, 0x04, closures.detail);
}

static RESULT crywn_submit(const CRYWNLIB_WINDOW* source, CRYWN_OPERATION operation, CRYWN_REQUEST* request) {
    CRYWNLIB_WINDOW* window = const_cast<CRYWNLIB_WINDOW*>(source);
    BYTE id = (BYTE) operation;
    request->operation = operation;
    request->window = window;
    cattr_monitor_lock(&window->monitor);
    if (window->closed && operation != CRYWN_HANDLES && operation != CRYWN_DISPLAY && operation != CRYWN_TITLE_READ) {
        cattr_monitor_unlock(&window->monitor);
        return RESULT(STATUS_CODE_ERROR_INVALID_STATE, id, 0x01, 0);
    }
    ++window->active_requests;
    cattr_monitor_unlock(&window->monitor);
    RESULT submitted = cattr_dispatcher_submit(window->dispatcher, (CATTRLIB_POINTERX) crywn_execute, request, TRUE, (NUINT) -1);
    cattr_monitor_lock(&window->monitor);
    --window->active_requests;
    cattr_monitor_unlock(&window->monitor);
    if (!status_code_is_success(submitted.status)) return RESULT(submitted.status, id, 0x02, submitted.detail);
    return request->result;
}

CATALYST_RESULT crywn_window_get_native_handles(const CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_NATIVE_HANDLES_READER reader, CATMMLIB_POINTERW context) {
    CRYWN_REQUEST request;
    request.handles_reader = reader;
    request.context = context;
    return crywn_submit(window, CRYWN_HANDLES, &request);
}

CATALYST_RESULT crywn_window_get_display(const CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_DISPLAY_READER reader, CATMMLIB_POINTERW context) {
    CRYWN_REQUEST request;
    request.display_reader = reader;
    request.context = context;
    return crywn_submit(window, CRYWN_DISPLAY, &request);
}

CATALYST_RESULT crywn_window_set_fullscreen(CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_FULLSCREEN_MODE mode, const CRYDPLIB_DISPLAY* display, CATALYST_UINT width, CATALYST_UINT height) {
    CRYWN_REQUEST request;
    request.selector = mode;
    request.display = display;
    request.dimensions[0] = width;
    request.dimensions[1] = height;
    return crywn_submit(window, CRYWN_FULLSCREEN, &request);
}

CATALYST_RESULT crywn_window_create(CRYWNLIB_WINDOW* window) {
    CRYWN_REQUEST request;
    return crywn_submit(window, CRYWN_CREATE, &request);
}

CATALYST_RESULT crywn_window_request_focus(CRYWNLIB_WINDOW* window) {
    CRYWN_REQUEST request;
    return crywn_submit(window, CRYWN_FOCUS, &request);
}

CATALYST_RESULT crywn_window_request_attention(CRYWNLIB_WINDOW* window) {
    CRYWN_REQUEST request;
    return crywn_submit(window, CRYWN_ATTENTION, &request);
}

CATALYST_RESULT crywn_window_minimize(CRYWNLIB_WINDOW* window) {
    CRYWN_REQUEST request;
    return crywn_submit(window, CRYWN_MINIMIZE, &request);
}

CATALYST_RESULT crywn_window_maximize(CRYWNLIB_WINDOW* window) {
    CRYWN_REQUEST request;
    return crywn_submit(window, CRYWN_MAXIMIZE, &request);
}

CATALYST_RESULT crywn_window_restore(CRYWNLIB_WINDOW* window) {
    CRYWN_REQUEST request;
    return crywn_submit(window, CRYWN_RESTORE, &request);
}

CATALYST_RESULT crywn_window_show(CRYWNLIB_WINDOW* window) {
    CRYWN_REQUEST request;
    return crywn_submit(window, CRYWN_SHOW, &request);
}

CATALYST_RESULT crywn_window_hide(CRYWNLIB_WINDOW* window) {
    CRYWN_REQUEST request;
    return crywn_submit(window, CRYWN_HIDE, &request);
}

CATALYST_RESULT crywn_window_close(CRYWNLIB_WINDOW* window) {
    CRYWN_REQUEST request;
    return crywn_submit(window, CRYWN_CLOSE, &request);
}

CATALYST_RESULT crywn_window_exit(CRYWNLIB_WINDOW* window) {
    CRYWN_REQUEST request;
    return crywn_submit(window, CRYWN_EXIT, &request);
}

CATALYST_RESULT crywn_window_set_title(CRYWNLIB_WINDOW* window, CATALYST_UTF8 title) {
    CRYWN_REQUEST request;
    request.title = title;
    return crywn_submit(window, CRYWN_TITLE_WRITE, &request);
}

CATALYST_RESULT crywn_window_get_title(const CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_TITLE_READER reader, CATMMLIB_POINTERW context) {
    CRYWN_REQUEST request;
    request.title_reader = reader;
    request.context = context;
    return crywn_submit(window, CRYWN_TITLE_READ, &request);
}

CATALYST_RESULT crywn_window_set_poll_rate(CRYWNLIB_WINDOW* window, CATALYST_USHORT rate) {
    CRYWN_REQUEST request;
    request.dimensions[0] = rate;
    return crywn_submit(window, CRYWN_POLL_RATE, &request);
}

CATALYST_RESULT crywn_window_set_position(CRYWNLIB_WINDOW* window, CATALYST_DOUBLE x, CATALYST_DOUBLE y) {
    CRYWN_REQUEST request;
    request.position[0] = x;
    request.position[1] = y;
    return crywn_submit(window, CRYWN_POSITION, &request);
}

CATALYST_RESULT crywn_window_get_position(const CRYWNLIB_WINDOW* window, CATALYST_DOUBLE* x, CATALYST_DOUBLE* y) {
    CRYWN_REQUEST request;
    request.coordinates[0] = x;
    request.coordinates[1] = y;
    return crywn_submit(window, CRYWN_POSITION_READ, &request);
}

CATALYST_RESULT crywn_window_set_size(CRYWNLIB_WINDOW* window, CATALYST_UINT width, CATALYST_UINT height) {
    CRYWN_REQUEST request;
    request.dimensions[0] = width;
    request.dimensions[1] = height;
    return crywn_submit(window, CRYWN_SIZE, &request);
}

CATALYST_RESULT crywn_window_get_size(const CRYWNLIB_WINDOW* window, CATALYST_UINT* width, CATALYST_UINT* height) {
    CRYWN_REQUEST request;
    request.outputs[0] = width;
    request.outputs[1] = height;
    return crywn_submit(window, CRYWN_SIZE_READ, &request);
}

CATALYST_RESULT crywn_window_set_icons(CRYWNLIB_WINDOW* window, const CRYWNLIB_WINDOW_ICON* icons, CATALYST_NUINT count) {
    CRYWN_REQUEST request;
    request.icons = icons;
    request.count = count;
    return crywn_submit(window, CRYWN_ICONS, &request);
}

CATALYST_RESULT crywn_window_subscribe(CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_EVENT event, CATTRLIB_POINTERX operation, CATMMLIB_POINTERW context) {
    CRYWN_REQUEST request;
    request.selector = event;
    request.callback = operation;
    request.context = context;
    return crywn_submit(window, CRYWN_SUBSCRIBE, &request);
}

CATALYST_RESULT crywn_window_unsubscribe(CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_EVENT event, CATTRLIB_POINTERX operation, CATMMLIB_POINTERW context) {
    CRYWN_REQUEST request;
    request.selector = event;
    request.callback = operation;
    request.context = context;
    return crywn_submit(window, CRYWN_UNSUBSCRIBE, &request);
}

CATALYST_RESULT crywn_window_get_size_limits(const CRYWNLIB_WINDOW* window, CATALYST_UINT* min_width, CATALYST_UINT* min_height, CATALYST_UINT* max_width, CATALYST_UINT* max_height) {
    CRYWN_REQUEST request;
    request.outputs[0] = min_width;
    request.outputs[1] = min_height;
    request.outputs[2] = max_width;
    request.outputs[3] = max_height;
    return crywn_submit(window, CRYWN_LIMITS_READ, &request);
}

CATALYST_RESULT crywn_window_set_size_limits(CRYWNLIB_WINDOW* window, CATALYST_UINT min_width, CATALYST_UINT min_height, CATALYST_UINT max_width, CATALYST_UINT max_height) {
    CRYWN_REQUEST request;
    request.dimensions[0] = min_width;
    request.dimensions[1] = min_height;
    request.dimensions[2] = max_width;
    request.dimensions[3] = max_height;
    return crywn_submit(window, CRYWN_LIMITS, &request);
}

CRYWNLIB_WINDOW_FULLSCREEN_MODE crywn_window_get_fullscreen_mode(const CRYWNLIB_WINDOW* window) {
    CATTRLIB_MONITOR* monitor = &const_cast<CRYWNLIB_WINDOW*>(window)->monitor;
    cattr_monitor_lock(monitor);
    BYTE value = window->fullscreen;
    cattr_monitor_unlock(monitor);
    return value;
}

CATALYST_BOOL crywn_window_is_resizable(const CRYWNLIB_WINDOW* window) {
    CATTRLIB_MONITOR* monitor = &const_cast<CRYWNLIB_WINDOW*>(window)->monitor;
    cattr_monitor_lock(monitor);
    BYTE value = window->resizable;
    cattr_monitor_unlock(monitor);
    return value;
}

CATALYST_BOOL crywn_window_is_decorated(const CRYWNLIB_WINDOW* window) {
    CATTRLIB_MONITOR* monitor = &const_cast<CRYWNLIB_WINDOW*>(window)->monitor;
    cattr_monitor_lock(monitor);
    BYTE value = window->decorated;
    cattr_monitor_unlock(monitor);
    return value;
}

CATALYST_BOOL crywn_window_is_focused(const CRYWNLIB_WINDOW* window) {
    CATTRLIB_MONITOR* monitor = &const_cast<CRYWNLIB_WINDOW*>(window)->monitor;
    cattr_monitor_lock(monitor);
    BYTE value = window->focused;
    cattr_monitor_unlock(monitor);
    return value;
}

CATALYST_BOOL crywn_window_is_unfocused(const CRYWNLIB_WINDOW* window) {
    CATTRLIB_MONITOR* monitor = &const_cast<CRYWNLIB_WINDOW*>(window)->monitor;
    cattr_monitor_lock(monitor);
    BYTE value = window->focused;
    cattr_monitor_unlock(monitor);
    return value ? FALSE : TRUE;
}

CATALYST_BOOL crywn_window_is_minimized(const CRYWNLIB_WINDOW* window) {
    CATTRLIB_MONITOR* monitor = &const_cast<CRYWNLIB_WINDOW*>(window)->monitor;
    cattr_monitor_lock(monitor);
    BYTE value = window->minimized;
    cattr_monitor_unlock(monitor);
    return value;
}

CATALYST_BOOL crywn_window_is_maximized(const CRYWNLIB_WINDOW* window) {
    CATTRLIB_MONITOR* monitor = &const_cast<CRYWNLIB_WINDOW*>(window)->monitor;
    cattr_monitor_lock(monitor);
    BYTE value = window->maximized;
    cattr_monitor_unlock(monitor);
    return value;
}

CATALYST_BOOL crywn_window_is_visible(const CRYWNLIB_WINDOW* window) {
    CATTRLIB_MONITOR* monitor = &const_cast<CRYWNLIB_WINDOW*>(window)->monitor;
    cattr_monitor_lock(monitor);
    BYTE value = window->hidden;
    cattr_monitor_unlock(monitor);
    return value ? FALSE : TRUE;
}

CATALYST_BOOL crywn_window_is_hidden(const CRYWNLIB_WINDOW* window) {
    CATTRLIB_MONITOR* monitor = &const_cast<CRYWNLIB_WINDOW*>(window)->monitor;
    cattr_monitor_lock(monitor);
    BYTE value = window->hidden;
    cattr_monitor_unlock(monitor);
    return value;
}
