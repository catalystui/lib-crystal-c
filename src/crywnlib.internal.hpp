#ifndef CRYWNLIB_INTERNAL_HPP
#define CRYWNLIB_INTERNAL_HPP
#include "crywnlib.h"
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
    CRYWNLIB_NATIVE_EVENT_CLOSE
};

catalyst::BOOL crywn_native_is_host_thread();
void crywn_native_bind_host_thread(CRYWNLIB_NATIVE_HOST* host, catalyst::THREAD* thread);
void crywn_native_unbind_host_thread(CRYWNLIB_NATIVE_HOST* host);
catalyst::BOOL crywn_native_pump();
catalyst::RESULT crywn_native_create(CRYWNLIB_NATIVE_WINDOW** native, const CRYWNLIB_WINDOW_OPTIONS* options, catalyst::UINT* id);
void crywn_native_destroy(CRYWNLIB_NATIVE_WINDOW* native);
catalyst::BOOL crywn_native_set_title(CRYWNLIB_NATIVE_WINDOW* native, catalyst::UTF8 title);
catalyst::UTF8 crywn_native_get_title(CRYWNLIB_NATIVE_WINDOW* native);
catalyst::BOOL crywn_native_get_size(CRYWNLIB_NATIVE_WINDOW* native, catalyst::UINT* width, catalyst::UINT* height);
catalyst::BOOL crywn_native_set_size(CRYWNLIB_NATIVE_WINDOW* native, catalyst::UINT width, catalyst::UINT height);
catalyst::BOOL crywn_native_set_visible(CRYWNLIB_NATIVE_WINDOW* native, catalyst::BOOL visible);
catalyst::BOOL crywn_native_is_visible(CRYWNLIB_NATIVE_WINDOW* native);
catalyst::BOOL crywn_native_poll(catalyst::UINT* id, catalyst::BYTE* event);

#endif
