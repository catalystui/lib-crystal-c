#ifndef CRYDPLIB_HPP
#define CRYDPLIB_HPP
#include "catmmlib.hpp"
#include "catrllib.hpp"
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

/** A snapshot of the properties of a visual display. */
typedef ::CRYDPLIB_DISPLAY DISPLAY;

/* -------------------------------------------------------------------------------------------------
 * C++ API :: DISPLAY OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Capture all displays into unused Array storage; empty or failed capture leaves an initialized empty Array. */
inline RESULT displays_get(ARRAY* displays) {
    return ::crydp_displays_get(displays);
}

/** Release a captured Array and its strings; do not mutate its records or metadata, and retain it on failure for cleanup retry only. */
inline RESULT displays_free(ARRAY* displays) {
    return ::crydp_displays_free(displays);
}

/** Capture the primary display into a writable output; absence or failure outputs null. */
inline RESULT display_get_primary(const DISPLAY** display) {
    return ::crydp_display_get_primary(display);
}

/** Release a captured primary snapshot; null requires no release and failure retains the pointer for cleanup retry only. */
inline RESULT display_free(const DISPLAY* display) {
    return ::crydp_display_free(display);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: EDID OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Retrieve native EDID bytes into caller storage, or query required size with null output and zero capacity. */
inline RESULT display_get_edid(POINTER display, NUINT display_size, POINTERW output, NUINT capacity, NUINT* required) {
    return ::crydp_display_get_edid(display, display_size, output, capacity, required);
}

/** Extract the first decodable name from 128 readable EDID bytes into 14 nonoverlapping ASCII units including termination; empty if absent. */
inline void edid_get_descriptor(POINTER edid, ASCIIW output) {
    ::crydp_edid_get_descriptor(edid, output);
}

/** Extract the three EISA letters from 128 readable EDID bytes into 4 nonoverlapping ASCII units including termination; empty if absent. */
inline void edid_get_manufacturer(POINTER edid, ASCIIW output) {
    ::crydp_edid_get_manufacturer(edid, output);
}

} /* namespace display */
} /* namespace catalyst */
#endif /* CRYDPLIB_HPP */
