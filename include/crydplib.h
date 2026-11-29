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

#if CATALYST_SUPPORTS_32BIT && CATALYST_SUPPORTS_DOUBLE

/** A snapshot of the properties of a visual display. */
typedef struct CRYDPLIB_DISPLAY {
    CATALYST_UTF8 descriptor;           /* Terminated UTF-8 display descriptor. */
    CATALYST_UTF8 manufacturer;         /* Terminated UTF-8 manufacturer, or 0 if unavailable. */
    CATALYST_DOUBLE refresh_rate;      /* Refresh rate in hertz. */
    CATALYST_DOUBLE x;                 /* Horizontal position relative to the primary display, in desktop coordinate units. */
    CATALYST_DOUBLE y;                 /* Vertical position relative to the primary display, in desktop coordinate units. */
    CATALYST_UINT width;               /* Current display mode width in pixels. */
    CATALYST_UINT height;              /* Current display mode height in pixels. */
    CATALYST_DOUBLE rotation;          /* Clockwise rotation in degrees. */
    CRYDPLIB_DISPLAY_ORIENTATION orientation;
    CATALYST_DOUBLE ppi;               /* Estimated physical pixels per inch. */
    CATALYST_DOUBLE scaling_factor;    /* System scaling ratio; 1.0 represents 100%. */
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

/** Capture all available displays as a contiguous collection.
 * Outputs are writable and distinct. An empty collection or failed capture
 * sets displays and count to zero.
 */
CRYDPLIB_API CATALYST_RESULT crydp_displays_get(
    const CRYDPLIB_DISPLAY** displays,
    CATALYST_NUINT* count
);

/** Release a live collection captured by crydp_displays_get.
 * A null pointer from an empty capture needs no release. On cleanup failure,
 * retain the pointer for retry; do not access its contents.
 */
CRYDPLIB_API CATALYST_RESULT crydp_displays_free(
    const CRYDPLIB_DISPLAY* displays
);

/** Capture the primary display into a writable output pointer.
 * Absence of a primary display or failed capture sets display to zero.
 */
CRYDPLIB_API CATALYST_RESULT crydp_display_get_primary(
    const CRYDPLIB_DISPLAY** display
);

/** Release a live snapshot captured by crydp_display_get_primary.
 * A null pointer from an absent primary needs no release. On cleanup failure,
 * retain the pointer for retry; do not access its contents.
 */
CRYDPLIB_API CATALYST_RESULT crydp_display_free(
    const CRYDPLIB_DISPLAY* display
);

#endif

/* -------------------------------------------------------------------------------------------------
 * C API :: NATIVE EDID OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Retrieve the native EDID associated with a display.
 * Display points to the native representation for the current platform:
 * Windows HMONITOR value, Darwin CGDirectDisplayID value, Linux DRM connector
 * path (terminated UTF-8, extent includes the terminator). Display_size is
 * its readable byte extent. Neither the reference nor output is owned by CRYDPLIB.
 * Pass output = 0 and capacity = 0 to query the required byte count.
 * Otherwise output is writable for capacity bytes; required is writable and
 * does not overlap either buffer. Display and output do not overlap.
 * Insufficient capacity leaves output unchanged and reports required bytes.
 * Other failures leave output unchanged and set required to zero.
 * Return native EDID bytes only; do not synthesize or interpret them.
 */
CRYDPLIB_API CATALYST_RESULT crydp_display_get_edid(
    CATMMLIB_POINTER display,
    CATALYST_NUINT display_size,
    CATMMLIB_POINTERW output,
    CATALYST_NUINT capacity,
    CATALYST_NUINT* required
);

/* -------------------------------------------------------------------------------------------------
 * C API :: EDID OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Retrieve the display descriptor from a readable EDID base block.
 * Edid provides at least 128 readable bytes; output provides 14 writable
 * ASCII code units, including termination, and does not overlap edid.
 * Produces an empty string when no decodable descriptor is present.
 * Extracts the first decodable name; does not validate the entire EDID.
 */
CRYDPLIB_API void crydp_edid_get_descriptor(
    CATMMLIB_POINTER edid,
    CATALYST_ASCIIW output
);

/** Retrieve the manufacturer identifier from a readable EDID base block.
 * Edid provides at least 128 readable bytes; output provides 4 writable
 * ASCII code units, including termination, and does not overlap edid.
 * Produces an empty string when no decodable identifier is present.
 * Extracts the three EISA letters; does not validate the entire EDID.
 */
CRYDPLIB_API void crydp_edid_get_manufacturer(
    CATMMLIB_POINTER edid,
    CATALYST_ASCIIW output
);

#ifdef __cplusplus
} /* extern "C" */
#endif
#endif /* CRYDPLIB_H */
