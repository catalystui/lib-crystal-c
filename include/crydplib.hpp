#ifndef CRYDPLIB_HPP
#define CRYDPLIB_HPP
#include "catmmlib.hpp"
#include "crydplib.h"

namespace catalyst {
namespace display {

/* See crydplib.h for shared contracts. */

/* -------------------------------------------------------------------------------------------------
 * C++ API :: DISPLAY DEFINITIONS
 * ------------------------------------------------------------------------------------------------- */

/** The cardinal orientation of a display. */
typedef ::CRYDPLIB_DISPLAY_ORIENTATION DISPLAY_ORIENTATION;

static const DISPLAY_ORIENTATION DISPLAY_ORIENTATION_UNKNOWN = CRYDPLIB_DISPLAY_ORIENTATION_UNKNOWN;
static const DISPLAY_ORIENTATION DISPLAY_ORIENTATION_LANDSCAPE = CRYDPLIB_DISPLAY_ORIENTATION_LANDSCAPE;
static const DISPLAY_ORIENTATION DISPLAY_ORIENTATION_PORTRAIT = CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT;
static const DISPLAY_ORIENTATION DISPLAY_ORIENTATION_LANDSCAPE_FLIPPED = CRYDPLIB_DISPLAY_ORIENTATION_LANDSCAPE_FLIPPED;
static const DISPLAY_ORIENTATION DISPLAY_ORIENTATION_PORTRAIT_FLIPPED = CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT_FLIPPED;

#if CATALYST_SUPPORTS_32BIT && CATALYST_SUPPORTS_DOUBLE

/** A snapshot of the properties of a visual display. */
typedef ::CRYDPLIB_DISPLAY DISPLAY;

/* -------------------------------------------------------------------------------------------------
 * C++ API :: DISPLAY OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Capture all available displays as a contiguous collection. */
inline RESULT displays_get(const DISPLAY** displays, NUINT* count) {
    return ::crydp_displays_get(displays, count);
}

/** Release a live collection captured by displays_get. */
inline RESULT displays_free(const DISPLAY* displays) {
    return ::crydp_displays_free(displays);
}

/** Capture the primary display. */
inline RESULT display_get_primary(const DISPLAY** display) {
    return ::crydp_display_get_primary(display);
}

/** Release a live snapshot captured by display_get_primary. */
inline RESULT display_free(const DISPLAY* display) {
    return ::crydp_display_free(display);
}

#endif

/* -------------------------------------------------------------------------------------------------
 * C++ API :: EDID OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

inline RESULT display_get_edid(POINTER display, NUINT display_size, POINTERW output, NUINT capacity, NUINT* required) {
    return ::crydp_display_get_edid(display, display_size, output, capacity, required);
}

inline void edid_get_descriptor(POINTER edid, ASCIIW output) {
    ::crydp_edid_get_descriptor(edid, output);
}

inline void edid_get_manufacturer(POINTER edid, ASCIIW output) {
    ::crydp_edid_get_manufacturer(edid, output);
}

} /* namespace display */
} /* namespace catalyst */
#endif /* CRYDPLIB_HPP */
