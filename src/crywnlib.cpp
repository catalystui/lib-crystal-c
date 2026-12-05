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
    WINDOW_PUMP
};

struct CRYWNLIB_WINDOW {
    CRYWNLIB_WINDOW_OPTIONS options;
    UTF8W title;
    PROCESS process;
    THREAD thread;
    DISPATCHER dispatcher;
    CRYWNLIB_NATIVE_HOST host;
    EVENT events[CRYWNLIB_WINDOW_EVENT_CLOSED + 1];
    CRYWNLIB_NATIVE_WINDOW* native;
    CRYWNLIB_WINDOW* next;
    UINT id;
    BOOL bound_host;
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
    UTF8 title;
    UINT* width;
    UINT* height;
    UINT requested_width;
    UINT requested_height;
};

static CRYWNLIB_WINDOW* windows = 0;
static BOOL pumping = FALSE;
static BOOL invoking = FALSE;

static BOOL window_dimensions_valid(UINT dimension) {
    return dimension != 0 && dimension <= (UINT) CATALYST_INT_MAX ? TRUE : FALSE;
}

static BOOL window_event_supported(CRYWNLIB_WINDOW_EVENT event) {
    switch (event) {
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

static void window_invoke(CRYWNLIB_WINDOW* window, CRYWNLIB_WINDOW_EVENT event, POINTERW arguments) {
    BOOL previous = invoking;
    invoking = TRUE;
    window->busy = TRUE;
    cattr_event_invoke(&window->events[event], arguments);
    window->busy = FALSE;
    invoking = previous;
}

static void window_destroy(CRYWNLIB_WINDOW* window) {
    window_invoke(window, CRYWNLIB_WINDOW_EVENT_DISPOSING, window);
    CRYWNLIB_WINDOW** link = &windows;
    while (*link != window) link = &(*link)->next;
    *link = window->next;
    crywn_native_destroy(window->native);
    window->native = 0;
    window->closed = TRUE;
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
    if (window->title != 0) {
        RESULT title = catmm_free(window->title);
        if (!status_code_is_success(title.status)) return RESULT(title.status, WINDOW_FREE, 0x09, title.detail);
        window->title = 0;
    }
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
    allocation = catmm_alloc(&memory, titleBytes);
    if (!status_code_is_success(allocation.status)) return window_init_failure(output, window, RESULT(allocation.status, WINDOW_INIT, 0x06, allocation.detail));
    window->title = (UTF8W) memory;
    catmm_copy(window->title, options->title, titleBytes);
    window->options.title = window->title;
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
    if (window->busy || window->releasing) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, method, 0x01, 0);
    if (method == WINDOW_CREATE) {
        if (window->native != 0 || window->closed) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, method, 0x02, 0);
        RESULT created = crywn_native_create(&window->native, &window->options, &window->id);
        if (!status_code_is_success(created.status)) return RESULT(created.status, method, 0x03, created.detail);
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
        case WINDOW_SHOW:
        case WINDOW_HIDE: {
            BOOL visible = method == WINDOW_SHOW ? TRUE : FALSE;
            if (crywn_native_is_visible(window->native) == visible) return RESULT(STATUS_CODE_SUCCESS_NOOP, method, 0x04, 0);
            if (!crywn_native_set_visible(window->native, visible)) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, method, 0x05, 0);
            return RESULT(STATUS_CODE_SUCCESS, method, 0x06, 0);
        }
        case WINDOW_CLOSE: {
            CRYWNLIB_WINDOW_CLOSING_ARGS arguments;
            arguments.window = window;
            arguments.cancel = FALSE;
            window_invoke(window, CRYWNLIB_WINDOW_EVENT_CLOSING, &arguments);
            if (arguments.cancel) return RESULT(STATUS_CODE_SUCCESS_NOOP, method, 0x04, 0);
            window_destroy(window);
            return RESULT(STATUS_CODE_SUCCESS, method, 0x05, 0);
        }
        case WINDOW_EXIT:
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

CATALYST_BOOL crywn_window_is_visible(const CRYWNLIB_WINDOW* window) {
    return window->native != 0 ? crywn_native_is_visible(window->native) : FALSE;
}

CATALYST_BOOL crywn_window_is_hidden(const CRYWNLIB_WINDOW* window) {
    return window->native != 0 && !crywn_native_is_visible(window->native) ? TRUE : FALSE;
}

CATALYST_BOOL crywn_window_is_closed(const CRYWNLIB_WINDOW* window) {
    return window->closed;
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

CATALYST_RESULT crywn_window_pump(void) {
    if (!crywn_native_is_host_thread()) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_PUMP, 0x01, 0);
    if (pumping || invoking) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, WINDOW_PUMP, 0x02, 0);
    if (windows == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, WINDOW_PUMP, 0x03, 0);
    pumping = TRUE;
    if (!crywn_native_pump()) {
        pumping = FALSE;
        return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, WINDOW_PUMP, 0x06, 0);
    }
    UINT id;
    BYTE event;
    for (BYTE count = 0; count < 64 && windows != 0 && crywn_native_poll(&id, &event); ++count) {
        if (event == CRYWNLIB_NATIVE_EVENT_NONE) continue;
        CRYWNLIB_WINDOW* window = windows;
        while (window != 0 && window->id != id) window = window->next;
        if (window == 0 || window->busy) continue;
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
            case CRYWNLIB_NATIVE_EVENT_CLOSE: {
                WINDOW_REQUEST request;
                request.window = window;
                request.method = WINDOW_CLOSE;
                RESULT close = window_execute(&request);
                if (!status_code_is_success(close.status)) {
                    pumping = FALSE;
                    return RESULT(close.status, WINDOW_PUMP, 0x04, close.detail);
                }
                break;
            }
        }
    }
    pumping = FALSE;
    return RESULT(STATUS_CODE_SUCCESS, WINDOW_PUMP, 0x05, 0);
}
