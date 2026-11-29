#ifndef CRYDPLIB_H
#define CRYDPLIB_H
#include "catalyst.h"
#include "catmmlib.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Export API */
#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(CRYDPLIB_EXPORTS)
        #define CRYDPLIB_API __declspec(dllexport)
    #elif defined(CRYDPLIB_USE_DLL)
        #define CRYDPLIB_API __declspec(dllimport)
    #else
        #define CRYDPLIB_API
    #endif
#else
    #define CRYDPLIB_API
#endif

/** Ensure required platform support for CRYDPLIB. */
#if !CATALYST_SUPPORTS_32BIT
    #error "CRYDPLIB requires 32-bit support."
#endif
#if !CATALYST_SUPPORTS_DOUBLE
    #error "CRYDPLIB requires double precision support."
#endif

/* -------------------------------------------------------------------------------------------------
 * C API :: DISPLAY DEFINITIONS
 * ------------------------------------------------------------------------------------------------- */

/** The cardinal orientation of a display. */
typedef CATALYST_BYTE CRYDPLIB_DISPLAY_ORIENTATION;

#define CRYDPLIB_DISPLAY_ORIENTATION_UNKNOWN           0x00
#define CRYDPLIB_DISPLAY_ORIENTATION_LANDSCAPE         0x01
#define CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT          0x02
#define CRYDPLIB_DISPLAY_ORIENTATION_LANDSCAPE_FLIPPED 0x03
#define CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT_FLIPPED  0x04

/** A snapshot of the properties of a visual display. */
typedef struct CRYDPLIB_DISPLAY {
    CATALYST_UTF8 descriptor;
    CATALYST_UTF8 manufacturer;
    CATALYST_DOUBLE refresh_rate;
    CATALYST_DOUBLE x;
    CATALYST_DOUBLE y;
    CATALYST_UINT width;
    CATALYST_UINT height;
    CATALYST_DOUBLE rotation;
    CRYDPLIB_DISPLAY_ORIENTATION orientation;
    CATALYST_DOUBLE ppi;
    CATALYST_DOUBLE scaling_factor;
} CRYDPLIB_DISPLAY;

/* -------------------------------------------------------------------------------------------------
 * C API :: DISPLAY OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/* CRYDPLIB owns captured snapshots and their strings. Callers borrow
 * read-only storage until the corresponding free operation succeeds.
 * Keep snapshots live through use and serialize release against all access.
 * Release only the original pointer returned by the matching get operation;
 * do not release individual elements of a captured display collection.
 * A partial warning publishes a valid snapshot: unavailable numeric properties
 * are zero, unavailable orientation is UNKNOWN, and unavailable names are
 * empty (descriptor) or null (manufacturer). If no primary is designated,
 * all-display capture uses the native desktop origin and reports a partial warning.
 * Native Wayland capture is not implemented. Darwin capture requires the main thread. X11 callers must serialize Xlib
 * use unless Xlib threading was initialized before any Xlib operation.
 */

/** Capture all displays into distinct writable outputs; empty or failed capture outputs null and zero count. */
CRYDPLIB_API CATALYST_RESULT crydp_displays_get(const CRYDPLIB_DISPLAY** displays, CATALYST_NUINT* count);

/** Release a captured collection; null requires no release. On failure retain the pointer for cleanup retry only. */
CRYDPLIB_API CATALYST_RESULT crydp_displays_free(const CRYDPLIB_DISPLAY* displays);

/** Capture the primary display into a writable output; absence or failure outputs null. */
CRYDPLIB_API CATALYST_RESULT crydp_display_get_primary(const CRYDPLIB_DISPLAY** display);

/** Release a captured primary snapshot; null requires no release. On failure retain the pointer for cleanup retry only. */
CRYDPLIB_API CATALYST_RESULT crydp_display_free(const CRYDPLIB_DISPLAY* display);

/* -------------------------------------------------------------------------------------------------
 * C API :: NATIVE EDID OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Retrieve native EDID bytes into caller storage, or query required size with null output and zero capacity. */
CRYDPLIB_API CATALYST_RESULT crydp_display_get_edid(CATMMLIB_POINTER display, CATALYST_NUINT display_size, CATMMLIB_POINTERW output, CATALYST_NUINT capacity, CATALYST_NUINT* required);

/* -------------------------------------------------------------------------------------------------
 * C API :: EDID OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Extract the first decodable name from 128 readable EDID bytes into 14 nonoverlapping ASCII units including termination; empty if absent. */
CRYDPLIB_API void crydp_edid_get_descriptor(CATMMLIB_POINTER edid, CATALYST_ASCIIW output);

/** Extract the three EISA letters from 128 readable EDID bytes into 4 nonoverlapping ASCII units including termination; empty if absent. */
CRYDPLIB_API void crydp_edid_get_manufacturer(CATMMLIB_POINTER edid, CATALYST_ASCIIW output);

#ifdef __cplusplus
} /* extern "C" */
#endif
#endif /* CRYDPLIB_H */
