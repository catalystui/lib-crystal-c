#include "crywnlib.internal.hpp"
#include "catmmlib.hpp"

using namespace catalyst;

enum {
    WINDOW_INIT = 0x01,
    WINDOW_CREATE,
    WINDOW_FREE,
    WINDOW_SUBSCRIBE,
    WINDOW_UNSUBSCRIBE,
    WINDOW_GET_TITLE,
    WINDOW_SET_TITLE,
    WINDOW_GET_SIZE,
    WINDOW_SET_SIZE,
    WINDOW_SHOW,
    WINDOW_HIDE,
    WINDOW_CLOSE,
    WINDOW_EXIT,
    WINDOW_WAIT,
    WINDOW_GET_NATIVE_HANDLES,
    WINDOW_SET_POLL_RATE,
    WINDOW_GET_DISPLAY,
    WINDOW_GET_POSITION,
    WINDOW_GET_SIZE_LIMITS,
    WINDOW_SET_POSITION,
    WINDOW_SET_SIZE_LIMITS,
    WINDOW_SET_FULLSCREEN,
    WINDOW_SET_ICONS,
    WINDOW_REQUEST_FOCUS,
    WINDOW_REQUEST_ATTENTION,
    WINDOW_MINIMIZE,
    WINDOW_MAXIMIZE,
    WINDOW_RESTORE,
    WINDOW_GLFW_CREATE_OPENGL,
    WINDOW_GLFW_MAKE_CURRENT,
    WINDOW_GLFW_GET_FRAMEBUFFER_SIZE,
    WINDOW_GLFW_PRESENT,
    WINDOW_GLFW_SET_VSYNC,
    WINDOW_GLFW_PUMP = 0x23,
    WINDOW_GLFW_CONTEXT_ACQUIRE,
    WINDOW_GLFW_CONTEXT_BIND,
    WINDOW_GLFW_CONTEXT_SET_VSYNC,
    WINDOW_GLFW_CONTEXT_PRESENT,
    WINDOW_GLFW_CONTEXT_DETACH,
    WINDOW_GLFW_CONTEXT_RELEASE,
    WINDOW_SDL3_REQUEST_ATTENTION = 0x2A
};

/* Only the associated thread touches native state. Readers copy this record without dispatch. */
struct WINDOW_STATE {
    USHORT poll_rate;
    CRYWNLIB_WINDOW_FULLSCREEN_MODE fullscreen_mode;
    BOOL closed;
    BOOL live;
    BOOL visible;
    BOOL focused;
    BOOL minimized;
    BOOL maximized;
};

#if defined(CRYWNLIB_GLFW_OPENGL_LOAN)
/* Owner publishes before worker start and reclaims after worker join. */
struct CRYWNLIB_GLFW_OPENGL_CONTEXT {
    CRYWNLIB_NATIVE_WINDOW* native;
    BOOL bound;
};
#endif

struct CRYWNLIB_WINDOW {
    CRYWNLIB_WINDOW_OPTIONS options;
    mutable MONITOR state_monitor;
    WINDOW_STATE state;
    UTF8W title;
    CRYWNLIB_WINDOW_ICON* initial_icons;
    const CRYDPLIB_DISPLAY* displays;
    UINT min_width;
    UINT min_height;
    UINT max_width;
    UINT max_height;
    NINT handles[4];
    BOOL failed_create;
#if defined(CRYWNLIB_GLFW_OPENGL)
    BOOL opengl;
#endif
#if defined(CRYWNLIB_GLFW_OPENGL_LOAN)
    CRYWNLIB_GLFW_OPENGL_CONTEXT context;
#endif
    PROCESS process;
    THREAD thread;
    DISPATCHER dispatcher;
    CRYWNLIB_NATIVE_HOST host;
    BOOL bound_host;
    EVENT events[CRYWNLIB_WINDOW_EVENT_CLOSED + 1];
    CRYWNLIB_NATIVE_WINDOW* native;
    CRYWNLIB_WINDOW* next;
    UINT id;
    BOOL captured_process;
    BOOL captured_thread;
    BOOL owned_dispatcher;
    BOOL busy;
    BOOL closed;
    BOOL releasing;
};

struct WINDOW_REQUEST {
    CRYWNLIB_WINDOW* window;
    BYTE method;
    RESULT result;
    POINTERX operation;
    POINTERW context;
    CRYWNLIB_WINDOW_EVENT event;
    CRYWNLIB_WINDOW_TITLE_READER reader;
    CRYWNLIB_WINDOW_NATIVE_HANDLES_READER handles_reader;
    CRYWNLIB_WINDOW_DISPLAY_READER display_reader;
    const CRYDPLIB_DISPLAY* display;
    const CRYWNLIB_WINDOW_ICON* icons;
    NUINT icon_count;
    USHORT poll_rate;
    CRYWNLIB_WINDOW_FULLSCREEN_MODE fullscreen_mode;
#if defined(CRYWNLIB_SDL3_ATTENTION)
    CRYWNLIB_SDL3_ATTENTION_MODE attention_mode;
#endif
    DOUBLE* x;
    DOUBLE* y;
    DOUBLE requested_x;
    DOUBLE requested_y;
    UINT* max_width;
    UINT* max_height;
    UINT requested_max_width;
    UINT requested_max_height;
    UTF8 title;
    UINT* width;
    UINT* height;
    UINT requested_width;
    UINT requested_height;
};

static CRYWNLIB_WINDOW* windows = 0;
static RESULT window_pump();

static BOOL pumping = FALSE;
static BOOL invoking = FALSE;

static BOOL window_dimensions_valid(UINT dimension) {
    return dimension != 0 && dimension <= (UINT) CATALYST_INT_MAX ? TRUE : FALSE;
}

static BOOL window_event_supported(CRYWNLIB_WINDOW_EVENT event) {
    switch (event) {
        case CRYWNLIB_WINDOW_EVENT_ERRORED:
        case CRYWNLIB_WINDOW_EVENT_REPOSITIONED:
        case CRYWNLIB_WINDOW_EVENT_REFRESH:
        case CRYWNLIB_WINDOW_EVENT_REDRAW:
        case CRYWNLIB_WINDOW_EVENT_FOCUSED:
        case CRYWNLIB_WINDOW_EVENT_UNFOCUSED:
        case CRYWNLIB_WINDOW_EVENT_MINIMIZED:
        case CRYWNLIB_WINDOW_EVENT_MAXIMIZED:
        case CRYWNLIB_WINDOW_EVENT_RESTORED:
        case CRYWNLIB_WINDOW_EVENT_CREATED:
        case CRYWNLIB_WINDOW_EVENT_RESIZED:
        case CRYWNLIB_WINDOW_EVENT_SHOWN:
        case CRYWNLIB_WINDOW_EVENT_HIDDEN:
        case CRYWNLIB_WINDOW_EVENT_CLOSING:
        case CRYWNLIB_WINDOW_EVENT_DISPOSING:
        case CRYWNLIB_WINDOW_EVENT_CLOSED:
            return TRUE;
        default:
            return FALSE;
    }
}

static BOOL window_fullscreen_valid(CRYWNLIB_WINDOW_FULLSCREEN_MODE mode) {
    return mode <= CRYWNLIB_WINDOW_FULLSCREEN_MODE_FULLSCREEN ? TRUE : FALSE;
}

static BOOL window_icons_valid(const CRYWNLIB_WINDOW_ICON* icons, NUINT count) {
    const NUINT maximum = CATALYST_NUINT_MAX;
    for (NUINT index = 0; index < count; ++index) {
        const CRYWNLIB_WINDOW_ICON* icon = &icons[index];
        if (!window_dimensions_valid(icon->width) || !window_dimensions_valid(icon->height)) return FALSE;
        if (icon->width > maximum / 4 || icon->height > maximum / ((NUINT) icon->width * 4)) return FALSE;
        if (icon->size < (NUINT) icon->width * (NUINT) icon->height * 4) return FALSE;
    }
    return TRUE;
}

static NUINT window_icon_extent(const CRYWNLIB_WINDOW_ICON* icon) {
    return (NUINT) icon->width * (NUINT) icon->height * 4;
}

static void window_invoke(CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_EVENT event, POINTERW arguments) {
    BOOL previous = invoking;
    invoking = TRUE;
    window->busy = TRUE;
    cattr_event_invoke(&window->events[event], arguments);
    window->busy = FALSE;
    invoking = previous;
}

static void window_invoke_after_refresh(CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_EVENT event) {
    window_invoke(window, CRYWNLIB_WINDOW_EVENT_REFRESH, window);
    window_invoke(window, event, window);
}

static WINDOW_STATE window_read_state(const CRYWNLIB_WINDOW* window) {
    cattr_monitor_lock(&window->state_monitor);
    WINDOW_STATE state = window->state;
    cattr_monitor_unlock(&window->state_monitor);
    return state;
}

/* Capture native observations on the associated thread, outside the lock. */
static void window_publish_state(CRYWNLIB_WINDOW* window) {
    WINDOW_STATE state = WINDOW_STATE();
    state.poll_rate = window->options.poll_rate;
    state.fullscreen_mode = window->options.fullscreen_mode;
    state.closed = window->closed;
    if (window->native != 0) {
        state.live = TRUE;
        state.visible = crywn_native_is_visible(window->native);
        state.focused = crywn_native_is_focused(window->native);
        state.minimized = crywn_native_is_minimized(window->native);
        state.maximized = crywn_native_is_maximized(window->native);
    }
    cattr_monitor_lock(&window->state_monitor);
    BOOL closed = state.closed && !window->state.closed ? TRUE : FALSE;
    window->state = state;
    if (closed) cattr_monitor_notify_all(&window->state_monitor);
    cattr_monitor_unlock(&window->state_monitor);
}

static void window_destroy(CRYWNLIB_WINDOW* window) {
    window_invoke(window, CRYWNLIB_WINDOW_EVENT_DISPOSING, window);
    CRYWNLIB_WINDOW** link = &windows;
    while (*link != window) link = &(*link)->next;
    *link = window->next;
    crywn_native_destroy(window->native);
    window->native = 0;
    window->closed = TRUE;
    window_publish_state(window);
    window_invoke(window, CRYWNLIB_WINDOW_EVENT_CLOSED, window);
}

static RESULT window_release(CRYWNLIB_WINDOW* window) {
    if (window->native != 0) window_destroy(window);
    window->releasing = TRUE;
    for (BYTE index = 0; index <= CRYWNLIB_WINDOW_EVENT_CLOSED; ++index) {
        RESULT event = cattr_event_free(&window->events[index]);
        if (!status_code_is_success(event.status)) return RESULT(event.status, WINDOW_FREE, 0x04, event.detail);
    }
    if (window->owned_dispatcher) {
        RESULT close = cattr_dispatcher_close(&window->dispatcher);
        if (!status_code_is_success(close.status)) return RESULT(close.status, WINDOW_FREE, 0x05, close.detail);
        RESULT dispatcher = cattr_dispatcher_free(&window->dispatcher);
        if (!status_code_is_success(dispatcher.status)) return RESULT(dispatcher.status, WINDOW_FREE, 0x06, dispatcher.detail);
        window->owned_dispatcher = FALSE;
    }
    if (window->bound_host) {
        crywn_native_unbind_host_thread(&window->host);
        window->bound_host = FALSE;
    }
    if (window->captured_thread) {
        RESULT thread = cattr_thread_free(&window->thread);
        if (!status_code_is_success(thread.status)) return RESULT(thread.status, WINDOW_FREE, 0x07, thread.detail);
        window->captured_thread = FALSE;
    }
    if (window->captured_process) {
        RESULT process = cattr_process_free(&window->process);
        if (!status_code_is_success(process.status)) return RESULT(process.status, WINDOW_FREE, 0x08, process.detail);
        window->captured_process = FALSE;
    }
    if (window->displays != 0) {
        RESULT displays = crydp_displays_free(window->displays);
        if (!status_code_is_success(displays.status)) return RESULT(displays.status, WINDOW_FREE, 0x0C, displays.detail);
        window->displays = 0;
    }
    if (window->initial_icons != 0) {
        RESULT icons = catmm_free(window->initial_icons);
        if (!status_code_is_success(icons.status)) return RESULT(icons.status, WINDOW_FREE, 0x0D, icons.detail);
        window->initial_icons = 0;
    }
    if (window->title != 0) {
        RESULT title = catmm_free(window->title);
        if (!status_code_is_success(title.status)) return RESULT(title.status, WINDOW_FREE, 0x09, title.detail);
        window->title = 0;
    }
    RESULT monitor = cattr_monitor_free(&window->state_monitor);
    if (!status_code_is_success(monitor.status)) return RESULT(monitor.status, WINDOW_FREE, 0x10, monitor.detail);
    RESULT memory = catmm_free(window);
    if (!status_code_is_success(memory.status)) return RESULT(memory.status, WINDOW_FREE, 0x0A, memory.detail);
    return RESULT(STATUS_CODE_SUCCESS, WINDOW_FREE, 0x0B, 0);
}

static RESULT window_init_failure(CRYWNLIB_WINDOW** output, CRYWNLIB_WINDOW* window, RESULT failure) {
    RESULT release = window_release(window);
    if (status_code_is_success(release.status)) return failure;
    *output = window;
    return RESULT(release.status, WINDOW_INIT, 0x0A, release.detail);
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

CATALYST_RESULT crywn_window_init(CRYWNLIB_WINDOW** output, const CRYWNLIB_WINDOW_OPTIONS* options) {
    *output = 0;
    if (!crywn_native_is_host_thread()) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_INIT, 0x01, 0);
    CRYWNLIB_WINDOW_OPTIONS defaults;
    if (options == 0) {
        crywn_window_options_init(&defaults);
        options = &defaults;
    }
    if (!window_dimensions_valid(options->width) || !window_dimensions_valid(options->height)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, WINDOW_INIT, 0x03, 1);
    if (!window_fullscreen_valid(options->fullscreen_mode)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, WINDOW_INIT, 0x0C, 1);
    if (options->icon_count > CATALYST_NUINT_MAX / sizeof(CRYWNLIB_WINDOW_ICON)) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, WINDOW_INIT, 0x0D, 0);
    if (!window_icons_valid(options->icons, options->icon_count)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, WINDOW_INIT, 0x0E, 1);
    NUINT iconBytes = options->icon_count * sizeof(CRYWNLIB_WINDOW_ICON);
    for (NUINT index = 0; index < options->icon_count; ++index) {
        NUINT extent = window_icon_extent(&options->icons[index]);
        if (extent > CATALYST_NUINT_MAX - iconBytes) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, WINDOW_INIT, 0x0F, 0);
        iconBytes += extent;
    }
    NUINT titleBytes = 0;
    while (options->title[titleBytes] != 0) {
        if (titleBytes == CATALYST_NUINT_MAX - 1) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, WINDOW_INIT, 0x04, 0);
        ++titleBytes;
    }
    ++titleBytes;
    POINTERW memory;
    RESULT allocation = catmm_alloc(&memory, sizeof(CRYWNLIB_WINDOW));
    if (!status_code_is_success(allocation.status)) return RESULT(allocation.status, WINDOW_INIT, 0x05, allocation.detail);
    CRYWNLIB_WINDOW* window = (CRYWNLIB_WINDOW*) memory;
    *window = CRYWNLIB_WINDOW();
    window->options = *options;
    for (BYTE index = 0; index <= CRYWNLIB_WINDOW_EVENT_CLOSED; ++index) cattr_event_init(&window->events[index]);
    RESULT monitor = cattr_monitor_create(&window->state_monitor);
    if (!status_code_is_success(monitor.status)) return window_init_failure(output, window, RESULT(monitor.status, WINDOW_INIT, 0x11, monitor.detail));
    window->state.poll_rate = options->poll_rate;
    window->state.fullscreen_mode = options->fullscreen_mode;
    allocation = catmm_alloc(&memory, titleBytes);
    if (!status_code_is_success(allocation.status)) return window_init_failure(output, window, RESULT(allocation.status, WINDOW_INIT, 0x06, allocation.detail));
    window->title = (UTF8W) memory;
    catmm_copy(window->title, options->title, titleBytes);
    window->options.title = window->title;
    window->options.icons = 0;
    if (iconBytes != 0) {
        allocation = catmm_alloc(&memory, iconBytes);
        if (!status_code_is_success(allocation.status)) return window_init_failure(output, window, RESULT(allocation.status, WINDOW_INIT, 0x10, allocation.detail));
        window->initial_icons = (CRYWNLIB_WINDOW_ICON*) memory;
        BYTE* pixels = (BYTE*) (window->initial_icons + options->icon_count);
        for (NUINT index = 0; index < options->icon_count; ++index) {
            CRYWNLIB_WINDOW_ICON* icon = &window->initial_icons[index];
            *icon = options->icons[index];
            icon->size = window_icon_extent(icon);
            catmm_copy(pixels, icon->pixels, icon->size);
            icon->pixels = pixels;
            pixels += icon->size;
        }
        window->options.icons = window->initial_icons;
    }
    {
        RESULT process = cattr_process_current(&window->process);
        if (!status_code_is_success(process.status)) return window_init_failure(output, window, RESULT(process.status, WINDOW_INIT, 0x07, process.detail));
        window->captured_process = TRUE;
        RESULT thread = cattr_thread_current(&window->thread, &window->process);
        if (!status_code_is_success(thread.status)) return window_init_failure(output, window, RESULT(thread.status, WINDOW_INIT, 0x08, thread.detail));
        window->captured_thread = TRUE;
    }
    if (options->dispatcher != 0 && !cattr_thread_equals(options->dispatcher->thread, &window->thread)) return window_init_failure(output, window, RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_INIT, 0x02, 0));
    if (options->dispatcher == 0) {
        RESULT dispatcher = cattr_dispatcher_create(&window->dispatcher, &window->thread, 0, CRYWNLIB_WINDOW_DEFAULT_DISPATCHER_CAPACITY);
        window->owned_dispatcher = status_code_is_success(dispatcher.status) || window->dispatcher.state != 0 ? TRUE : FALSE;
        if (!status_code_is_success(dispatcher.status)) return window_init_failure(output, window, RESULT(dispatcher.status, WINDOW_INIT, 0x09, dispatcher.detail));
        window->options.dispatcher = &window->dispatcher;
    }
    crywn_native_bind_host_thread(&window->host, &window->thread);
    window->bound_host = TRUE;
    *output = window;
    return RESULT(STATUS_CODE_SUCCESS, WINDOW_INIT, 0x0B, 0);
}

static RESULT window_execute(WINDOW_REQUEST* request) {
    CRYWNLIB_WINDOW* window = request->window;
    BYTE method = request->method;
    if (invoking || window->busy || window->releasing || window->failed_create) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, method, 0x01, 0);
    if (method == WINDOW_CREATE || method == WINDOW_GLFW_CREATE_OPENGL) {
        if (window->native != 0 || window->closed) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, method, 0x02, 0);
        const BOOL opengl = method == WINDOW_GLFW_CREATE_OPENGL ? TRUE : FALSE;
        RESULT created = crywn_native_create(&window->native, &window->options, &window->id, opengl);
        if (!status_code_is_success(created.status)) {
            window->failed_create = TRUE;
            return RESULT(created.status, method, 0x03, created.detail);
        }
        if (window->options.icon_count != 0 && !crywn_native_set_icons(window->native, window->options.icons, window->options.icon_count)) {
            crywn_native_destroy(window->native);
            window->native = 0;
            window->failed_create = TRUE;
            return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, method, 0x05, 0);
        }
        if (window->options.fullscreen_mode != CRYWNLIB_WINDOW_FULLSCREEN_MODE_WINDOWED && !crywn_native_set_fullscreen(window->native, window->options.fullscreen_mode, 0, window->options.fullscreen_mode == CRYWNLIB_WINDOW_FULLSCREEN_MODE_BORDERLESS ? 0 : window->options.width, window->options.fullscreen_mode == CRYWNLIB_WINDOW_FULLSCREEN_MODE_BORDERLESS ? 0 : window->options.height)) {
            crywn_native_destroy(window->native);
            window->native = 0;
            window->failed_create = TRUE;
            return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, method, 0x06, 0);
        }
    #if defined(CRYWNLIB_GLFW_OPENGL)
        window->opengl = opengl;
    #endif
        window_publish_state(window);
        window->next = windows;
        windows = window;
        window_invoke(window, CRYWNLIB_WINDOW_EVENT_CREATED, window);
        return RESULT(STATUS_CODE_SUCCESS, method, 0x04, 0);
    }
    if (method == WINDOW_SUBSCRIBE || method == WINDOW_UNSUBSCRIBE) {
        if (!window_event_supported(request->event)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, method, 0x02, 1);
        EVENT* event = &window->events[request->event];
        if (method == WINDOW_SUBSCRIBE) {
            RESULT result = cattr_event_subscribe(event, request->operation, request->context);
            if (!status_code_is_success(result.status)) return RESULT(result.status, method, 0x03, result.detail);
            return RESULT(STATUS_CODE_SUCCESS, method, 0x04, 0);
        }
        if (!cattr_event_unsubscribe(event, request->operation, request->context)) return RESULT(STATUS_CODE_SUCCESS_NOOP, method, 0x03, 0);
        return RESULT(STATUS_CODE_SUCCESS, method, 0x04, 0);
    }
    if (method == WINDOW_GET_NATIVE_HANDLES) {
        NUINT count = window->native == 0 ? 0 : crywn_native_get_handles(window->native, window->handles, 4);
        if (count == 0 && window->native != 0) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, method, 0x02, 0);
        window->busy = TRUE;
        request->handles_reader(request->context, count == 0 ? 0 : window->handles, count);
        window->busy = FALSE;
        return RESULT(STATUS_CODE_SUCCESS, method, 0x04, 0);
    }
    if (method == WINDOW_GET_DISPLAY) {
        const CRYDPLIB_DISPLAY* display = 0;
        RESULT capture = RESULT(STATUS_CODE_SUCCESS, method, 0x07, 0);
        if (window->native != 0) {
            DOUBLE x;
            DOUBLE y;
            UINT width;
            UINT height;
            if (!crywn_native_get_display_geometry(window->native, &x, &y, &width, &height)) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, method, 0x02, 0);
            if (window->displays != 0) {
                RESULT release = crydp_displays_free(window->displays);
                if (!status_code_is_success(release.status)) return RESULT(release.status, method, 0x04, release.detail);
                window->displays = 0;
            }
            NUINT count;
            RESULT result = crydp_displays_get(&window->displays, &count);
            if (status_code_is_error(result.status) || status_code_is_fatal(result.status)) return RESULT(result.status, method, 0x05, result.detail);
            for (NUINT index = 0; index < count; ++index) {
                const CRYDPLIB_DISPLAY* candidate = &window->displays[index];
                if (candidate->x != x || candidate->y != y || candidate->width != width || candidate->height != height) continue;
                if (display != 0) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, method, 0x06, 0);
                display = candidate;
            }
            if (!status_code_is_success(result.status)) capture = RESULT(result.status, method, 0x08, result.detail);
        }
        window->busy = TRUE;
        request->display_reader(request->context, display);
        window->busy = FALSE;
        return capture;
    }
    if (method == WINDOW_SET_POLL_RATE) {
        if (window->options.poll_rate == request->poll_rate) return RESULT(STATUS_CODE_SUCCESS_NOOP, method, 0x02, 0);
        window->options.poll_rate = request->poll_rate;
        window_publish_state(window);
        return RESULT(STATUS_CODE_SUCCESS, method, 0x04, 0);
    }
    if (method == WINDOW_WAIT) {
        if (window->closed) return RESULT(STATUS_CODE_SUCCESS_NOOP, method, 0x06, 0);
        if (window->native == 0) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, method, 0x07, 0);
        return RESULT(STATUS_CODE_SUCCESS, method, 0x08, 0);
    }
    if (window->native == 0) {
        if (window->closed && (method == WINDOW_CLOSE || method == WINDOW_EXIT)) return RESULT(STATUS_CODE_SUCCESS_NOOP, method, 0x02, 0);
        return RESULT(STATUS_CODE_ERROR_INVALID_STATE, method, 0x03, 0);
    }
    switch (method) {
        case WINDOW_GET_TITLE: {
            UTF8 title = crywn_native_get_title(window->native);
            if (title == 0) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, method, 0x04, 0);
            window->busy = TRUE;
            request->reader(request->context, title);
            window->busy = FALSE;
            return RESULT(STATUS_CODE_SUCCESS, method, 0x05, 0);
        }
        case WINDOW_SET_TITLE:
            if (!crywn_native_set_title(window->native, request->title)) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, method, 0x04, 0);
            return RESULT(STATUS_CODE_SUCCESS, method, 0x05, 0);
        case WINDOW_GET_SIZE:
            if (!crywn_native_get_size(window->native, request->width, request->height)) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, method, 0x04, 0);
            return RESULT(STATUS_CODE_SUCCESS, method, 0x05, 0);
        case WINDOW_SET_SIZE:
            if (!window_dimensions_valid(request->requested_width)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, method, 0x04, 1);
            if (!window_dimensions_valid(request->requested_height)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, method, 0x05, 2);
            if (!crywn_native_set_size(window->native, request->requested_width, request->requested_height)) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, method, 0x06, 0);
            return RESULT(STATUS_CODE_SUCCESS, method, 0x07, 0);
        case WINDOW_GET_POSITION:
            if (!crywn_native_get_position(window->native, request->x, request->y)) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, method, 0x04, 0);
            return RESULT(STATUS_CODE_SUCCESS, method, 0x05, 0);
        case WINDOW_SET_POSITION:
            if (!crywn_native_set_position(window->native, request->requested_x, request->requested_y)) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, method, 0x04, 0);
            return RESULT(STATUS_CODE_SUCCESS, method, 0x05, 0);
        case WINDOW_GET_SIZE_LIMITS:
            *request->width = window->min_width;
            *request->height = window->min_height;
            *request->max_width = window->max_width;
            *request->max_height = window->max_height;
            return RESULT(STATUS_CODE_SUCCESS, method, 0x04, 0);
        case WINDOW_SET_SIZE_LIMITS: {
            const UINT minWidth = request->requested_width;
            const UINT minHeight = request->requested_height;
            const UINT maxWidth = request->requested_max_width;
            const UINT maxHeight = request->requested_max_height;
            if (minWidth > (UINT) CATALYST_INT_MAX) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, method, 0x04, 1);
            if (minHeight > (UINT) CATALYST_INT_MAX) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, method, 0x05, 2);
            if (maxWidth > (UINT) CATALYST_INT_MAX || (maxWidth != 0 && maxWidth < minWidth)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, method, 0x06, 3);
            if (maxHeight > (UINT) CATALYST_INT_MAX || (maxHeight != 0 && maxHeight < minHeight)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, method, 0x07, 4);
            if (!crywn_native_set_size_limits(window->native, minWidth, minHeight, maxWidth, maxHeight)) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, method, 0x08, 0);
            window->min_width = minWidth;
            window->min_height = minHeight;
            window->max_width = maxWidth;
            window->max_height = maxHeight;
            return RESULT(STATUS_CODE_SUCCESS, method, 0x09, 0);
        }
        case WINDOW_SET_FULLSCREEN: {
            if (!window_fullscreen_valid(request->fullscreen_mode)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, method, 0x04, 1);
            if (request->requested_width > (UINT) CATALYST_INT_MAX) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, method, 0x05, 3);
            if (request->requested_height > (UINT) CATALYST_INT_MAX) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, method, 0x06, 4);
            if (!crywn_native_set_fullscreen(window->native, request->fullscreen_mode, request->display, request->requested_width, request->requested_height)) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, method, 0x07, 0);
            window->options.fullscreen_mode = request->fullscreen_mode;
            window_publish_state(window);
            return RESULT(STATUS_CODE_SUCCESS, method, 0x08, 0);
        }
        case WINDOW_SET_ICONS:
            if (!window_icons_valid(request->icons, request->icon_count)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, method, 0x04, 1);
            if (!crywn_native_set_icons(window->native, request->icons, request->icon_count)) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, method, 0x05, 0);
            return RESULT(STATUS_CODE_SUCCESS, method, 0x06, 0);
        case WINDOW_REQUEST_FOCUS:
            if (!crywn_native_request_focus(window->native)) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, method, 0x04, 0);
            window_publish_state(window);
            return RESULT(STATUS_CODE_SUCCESS, method, 0x05, 0);
        case WINDOW_REQUEST_ATTENTION:
            if (!crywn_native_request_attention(window->native)) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, method, 0x04, 0);
            return RESULT(STATUS_CODE_SUCCESS, method, 0x05, 0);
    #if defined(CRYWNLIB_SDL3_ATTENTION)
        case WINDOW_SDL3_REQUEST_ATTENTION:
            if (request->attention_mode > CRYWNLIB_SDL3_ATTENTION_UNTIL_FOCUSED) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, method, 0x04, 1);
            if (!crywn_native_sdl3_request_attention(window->native, request->attention_mode)) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, method, 0x05, 0);
            return RESULT(STATUS_CODE_SUCCESS, method, 0x06, 0);
    #endif
        case WINDOW_MINIMIZE:
            if (!crywn_native_minimize(window->native)) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, method, 0x04, 0);
            window_publish_state(window);
            return RESULT(STATUS_CODE_SUCCESS, method, 0x05, 0);
        case WINDOW_MAXIMIZE:
            if (!crywn_native_maximize(window->native)) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, method, 0x04, 0);
            window_publish_state(window);
            return RESULT(STATUS_CODE_SUCCESS, method, 0x05, 0);
        case WINDOW_RESTORE:
            if (!crywn_native_restore(window->native)) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, method, 0x04, 0);
            window_publish_state(window);
            return RESULT(STATUS_CODE_SUCCESS, method, 0x05, 0);
        case WINDOW_SHOW:
        case WINDOW_HIDE: {
            BOOL visible = method == WINDOW_SHOW ? TRUE : FALSE;
            if (crywn_native_is_visible(window->native) == visible) return RESULT(STATUS_CODE_SUCCESS_NOOP, method, 0x04, 0);
            if (!crywn_native_set_visible(window->native, visible)) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, method, 0x05, 0);
            window_publish_state(window);
            return RESULT(STATUS_CODE_SUCCESS, method, 0x06, 0);
        }
        case WINDOW_CLOSE: {
            CRYWNLIB_WINDOW_CLOSING_ARGS arguments;
            arguments.window = window;
            arguments.cancel = FALSE;
            window_invoke(window, CRYWNLIB_WINDOW_EVENT_CLOSING, &arguments);
            if (arguments.cancel) return RESULT(STATUS_CODE_SUCCESS_NOOP, method, 0x04, 0);
        #if defined(CRYWNLIB_GLFW_OPENGL_LOAN)
            if (window->context.native != 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, method, 0x06, 0);
        #endif
            window_destroy(window);
            return RESULT(STATUS_CODE_SUCCESS, method, 0x05, 0);
        }
        case WINDOW_EXIT:
        #if defined(CRYWNLIB_GLFW_OPENGL_LOAN)
            if (window->context.native != 0) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, method, 0x05, 0);
        #endif
            window_destroy(window);
            return RESULT(STATUS_CODE_SUCCESS, method, 0x04, 0);
        default:
            return RESULT(STATUS_CODE_ERROR_INVALID_STATE, method, 0xFE, 0);
    }
}

static void window_submit_operation(POINTERW arguments) {
    WINDOW_REQUEST* request = (WINDOW_REQUEST*) arguments;
    request->result = window_execute(request);
}

static RESULT window_submit(WINDOW_REQUEST* request, CRYWNLIB_WINDOW* window, BYTE method) {
    request->window = window;
    request->method = method;
    RESULT dispatch = cattr_dispatcher_submit(window->options.dispatcher, (POINTERX) window_submit_operation, request, TRUE, CATALYST_NUINT_MAX);
    if (!status_code_is_success(dispatch.status)) return RESULT(dispatch.status, method, 0xFF, dispatch.detail);
    return request->result;
}

CATALYST_RESULT crywn_window_create(CRYWNLIB_WINDOW* window) {
    WINDOW_REQUEST request;
    return window_submit(&request, window, WINDOW_CREATE);
}

CATALYST_RESULT crywn_window_free(CRYWNLIB_WINDOW* window) {
    if (!crywn_native_is_host_thread()) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_FREE, 0x01, 0);
    if (window->busy) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_FREE, 0x02, 0);
#if defined(CRYWNLIB_GLFW_OPENGL_LOAN)
    if (window->context.native != 0) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_FREE, 0x11, 0);
#endif
    return window_release(window);
}

CATALYST_RESULT crywn_window_subscribe(CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_EVENT event, CATTRLIB_POINTERX operation, CATMMLIB_POINTERW context) {
    WINDOW_REQUEST request;
    request.event = event;
    request.operation = operation;
    request.context = context;
    return window_submit(&request, window, WINDOW_SUBSCRIBE);
}

CATALYST_RESULT crywn_window_unsubscribe(CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_EVENT event, CATTRLIB_POINTERX operation, CATMMLIB_POINTERW context) {
    WINDOW_REQUEST request;
    request.event = event;
    request.operation = operation;
    request.context = context;
    return window_submit(&request, window, WINDOW_UNSUBSCRIBE);
}

CATTRLIB_DISPATCHER* crywn_window_get_dispatcher(const CRYWNLIB_WINDOW* window) {
    return window->options.dispatcher;
}

CATALYST_RESULT crywn_window_get_title(const CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_TITLE_READER reader, CATMMLIB_POINTERW context) {
    WINDOW_REQUEST request;
    request.reader = reader;
    request.context = context;
    return window_submit(&request, (CRYWNLIB_WINDOW*) window, WINDOW_GET_TITLE);
}

CATALYST_RESULT crywn_window_set_title(CRYWNLIB_WINDOW* window, CATALYST_UTF8 title) {
    WINDOW_REQUEST request;
    request.title = title;
    return window_submit(&request, window, WINDOW_SET_TITLE);
}

CATALYST_RESULT crywn_window_get_size(const CRYWNLIB_WINDOW* window, CATALYST_UINT* width, CATALYST_UINT* height) {
    WINDOW_REQUEST request;
    request.width = width;
    request.height = height;
    return window_submit(&request, (CRYWNLIB_WINDOW*) window, WINDOW_GET_SIZE);
}

CATALYST_USHORT crywn_window_get_poll_rate(const CRYWNLIB_WINDOW* window) {
    return window_read_state(window).poll_rate;
}

CRYWNLIB_WINDOW_FULLSCREEN_MODE crywn_window_get_fullscreen_mode(const CRYWNLIB_WINDOW* window) {
    return window_read_state(window).fullscreen_mode;
}

CATALYST_BOOL crywn_window_is_resizable(const CRYWNLIB_WINDOW* window) {
    return window->options.resizable;
}

CATALYST_BOOL crywn_window_is_decorated(const CRYWNLIB_WINDOW* window) {
    return window->options.decorated;
}

CATALYST_BOOL crywn_window_is_focused(const CRYWNLIB_WINDOW* window) {
    return window_read_state(window).focused;
}

CATALYST_BOOL crywn_window_is_unfocused(const CRYWNLIB_WINDOW* window) {
    WINDOW_STATE state = window_read_state(window);
    return state.live && !state.focused ? TRUE : FALSE;
}

CATALYST_BOOL crywn_window_is_minimized(const CRYWNLIB_WINDOW* window) {
    return window_read_state(window).minimized;
}

CATALYST_BOOL crywn_window_is_maximized(const CRYWNLIB_WINDOW* window) {
    return window_read_state(window).maximized;
}

CATALYST_BOOL crywn_window_is_visible(const CRYWNLIB_WINDOW* window) {
    return window_read_state(window).visible;
}

CATALYST_BOOL crywn_window_is_hidden(const CRYWNLIB_WINDOW* window) {
    WINDOW_STATE state = window_read_state(window);
    return state.live && !state.visible ? TRUE : FALSE;
}

CATALYST_BOOL crywn_window_is_closed(const CRYWNLIB_WINDOW* window) {
    return window_read_state(window).closed;
}

CATALYST_RESULT crywn_window_set_size(CRYWNLIB_WINDOW* window, CATALYST_UINT width, CATALYST_UINT height) {
    WINDOW_REQUEST request;
    request.requested_width = width;
    request.requested_height = height;
    return window_submit(&request, window, WINDOW_SET_SIZE);
}

CATALYST_RESULT crywn_window_show(CRYWNLIB_WINDOW* window) {
    WINDOW_REQUEST request;
    return window_submit(&request, window, WINDOW_SHOW);
}

CATALYST_RESULT crywn_window_hide(CRYWNLIB_WINDOW* window) {
    WINDOW_REQUEST request;
    return window_submit(&request, window, WINDOW_HIDE);
}

CATALYST_RESULT crywn_window_close(CRYWNLIB_WINDOW* window) {
    WINDOW_REQUEST request;
    return window_submit(&request, window, WINDOW_CLOSE);
}

CATALYST_RESULT crywn_window_exit(CRYWNLIB_WINDOW* window) {
    WINDOW_REQUEST request;
    return window_submit(&request, window, WINDOW_EXIT);
}

static RESULT window_pump() {
    if (pumping || invoking) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_WAIT, 0x02, 0);
    if (windows == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, WINDOW_WAIT, 0x03, 0);
    pumping = TRUE;
    if (!crywn_native_pump()) {
        pumping = FALSE;
        return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, WINDOW_WAIT, 0x16, 0);
    }
    UINT id;
    BYTE event;
    for (BYTE count = 0; count < 64 && windows != 0 && crywn_native_poll(&id, &event); ++count) {
        if (event == CRYWNLIB_NATIVE_EVENT_NONE) continue;
        CRYWNLIB_WINDOW* window = windows;
        while (window != 0 && window->id != id) window = window->next;
        if (window == 0 || window->busy) continue;
        switch (event) {
            case CRYWNLIB_NATIVE_EVENT_SHOWN:
            case CRYWNLIB_NATIVE_EVENT_HIDDEN:
            case CRYWNLIB_NATIVE_EVENT_FOCUSED:
            case CRYWNLIB_NATIVE_EVENT_UNFOCUSED:
            case CRYWNLIB_NATIVE_EVENT_MINIMIZED:
            case CRYWNLIB_NATIVE_EVENT_MAXIMIZED:
            case CRYWNLIB_NATIVE_EVENT_RESTORED:
                window_publish_state(window);
                break;
        }
        switch (event) {
            case CRYWNLIB_NATIVE_EVENT_RESIZED:
                window_invoke(window, CRYWNLIB_WINDOW_EVENT_RESIZED, window);
                break;
            case CRYWNLIB_NATIVE_EVENT_SHOWN:
                window_invoke(window, CRYWNLIB_WINDOW_EVENT_SHOWN, window);
                break;
            case CRYWNLIB_NATIVE_EVENT_HIDDEN:
                window_invoke(window, CRYWNLIB_WINDOW_EVENT_HIDDEN, window);
                break;
            case CRYWNLIB_NATIVE_EVENT_REPOSITIONED:
                window_invoke_after_refresh(window, CRYWNLIB_WINDOW_EVENT_REPOSITIONED);
                break;
            case CRYWNLIB_NATIVE_EVENT_REFRESH:
                window_invoke(window, CRYWNLIB_WINDOW_EVENT_REFRESH, window);
                break;
            case CRYWNLIB_NATIVE_EVENT_REDRAW:
                window_invoke_after_refresh(window, CRYWNLIB_WINDOW_EVENT_REDRAW);
                break;
            case CRYWNLIB_NATIVE_EVENT_FOCUSED:
                window_invoke_after_refresh(window, CRYWNLIB_WINDOW_EVENT_FOCUSED);
                break;
            case CRYWNLIB_NATIVE_EVENT_UNFOCUSED:
                window_invoke_after_refresh(window, CRYWNLIB_WINDOW_EVENT_UNFOCUSED);
                break;
            case CRYWNLIB_NATIVE_EVENT_MINIMIZED:
                window_invoke_after_refresh(window, CRYWNLIB_WINDOW_EVENT_MINIMIZED);
                break;
            case CRYWNLIB_NATIVE_EVENT_MAXIMIZED:
                window_invoke_after_refresh(window, CRYWNLIB_WINDOW_EVENT_MAXIMIZED);
                break;
            case CRYWNLIB_NATIVE_EVENT_RESTORED:
                window_invoke_after_refresh(window, CRYWNLIB_WINDOW_EVENT_RESTORED);
                break;
            case CRYWNLIB_NATIVE_EVENT_CLOSE: {
                WINDOW_REQUEST request;
                request.window = window;
                request.method = WINDOW_CLOSE;
                RESULT close = window_execute(&request);
                if (!status_code_is_success(close.status)) {
                    CRYWNLIB_WINDOW_ERROR_ARGS arguments;
                    arguments.window = window;
                    arguments.result = close;
                    window_invoke(window, CRYWNLIB_WINDOW_EVENT_ERRORED, &arguments);
                    pumping = FALSE;
                    return RESULT(close.status, WINDOW_WAIT, 0x04, close.detail);
                }
                break;
            }
        }
    }
    pumping = FALSE;
    return RESULT(STATUS_CODE_SUCCESS, WINDOW_WAIT, 0x05, 0);
}

CATALYST_RESULT crywn_window_get_native_handles(const CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_NATIVE_HANDLES_READER reader, CATMMLIB_POINTERW context) {
    WINDOW_REQUEST request;
    request.handles_reader = reader;
    request.context = context;
    return window_submit(&request, (CRYWNLIB_WINDOW*) window, WINDOW_GET_NATIVE_HANDLES);
}

CATALYST_RESULT crywn_window_set_poll_rate(CRYWNLIB_WINDOW* window, CATALYST_USHORT rate) {
    WINDOW_REQUEST request;
    request.poll_rate = rate;
    return window_submit(&request, window, WINDOW_SET_POLL_RATE);
}

CATALYST_RESULT crywn_window_get_display(const CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_DISPLAY_READER reader, CATMMLIB_POINTERW context) {
    WINDOW_REQUEST request;
    request.display_reader = reader;
    request.context = context;
    return window_submit(&request, (CRYWNLIB_WINDOW*) window, WINDOW_GET_DISPLAY);
}

CATALYST_RESULT crywn_window_get_position(const CRYWNLIB_WINDOW* window, CATALYST_DOUBLE* x, CATALYST_DOUBLE* y) {
    WINDOW_REQUEST request;
    request.x = x;
    request.y = y;
    return window_submit(&request, (CRYWNLIB_WINDOW*) window, WINDOW_GET_POSITION);
}

CATALYST_RESULT crywn_window_set_position(CRYWNLIB_WINDOW* window, CATALYST_DOUBLE x, CATALYST_DOUBLE y) {
    WINDOW_REQUEST request;
    request.requested_x = x;
    request.requested_y = y;
    return window_submit(&request, window, WINDOW_SET_POSITION);
}

CATALYST_RESULT crywn_window_get_size_limits(const CRYWNLIB_WINDOW* window, CATALYST_UINT* min_width, CATALYST_UINT* min_height, CATALYST_UINT* max_width, CATALYST_UINT* max_height) {
    WINDOW_REQUEST request;
    request.width = min_width;
    request.height = min_height;
    request.max_width = max_width;
    request.max_height = max_height;
    return window_submit(&request, (CRYWNLIB_WINDOW*) window, WINDOW_GET_SIZE_LIMITS);
}

CATALYST_RESULT crywn_window_set_size_limits(CRYWNLIB_WINDOW* window, CATALYST_UINT min_width, CATALYST_UINT min_height, CATALYST_UINT max_width, CATALYST_UINT max_height) {
    WINDOW_REQUEST request;
    request.requested_width = min_width;
    request.requested_height = min_height;
    request.requested_max_width = max_width;
    request.requested_max_height = max_height;
    return window_submit(&request, window, WINDOW_SET_SIZE_LIMITS);
}

CATALYST_RESULT crywn_window_set_fullscreen(CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_FULLSCREEN_MODE mode, const CRYDPLIB_DISPLAY* display, CATALYST_UINT width, CATALYST_UINT height) {
    WINDOW_REQUEST request;
    request.fullscreen_mode = mode;
    request.display = display;
    request.requested_width = width;
    request.requested_height = height;
    return window_submit(&request, window, WINDOW_SET_FULLSCREEN);
}

CATALYST_RESULT crywn_window_set_icons(CRYWNLIB_WINDOW* window, const CRYWNLIB_WINDOW_ICON* icons, CATALYST_NUINT count) {
    WINDOW_REQUEST request;
    request.icons = icons;
    request.icon_count = count;
    return window_submit(&request, window, WINDOW_SET_ICONS);
}

CATALYST_RESULT crywn_window_request_focus(CRYWNLIB_WINDOW* window) {
    WINDOW_REQUEST request;
    return window_submit(&request, window, WINDOW_REQUEST_FOCUS);
}

CATALYST_RESULT crywn_window_request_attention(CRYWNLIB_WINDOW* window) {
    WINDOW_REQUEST request;
    return window_submit(&request, window, WINDOW_REQUEST_ATTENTION);
}

#if defined(CRYWNLIB_SDL3_ATTENTION)
CATALYST_RESULT crywn_sdl3_window_request_attention(CRYWNLIB_WINDOW* window, CRYWNLIB_SDL3_ATTENTION_MODE mode) {
    WINDOW_REQUEST request;
    request.attention_mode = mode;
    return window_submit(&request, window, WINDOW_SDL3_REQUEST_ATTENTION);
}
#endif

CATALYST_RESULT crywn_window_minimize(CRYWNLIB_WINDOW* window) {
    WINDOW_REQUEST request;
    return window_submit(&request, window, WINDOW_MINIMIZE);
}

CATALYST_RESULT crywn_window_maximize(CRYWNLIB_WINDOW* window) {
    WINDOW_REQUEST request;
    return window_submit(&request, window, WINDOW_MAXIMIZE);
}

CATALYST_RESULT crywn_window_restore(CRYWNLIB_WINDOW* window) {
    WINDOW_REQUEST request;
    return window_submit(&request, window, WINDOW_RESTORE);
}

static BOOL window_closed(POINTERW arguments) {
    return ((const WINDOW_STATE*) arguments)->closed;
}

static RESULT window_wait_other_thread(CRYWNLIB_WINDOW* window) {
    cattr_monitor_lock(&window->state_monitor);
    if (window->state.closed) {
        cattr_monitor_unlock(&window->state_monitor);
        return RESULT(STATUS_CODE_SUCCESS_NOOP, WINDOW_WAIT, 0x0E, 0);
    }
    if (!window->state.live) {
        cattr_monitor_unlock(&window->state_monitor);
        return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_WAIT, 0x0F, 0);
    }
    RESULT wait = cattr_monitor_wait(&window->state_monitor, CATALYST_NUINT_MAX, window_closed, &window->state);
    cattr_monitor_unlock(&window->state_monitor);
    if (!status_code_is_success(wait.status)) return RESULT(wait.status, WINDOW_WAIT, 0x10, wait.detail);
    return RESULT(STATUS_CODE_SUCCESS, WINDOW_WAIT, 0x11, 0);
}

CATALYST_RESULT crywn_window_wait(CRYWNLIB_WINDOW* window) {
    /* Use this live window's captured identity, not the changing backend host list. */
    THREAD caller;
    RESULT capture = cattr_thread_current(&caller, &window->process);
    if (!status_code_is_success(capture.status)) return RESULT(capture.status, WINDOW_WAIT, 0x0C, capture.detail);
    BOOL associated = cattr_thread_equals(&window->thread, &caller);
    RESULT release = cattr_thread_free(&caller);
    if (!status_code_is_success(release.status)) return RESULT(release.status, WINDOW_WAIT, 0x0D, release.detail);
    if (!associated) return window_wait_other_thread(window);
    WINDOW_REQUEST request;
    request.window = window;
    request.method = WINDOW_WAIT;
    RESULT entered = window_execute(&request);
    if (entered.status != STATUS_CODE_SUCCESS) return entered;
    while (!window->closed) {
        RESULT pumped = window_pump();
        if (!status_code_is_success(pumped.status)) return pumped;
        if (window->closed) break;
        RESULT work = cattr_dispatcher_poll(window->options.dispatcher);
        if (!status_code_is_success(work.status)) return RESULT(work.status, WINDOW_WAIT, 0x09, work.detail);
        if (window->closed || work.status != STATUS_CODE_SUCCESS_NOOP || window->options.poll_rate == CATALYST_USHORT_MAX) continue;
        const NUINT interval = window->options.poll_rate == 0 ? 16 : window->options.poll_rate;
        RESULT ready = cattr_dispatcher_wait(window->options.dispatcher, interval);
        if (!status_code_is_success(ready.status) && ready.status != STATUS_CODE_ERROR_TIMEOUT) return RESULT(ready.status, WINDOW_WAIT, 0x0A, ready.detail);
    }
    return RESULT(STATUS_CODE_SUCCESS, WINDOW_WAIT, 0x0B, 0);
}

#if defined(CRYWNLIB_GLFW_OPENGL)
static BOOL window_opengl_ready(const CRYWNLIB_WINDOW* window) {
    return crywn_native_is_host_thread() && !invoking && !window->busy && !window->releasing && window->native != 0 && window->opengl ? TRUE : FALSE;
}

CATALYST_RESULT crywn_glfw_window_create_opengl(CRYWNLIB_WINDOW* window) {
    if (!crywn_native_is_host_thread()) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_GLFW_CREATE_OPENGL, 0x07, 0);
    WINDOW_REQUEST request;
    request.window = window;
    request.method = WINDOW_GLFW_CREATE_OPENGL;
    return window_execute(&request);
}

CATALYST_RESULT crywn_glfw_opengl_make_current(CRYWNLIB_WINDOW* window) {
    if (!window_opengl_ready(window)) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_GLFW_MAKE_CURRENT, 0x01, 0);
#if defined(CRYWNLIB_GLFW_OPENGL_LOAN)
    if (window->context.native != 0) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_GLFW_MAKE_CURRENT, 0x04, 0);
#endif
    if (!crywn_native_opengl_make_current(window->native)) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, WINDOW_GLFW_MAKE_CURRENT, 0x02, 0);
    return RESULT(STATUS_CODE_SUCCESS, WINDOW_GLFW_MAKE_CURRENT, 0x03, 0);
}

CATALYST_RESULT crywn_glfw_opengl_get_framebuffer_size(CRYWNLIB_WINDOW* window, CATALYST_UINT* width, CATALYST_UINT* height) {
    if (!window_opengl_ready(window)) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_GLFW_GET_FRAMEBUFFER_SIZE, 0x01, 0);
    if (!crywn_native_opengl_get_framebuffer_size(window->native, width, height)) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, WINDOW_GLFW_GET_FRAMEBUFFER_SIZE, 0x02, 0);
    return RESULT(STATUS_CODE_SUCCESS, WINDOW_GLFW_GET_FRAMEBUFFER_SIZE, 0x03, 0);
}

CATALYST_RESULT crywn_glfw_opengl_present(CRYWNLIB_WINDOW* window) {
    if (!window_opengl_ready(window)) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_GLFW_PRESENT, 0x01, 0);
#if defined(CRYWNLIB_GLFW_OPENGL_LOAN)
    if (window->context.native != 0) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_GLFW_PRESENT, 0x04, 0);
#endif
    if (!crywn_native_opengl_present(window->native)) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, WINDOW_GLFW_PRESENT, 0x02, 0);
    return RESULT(STATUS_CODE_SUCCESS, WINDOW_GLFW_PRESENT, 0x03, 0);
}

CATALYST_RESULT crywn_glfw_opengl_set_vsync(CRYWNLIB_WINDOW* window, CATALYST_BOOL enabled) {
    if (!window_opengl_ready(window)) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_GLFW_SET_VSYNC, 0x01, 0);
#if defined(CRYWNLIB_GLFW_OPENGL_LOAN)
    if (window->context.native != 0) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_GLFW_SET_VSYNC, 0x05, 0);
#endif
    if (!crywn_native_opengl_make_current(window->native)) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, WINDOW_GLFW_SET_VSYNC, 0x02, 0);
    if (!crywn_native_opengl_set_vsync(enabled)) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, WINDOW_GLFW_SET_VSYNC, 0x03, 0);
    return RESULT(STATUS_CODE_SUCCESS, WINDOW_GLFW_SET_VSYNC, 0x04, 0);
}

CATALYST_RESULT crywn_glfw_opengl_pump(CRYWNLIB_WINDOW* window) {
    if (!window_opengl_ready(window)) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_GLFW_PUMP, 0x01, 0);
    RESULT pumped = window_pump();
    if (!status_code_is_success(pumped.status)) return RESULT(pumped.status, WINDOW_GLFW_PUMP, 0x02, pumped.detail);
    if (window->closed) return RESULT(STATUS_CODE_SUCCESS, WINDOW_GLFW_PUMP, 0x03, 0);
    RESULT work = cattr_dispatcher_poll(window->options.dispatcher);
    if (!status_code_is_success(work.status)) return RESULT(work.status, WINDOW_GLFW_PUMP, 0x04, work.detail);
    return RESULT(STATUS_CODE_SUCCESS, WINDOW_GLFW_PUMP, 0x05, 0);
}
#if defined(CRYWNLIB_GLFW_OPENGL_LOAN)
CATALYST_RESULT crywn_glfw_opengl_context_acquire(CRYWNLIB_WINDOW* window, CRYWNLIB_GLFW_OPENGL_CONTEXT** context) {
    *context = 0;
    if (!window_opengl_ready(window) || window->context.native != 0) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_GLFW_CONTEXT_ACQUIRE, 0x01, 0);
    if (!crywn_native_opengl_detach()) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, WINDOW_GLFW_CONTEXT_ACQUIRE, 0x02, 0);
    window->context.bound = FALSE;
    window->context.native = window->native;
    *context = &window->context;
    return RESULT(STATUS_CODE_SUCCESS, WINDOW_GLFW_CONTEXT_ACQUIRE, 0x03, 0);
}

CATALYST_RESULT crywn_glfw_opengl_context_bind(CRYWNLIB_GLFW_OPENGL_CONTEXT* context) {
    if (context->bound) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_GLFW_CONTEXT_BIND, 0x01, 0);
    if (!crywn_native_opengl_make_current(context->native)) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, WINDOW_GLFW_CONTEXT_BIND, 0x02, 0);
    context->bound = TRUE;
    return RESULT(STATUS_CODE_SUCCESS, WINDOW_GLFW_CONTEXT_BIND, 0x03, 0);
}

CRYWNLIB_GLFW_OPENGL_PROC crywn_glfw_opengl_get_diagnostic_proc(CRYWNLIB_GLFW_OPENGL_CONTEXT* context, CRYWNLIB_GLFW_OPENGL_DIAGNOSTIC_PROC selector) {
    if (!context->bound) return 0;
    return crywn_native_opengl_get_diagnostic_proc(selector);
}

CATALYST_BOOL crywn_glfw_opengl_has_debug_extension(CRYWNLIB_GLFW_OPENGL_CONTEXT* context, CRYWNLIB_GLFW_OPENGL_DEBUG_EXTENSION selector) {
    if (!context->bound) return FALSE;
    return crywn_native_opengl_has_debug_extension(selector);
}

CATALYST_RESULT crywn_glfw_opengl_context_set_vsync(CRYWNLIB_GLFW_OPENGL_CONTEXT* context, CATALYST_BOOL enabled) {
    if (!context->bound) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_GLFW_CONTEXT_SET_VSYNC, 0x01, 0);
    if (!crywn_native_opengl_set_vsync(enabled)) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, WINDOW_GLFW_CONTEXT_SET_VSYNC, 0x02, 0);
    return RESULT(STATUS_CODE_SUCCESS, WINDOW_GLFW_CONTEXT_SET_VSYNC, 0x03, 0);
}

CATALYST_RESULT crywn_glfw_opengl_context_present(CRYWNLIB_GLFW_OPENGL_CONTEXT* context) {
    if (!context->bound) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_GLFW_CONTEXT_PRESENT, 0x01, 0);
    if (!crywn_native_opengl_present(context->native)) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, WINDOW_GLFW_CONTEXT_PRESENT, 0x02, 0);
    return RESULT(STATUS_CODE_SUCCESS, WINDOW_GLFW_CONTEXT_PRESENT, 0x03, 0);
}

CATALYST_RESULT crywn_glfw_opengl_context_detach(CRYWNLIB_GLFW_OPENGL_CONTEXT* context) {
    if (!context->bound) return RESULT(STATUS_CODE_SUCCESS_NOOP, WINDOW_GLFW_CONTEXT_DETACH, 0x01, 0);
    if (!crywn_native_opengl_detach()) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, WINDOW_GLFW_CONTEXT_DETACH, 0x02, 0);
    context->bound = FALSE;
    return RESULT(STATUS_CODE_SUCCESS, WINDOW_GLFW_CONTEXT_DETACH, 0x03, 0);
}

CATALYST_RESULT crywn_glfw_opengl_context_release(CRYWNLIB_WINDOW* window, CRYWNLIB_GLFW_OPENGL_CONTEXT* context) {
    if (!window_opengl_ready(window) || window->context.native == 0) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_GLFW_CONTEXT_RELEASE, 0x01, 0);
    if (context != &window->context) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, WINDOW_GLFW_CONTEXT_RELEASE, 0x02, 1);
    if (context->bound) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_GLFW_CONTEXT_RELEASE, 0x03, 0);
    context->native = 0;
    return RESULT(STATUS_CODE_SUCCESS, WINDOW_GLFW_CONTEXT_RELEASE, 0x04, 0);
}
#endif
#endif
