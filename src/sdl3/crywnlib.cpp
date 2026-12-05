#include "../crywnlib.internal.hpp"
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

using namespace catalyst;

static SDL_ThreadID host_thread = 0;

BOOL crywn_native_is_host_thread() {
    if (host_thread != 0 && host_thread != SDL_GetCurrentThreadID()) return FALSE;
    return !SDL_WasInit(SDL_INIT_VIDEO) || SDL_IsMainThread() ? TRUE : FALSE;
}

void crywn_native_bind_host_thread(CRYWNLIB_NATIVE_HOST*, THREAD*) {
    if (host_thread == 0) {
        SDL_SetMainReady();
        host_thread = SDL_GetCurrentThreadID();
    }
}

void crywn_native_unbind_host_thread(CRYWNLIB_NATIVE_HOST*) {}

BOOL crywn_native_pump() {
    return TRUE;
}

RESULT crywn_native_create(CRYWNLIB_NATIVE_WINDOW** native, const CRYWNLIB_WINDOW_OPTIONS* options, UINT* id) {
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, 0x01, 0x01, 0);
    SDL_WindowFlags flags = 0;
    if (options->hidden) flags |= SDL_WINDOW_HIDDEN;
    if (options->resizable) flags |= SDL_WINDOW_RESIZABLE;
    if (!options->decorated) flags |= SDL_WINDOW_BORDERLESS;
    SDL_Window* window = SDL_CreateWindow((const char*) options->title, (int) options->width, (int) options->height, flags);
    if (window == 0) {
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, 0x01, 0x02, 0);
    }
    *id = (UINT) SDL_GetWindowID(window);
    if (*id == 0) {
        SDL_DestroyWindow(window);
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, 0x01, 0x03, 0);
    }
    *native = (CRYWNLIB_NATIVE_WINDOW*) window;
    return RESULT(STATUS_CODE_SUCCESS, 0x01, 0x04, 0);
}

void crywn_native_destroy(CRYWNLIB_NATIVE_WINDOW* native) {
    SDL_DestroyWindow((SDL_Window*) native);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

BOOL crywn_native_set_title(CRYWNLIB_NATIVE_WINDOW* native, UTF8 title) {
    return SDL_SetWindowTitle((SDL_Window*) native, (const char*) title) ? TRUE : FALSE;
}

UTF8 crywn_native_get_title(CRYWNLIB_NATIVE_WINDOW* native) {
    return (UTF8) SDL_GetWindowTitle((SDL_Window*) native);
}

BOOL crywn_native_get_size(CRYWNLIB_NATIVE_WINDOW* native, UINT* width, UINT* height) {
    int nativeWidth;
    int nativeHeight;
    if (!SDL_GetWindowSize((SDL_Window*) native, &nativeWidth, &nativeHeight)) return FALSE;
    *width = (UINT) nativeWidth;
    *height = (UINT) nativeHeight;
    return TRUE;
}

BOOL crywn_native_set_size(CRYWNLIB_NATIVE_WINDOW* native, UINT width, UINT height) {
    return SDL_SetWindowSize((SDL_Window*) native, (int) width, (int) height) ? TRUE : FALSE;
}

BOOL crywn_native_set_visible(CRYWNLIB_NATIVE_WINDOW* native, BOOL visible) {
    if (visible) return SDL_ShowWindow((SDL_Window*) native) ? TRUE : FALSE;
    return SDL_HideWindow((SDL_Window*) native) ? TRUE : FALSE;
}

BOOL crywn_native_is_visible(CRYWNLIB_NATIVE_WINDOW* native) {
    return (SDL_GetWindowFlags((SDL_Window*) native) & SDL_WINDOW_HIDDEN) == 0 ? TRUE : FALSE;
}

BOOL crywn_native_poll(UINT* id, BYTE* event) {
    SDL_Event native;
    if (!SDL_PollEvent(&native)) return FALSE;
    switch (native.type) {
        case SDL_EVENT_WINDOW_RESIZED: *event = CRYWNLIB_NATIVE_EVENT_RESIZED; break;
        case SDL_EVENT_WINDOW_SHOWN: *event = CRYWNLIB_NATIVE_EVENT_SHOWN; break;
        case SDL_EVENT_WINDOW_HIDDEN: *event = CRYWNLIB_NATIVE_EVENT_HIDDEN; break;
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED: *event = CRYWNLIB_NATIVE_EVENT_CLOSE; break;
        default: *event = CRYWNLIB_NATIVE_EVENT_NONE; return TRUE;
    }
    *id = (UINT) native.window.windowID;
    return TRUE;
}
