#ifndef CRYWNLIB_HPP
#define CRYWNLIB_HPP
#include "catalyst.hpp"
#include "crywnlib.h"

namespace catalyst {
namespace window {

/* See crywnlib.h for shared contracts. */

/* -------------------------------------------------------------------------------------------------
 * C++ API :: DISPLAY DEFINITIONS
 * ------------------------------------------------------------------------------------------------- */

/** The cardinal orientation of a display. */
typedef ::CRYWNLIB_DISPLAY_ORIENTATION DISPLAY_ORIENTATION;

static const DISPLAY_ORIENTATION DISPLAY_ORIENTATION_UNKNOWN = CRYWNLIB_DISPLAY_ORIENTATION_UNKNOWN;
static const DISPLAY_ORIENTATION DISPLAY_ORIENTATION_LANDSCAPE = CRYWNLIB_DISPLAY_ORIENTATION_LANDSCAPE;
static const DISPLAY_ORIENTATION DISPLAY_ORIENTATION_PORTRAIT = CRYWNLIB_DISPLAY_ORIENTATION_PORTRAIT;
static const DISPLAY_ORIENTATION DISPLAY_ORIENTATION_LANDSCAPE_FLIPPED = CRYWNLIB_DISPLAY_ORIENTATION_LANDSCAPE_FLIPPED;
static const DISPLAY_ORIENTATION DISPLAY_ORIENTATION_PORTRAIT_FLIPPED = CRYWNLIB_DISPLAY_ORIENTATION_PORTRAIT_FLIPPED;

#if CATALYST_SUPPORTS_32BIT && CATALYST_SUPPORTS_DOUBLE

/** A snapshot of the properties of a visual display. */
typedef ::CRYWNLIB_DISPLAY DISPLAY;

/* -------------------------------------------------------------------------------------------------
 * C++ API :: DISPLAY OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Capture all available displays as a contiguous collection. */
inline RESULT displays_get(const DISPLAY** displays, NUINT* count) {
    return ::crywn_displays_get(displays, count);
}

/** Release a live collection captured by displays_get. */
inline RESULT displays_free(const DISPLAY* displays) {
    return ::crywn_displays_free(displays);
}

/** Capture the primary display. */
inline RESULT display_get_primary(const DISPLAY** display) {
    return ::crywn_display_get_primary(display);
}

/** Release a live snapshot captured by display_get_primary. */
inline RESULT display_free(const DISPLAY* display) {
    return ::crywn_display_free(display);
}

#endif

} /* namespace window */
} /* namespace catalyst */
#endif /* CRYWNLIB_HPP */
