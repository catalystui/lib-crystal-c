#include "../crywnlib.internal.hpp"
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

using namespace catalyst;

static CRYWNLIB_NATIVE_HOST* hosts = 0;

BOOL crywn_native_is_host_thread() {
    if (SDL_WasInit(SDL_INIT_VIDEO) && !SDL_IsMainThread()) return FALSE;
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

BOOL crywn_native_pump() {
    // SDL_PollEvent pumps the backend itself.
    return TRUE;
}

RESULT crywn_native_create(CRYWNLIB_NATIVE_WINDOW** native, const CRYWNLIB_WINDOW_OPTIONS* options, UINT* id, BOOL) {
    SDL_SetMainReady();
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
    UINT identifier = (UINT) SDL_GetWindowID(window);
    if (identifier == 0) {
        SDL_DestroyWindow(window);
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, 0x01, 0x03, 0);
    }
    *id = identifier;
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
        case SDL_EVENT_WINDOW_MOVED: *event = CRYWNLIB_NATIVE_EVENT_REPOSITIONED; break;
        case SDL_EVENT_WINDOW_EXPOSED:
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: *event = CRYWNLIB_NATIVE_EVENT_REDRAW; break;
        case SDL_EVENT_WINDOW_FOCUS_GAINED: *event = CRYWNLIB_NATIVE_EVENT_FOCUSED; break;
        case SDL_EVENT_WINDOW_FOCUS_LOST: *event = CRYWNLIB_NATIVE_EVENT_UNFOCUSED; break;
        case SDL_EVENT_WINDOW_MINIMIZED: *event = CRYWNLIB_NATIVE_EVENT_MINIMIZED; break;
        case SDL_EVENT_WINDOW_MAXIMIZED: *event = CRYWNLIB_NATIVE_EVENT_MAXIMIZED; break;
        case SDL_EVENT_WINDOW_RESTORED: *event = CRYWNLIB_NATIVE_EVENT_RESTORED; break;
        case SDL_EVENT_WINDOW_RESIZED: *event = CRYWNLIB_NATIVE_EVENT_RESIZED; break;
        case SDL_EVENT_WINDOW_SHOWN: *event = CRYWNLIB_NATIVE_EVENT_SHOWN; break;
        case SDL_EVENT_WINDOW_HIDDEN: *event = CRYWNLIB_NATIVE_EVENT_HIDDEN; break;
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED: *event = CRYWNLIB_NATIVE_EVENT_CLOSE; break;
        default: *event = CRYWNLIB_NATIVE_EVENT_NONE; return TRUE;
    }
    *id = (UINT) native.window.windowID;
    return TRUE;
}

BOOL crywn_native_get_position(CRYWNLIB_NATIVE_WINDOW* native, DOUBLE* x, DOUBLE* y) {
    SDL_Window* window = (SDL_Window*) native;
    SDL_PropertiesID properties = SDL_GetWindowProperties(window);
    if (SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, 0)) return FALSE;
    SDL_Rect primary;
    int nativeX;
    int nativeY;
    if (!SDL_GetDisplayBounds(SDL_GetPrimaryDisplay(), &primary) || !SDL_GetWindowPosition(window, &nativeX, &nativeY)) return FALSE;
    *x = (DOUBLE) nativeX - (DOUBLE) primary.x;
    *y = (DOUBLE) nativeY - (DOUBLE) primary.y;
    return TRUE;
}

BOOL crywn_native_set_position(CRYWNLIB_NATIVE_WINDOW* native, DOUBLE x, DOUBLE y) {
    SDL_Window* window = (SDL_Window*) native;
    SDL_PropertiesID properties = SDL_GetWindowProperties(window);
    if (SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, 0)) return FALSE;
    SDL_Rect primary;
    if (!SDL_GetDisplayBounds(SDL_GetPrimaryDisplay(), &primary)) return FALSE;
    DOUBLE nativeX = x + (DOUBLE) primary.x;
    DOUBLE nativeY = y + (DOUBLE) primary.y;
    if (!(nativeX >= (DOUBLE) CATALYST_INT_MIN && nativeX <= (DOUBLE) CATALYST_INT_MAX && nativeY >= (DOUBLE) CATALYST_INT_MIN && nativeY <= (DOUBLE) CATALYST_INT_MAX)) return FALSE;
    int pixelX = (int) nativeX;
    int pixelY = (int) nativeY;
    if (SDL_WINDOWPOS_ISCENTERED(pixelX) || SDL_WINDOWPOS_ISCENTERED(pixelY) || SDL_WINDOWPOS_ISUNDEFINED(pixelX) || SDL_WINDOWPOS_ISUNDEFINED(pixelY)) return FALSE;
    return SDL_SetWindowPosition(window, pixelX, pixelY) ? TRUE : FALSE;
}

BOOL crywn_native_set_size_limits(CRYWNLIB_NATIVE_WINDOW* native, UINT min_width, UINT min_height, UINT max_width, UINT max_height) {
    if (min_width > (UINT) CATALYST_INT_MAX || min_height > (UINT) CATALYST_INT_MAX || max_width > (UINT) CATALYST_INT_MAX || max_height > (UINT) CATALYST_INT_MAX) return FALSE;
    if ((max_width && min_width > max_width) || (max_height && min_height > max_height)) return FALSE;
    SDL_Window* window = (SDL_Window*) native;
    int oldMinWidth;
    int oldMinHeight;
    int oldMaxWidth;
    int oldMaxHeight;
    if (!SDL_GetWindowMinimumSize(window, &oldMinWidth, &oldMinHeight) || !SDL_GetWindowMaximumSize(window, &oldMaxWidth, &oldMaxHeight)) return FALSE;
    // A simultaneous change can cross the old limits in opposite directions.
    if (!SDL_SetWindowMaximumSize(window, 0, 0) || !SDL_SetWindowMinimumSize(window, (int) min_width, (int) min_height) || !SDL_SetWindowMaximumSize(window, (int) max_width, (int) max_height)) {
        SDL_SetWindowMaximumSize(window, 0, 0);
        SDL_SetWindowMinimumSize(window, oldMinWidth, oldMinHeight);
        SDL_SetWindowMaximumSize(window, oldMaxWidth, oldMaxHeight);
        return FALSE;
    }
    return TRUE;
}

BOOL crywn_native_get_display_geometry(CRYWNLIB_NATIVE_WINDOW* native, DOUBLE* x, DOUBLE* y, UINT* width, UINT* height) {
    SDL_DisplayID id = SDL_GetDisplayForWindow((SDL_Window*) native);
    if (!id) return FALSE;
    SDL_Rect bounds;
    SDL_Rect primary;
    if (!SDL_GetDisplayBounds(id, &bounds) || !SDL_GetDisplayBounds(SDL_GetPrimaryDisplay(), &primary)) return FALSE;
    const SDL_DisplayMode* desktop = SDL_GetDesktopDisplayMode(id);
    if (!desktop) return FALSE;
    DOUBLE pixelWidth = (DOUBLE) desktop->w * (DOUBLE) desktop->pixel_density;
    DOUBLE pixelHeight = (DOUBLE) desktop->h * (DOUBLE) desktop->pixel_density;
    if (!(pixelWidth >= 1.0 && pixelWidth <= CATALYST_UINT_MAX && pixelHeight >= 1.0 && pixelHeight <= CATALYST_UINT_MAX)) return FALSE;
    *x = (DOUBLE) bounds.x - (DOUBLE) primary.x;
    *y = (DOUBLE) bounds.y - (DOUBLE) primary.y;
    *width = (UINT) (pixelWidth + 0.5);
    *height = (UINT) (pixelHeight + 0.5);
    return TRUE;
}

static SDL_DisplayID crywn_sdl_find_display(const CRYDPLIB_DISPLAY* display) {
    SDL_Rect primary;
    if (!SDL_GetDisplayBounds(SDL_GetPrimaryDisplay(), &primary)) return 0;
    int count;
    SDL_DisplayID* displays = SDL_GetDisplays(&count);
    if (displays == 0) return 0;
    SDL_DisplayID matched = 0;
    for (int index = 0; index < count; index++) {
        SDL_Rect bounds;
        if (!SDL_GetDisplayBounds(displays[index], &bounds)) continue;
        const SDL_DisplayMode* desktop = SDL_GetDesktopDisplayMode(displays[index]);
        if (!desktop) continue;
        DOUBLE pixelWidth = (DOUBLE) desktop->w * (DOUBLE) desktop->pixel_density;
        DOUBLE pixelHeight = (DOUBLE) desktop->h * (DOUBLE) desktop->pixel_density;
        if ((DOUBLE) bounds.x - (DOUBLE) primary.x != display->x || (DOUBLE) bounds.y - (DOUBLE) primary.y != display->y) continue;
        if (!(pixelWidth >= (DOUBLE) display->width - 0.5 && pixelWidth < (DOUBLE) display->width + 0.5 && pixelHeight >= (DOUBLE) display->height - 0.5 && pixelHeight < (DOUBLE) display->height + 0.5)) continue;
        if (matched) {
            matched = 0;
            break;
        }
        matched = displays[index];
    }
    SDL_free(displays);
    return matched;
}

BOOL crywn_native_set_fullscreen(CRYWNLIB_NATIVE_WINDOW* native, CRYWNLIB_WINDOW_FULLSCREEN_MODE mode, const CRYDPLIB_DISPLAY* display, UINT width, UINT height) {
    SDL_Window* window = (SDL_Window*) native;
    if (mode == CRYWNLIB_WINDOW_FULLSCREEN_MODE_WINDOWED) {
        return SDL_SetWindowFullscreen(window, false) ? TRUE : FALSE;
    }
    if (width > (UINT) CATALYST_INT_MAX || height > (UINT) CATALYST_INT_MAX) return FALSE;
    SDL_DisplayID oldDisplay = SDL_GetDisplayForWindow(window);
    SDL_DisplayID target = display ? crywn_sdl_find_display(display) : oldDisplay;
    if (!target) return FALSE;
    const SDL_DisplayMode* desktop = SDL_GetDesktopDisplayMode(target);
    if (!desktop) return FALSE;
    SDL_DisplayMode closest;
    const SDL_DisplayMode* requested = 0;
    int targetWidth = width ? (int) width : desktop->w;
    int targetHeight = height ? (int) height : desktop->h;
    if (mode == CRYWNLIB_WINDOW_FULLSCREEN_MODE_FULLSCREEN) {
        if (!SDL_GetClosestFullscreenDisplayMode(target, targetWidth, targetHeight, desktop->refresh_rate, true, &closest)) return FALSE;
        if (closest.w != targetWidth || closest.h != targetHeight) return FALSE;
        requested = &closest;
    } else if (mode != CRYWNLIB_WINDOW_FULLSCREEN_MODE_BORDERLESS || targetWidth != desktop->w || targetHeight != desktop->h) {
        return FALSE;
    }
    SDL_Rect bounds;
    if (target != oldDisplay && !SDL_GetDisplayBounds(target, &bounds)) return FALSE;
    SDL_WindowFlags flags = SDL_GetWindowFlags(window);
    if (target != oldDisplay) {
        if (flags & SDL_WINDOW_FULLSCREEN) {
            // SDL cannot transactionally move an existing fullscreen window between displays.
            return FALSE;
        }
        if (SDL_WINDOWPOS_ISCENTERED(bounds.x) || SDL_WINDOWPOS_ISCENTERED(bounds.y) || SDL_WINDOWPOS_ISUNDEFINED(bounds.x) || SDL_WINDOWPOS_ISUNDEFINED(bounds.y)) return FALSE;
        if (!SDL_SetWindowPosition(window, bounds.x, bounds.y)) return FALSE;
    }
    if (!SDL_SetWindowFullscreenMode(window, requested)) return FALSE;
    return SDL_SetWindowFullscreen(window, true) ? TRUE : FALSE;
}

BOOL crywn_native_set_icons(CRYWNLIB_NATIVE_WINDOW* native, const CRYWNLIB_WINDOW_ICON* icons, NUINT count) {
    if (count == 0) return FALSE; // SDL cannot restore the default icon.
    for (NUINT index = 0; index < count; index++) {
        UINT width = icons[index].width;
        UINT height = icons[index].height;
        if (width == 0 || width > (UINT) CATALYST_INT_MAX / 4 || height == 0 || height > (UINT) CATALYST_INT_MAX) return FALSE;
        NUINT pitch = (NUINT) width * 4;
        if ((NUINT) height > icons[index].size / pitch) return FALSE;
    }
    SDL_Surface* main = SDL_CreateSurfaceFrom((int) icons[0].width, (int) icons[0].height, SDL_PIXELFORMAT_RGBA32, (void*) icons[0].pixels, (int) (icons[0].width * 4));
    if (!main) return FALSE;
    for (NUINT index = 1; index < count; index++) {
        SDL_Surface* borrowed = SDL_CreateSurfaceFrom((int) icons[index].width, (int) icons[index].height, SDL_PIXELFORMAT_RGBA32, (void*) icons[index].pixels, (int) (icons[index].width * 4));
        if (!borrowed) {
            SDL_DestroySurface(main);
            return FALSE;
        }
        // SDL's converted window icon retains references to alternate surfaces.
        SDL_Surface* alternate = SDL_DuplicateSurface(borrowed);
        SDL_DestroySurface(borrowed);
        if (!alternate) {
            SDL_DestroySurface(main);
            return FALSE;
        }
        BOOL added = SDL_AddSurfaceAlternateImage(main, alternate) ? TRUE : FALSE;
        SDL_DestroySurface(alternate);
        if (!added) {
            SDL_DestroySurface(main);
            return FALSE;
        }
    }
    BOOL applied = SDL_SetWindowIcon((SDL_Window*) native, main) ? TRUE : FALSE;
    SDL_DestroySurface(main);
    return applied;
}

BOOL crywn_native_request_focus(CRYWNLIB_NATIVE_WINDOW* native) {
    return SDL_RaiseWindow((SDL_Window*) native) ? TRUE : FALSE;
}

BOOL crywn_native_sdl3_request_attention(CRYWNLIB_NATIVE_WINDOW* native, CRYWNLIB_SDL3_ATTENTION_MODE mode) {
    SDL_FlashOperation operation = SDL_FLASH_UNTIL_FOCUSED;
    switch (mode) {
        case CRYWNLIB_SDL3_ATTENTION_CANCEL: operation = SDL_FLASH_CANCEL; break;
        case CRYWNLIB_SDL3_ATTENTION_BRIEFLY: operation = SDL_FLASH_BRIEFLY; break;
    }
    return SDL_FlashWindow((SDL_Window*) native, operation) ? TRUE : FALSE;
}

BOOL crywn_native_request_attention(CRYWNLIB_NATIVE_WINDOW* native) {
    return crywn_native_sdl3_request_attention(native, CRYWNLIB_SDL3_ATTENTION_UNTIL_FOCUSED);
}

BOOL crywn_native_minimize(CRYWNLIB_NATIVE_WINDOW* native) {
    return SDL_MinimizeWindow((SDL_Window*) native) ? TRUE : FALSE;
}

BOOL crywn_native_maximize(CRYWNLIB_NATIVE_WINDOW* native) {
    return SDL_MaximizeWindow((SDL_Window*) native) ? TRUE : FALSE;
}

BOOL crywn_native_restore(CRYWNLIB_NATIVE_WINDOW* native) {
    return SDL_RestoreWindow((SDL_Window*) native) ? TRUE : FALSE;
}

BOOL crywn_native_is_focused(CRYWNLIB_NATIVE_WINDOW* native) {
    return (SDL_GetWindowFlags((SDL_Window*) native) & SDL_WINDOW_INPUT_FOCUS) ? TRUE : FALSE;
}

BOOL crywn_native_is_minimized(CRYWNLIB_NATIVE_WINDOW* native) {
    return (SDL_GetWindowFlags((SDL_Window*) native) & SDL_WINDOW_MINIMIZED) ? TRUE : FALSE;
}

BOOL crywn_native_is_maximized(CRYWNLIB_NATIVE_WINDOW* native) {
    return (SDL_GetWindowFlags((SDL_Window*) native) & SDL_WINDOW_MAXIMIZED) ? TRUE : FALSE;
}

NUINT crywn_native_get_handles(CRYWNLIB_NATIVE_WINDOW* native, NINT* handles, NUINT capacity) {
    if (capacity == 0) return 0;
    SDL_PropertiesID properties = SDL_GetWindowProperties((SDL_Window*) native);
    if (!properties) return 0;
#if defined(SDL_PLATFORM_WIN32)
    void* window = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WIN32_HWND_POINTER, 0);
    if (window == 0) return 0;
    handles[0] = (NINT) window;
    if (capacity < 2) return 1;
    void* instance = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WIN32_INSTANCE_POINTER, 0);
    if (instance == 0) return 1;
    handles[1] = (NINT) instance;
    if (capacity < 3) return 2;
    void* device = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WIN32_HDC_POINTER, 0);
    if (device == 0) return 2;
    handles[2] = (NINT) device;
    return 3;
#elif defined(SDL_PLATFORM_MACOS)
    void* window = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, 0);
    if (window == 0) return 0;
    handles[0] = (NINT) window;
#elif defined(SDL_PLATFORM_LINUX)
    void* display = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, 0);
    if (display) {
        void* surface = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, 0);
        if (surface == 0) return 0;
        handles[0] = (NINT) surface;
    } else {
        display = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, 0);
        Sint64 window = SDL_GetNumberProperty(properties, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
        if (display == 0 || window <= 0 || (Uint64) window > (Uint64) CATALYST_NUINT_MAX) return 0;
        handles[0] = (NINT) (NUINT) window;
    }
    if (capacity > 1) {
        handles[1] = (NINT) display;
        return 2;
    }
#else
    return 0;
#endif
    return 1;
}
