#ifndef CRYWNLIB_H
#define CRYWNLIB_H
#include "catalyst.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Export API */
#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(CRYWNLIB_EXPORTS)
        #define CRYWNLIB_API __declspec(dllexport)
    #elif defined(CRYWNLIB_USE_DLL)
        #define CRYWNLIB_API __declspec(dllimport)
    #else
        #define CRYWNLIB_API
    #endif
#else
    #define CRYWNLIB_API
#endif

/* -------------------------------------------------------------------------------------------------
 * C API :: DISPLAY DEFINITIONS
 * ------------------------------------------------------------------------------------------------- */

/** The cardinal orientation of a display. */
typedef CATALYST_BYTE CRYWNLIB_DISPLAY_ORIENTATION;

#define CRYWNLIB_DISPLAY_ORIENTATION_UNKNOWN           0x00
#define CRYWNLIB_DISPLAY_ORIENTATION_LANDSCAPE         0x01
#define CRYWNLIB_DISPLAY_ORIENTATION_PORTRAIT          0x02
#define CRYWNLIB_DISPLAY_ORIENTATION_LANDSCAPE_FLIPPED 0x03
#define CRYWNLIB_DISPLAY_ORIENTATION_PORTRAIT_FLIPPED  0x04

#if CATALYST_SUPPORTS_32BIT && CATALYST_SUPPORTS_DOUBLE

/** A snapshot of the properties of a visual display. */
typedef struct CRYWNLIB_DISPLAY {
    CATALYST_UTF8 descriptor;           /* Terminated UTF-8 display descriptor. */
    CATALYST_UTF8 manufacturer;         /* Terminated UTF-8 manufacturer, or 0 if unavailable. */
    CATALYST_DOUBLE refresh_rate;      /* Refresh rate in hertz. */
    CATALYST_DOUBLE x;                 /* Horizontal position relative to the primary display, in pixels. */
    CATALYST_DOUBLE y;                 /* Vertical position relative to the primary display, in pixels. */
    CATALYST_UINT width;               /* Physical width in pixels. */
    CATALYST_UINT height;              /* Physical height in pixels. */
    CATALYST_DOUBLE rotation;          /* Clockwise rotation in degrees. */
    CRYWNLIB_DISPLAY_ORIENTATION orientation;
    CATALYST_DOUBLE ppi;               /* Physical pixels per inch. */
    CATALYST_DOUBLE scaling_factor;    /* System scaling ratio; 1.0 represents 100%. */
} CRYWNLIB_DISPLAY;

/* -------------------------------------------------------------------------------------------------
 * C API :: DISPLAY OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/* CRYWNLIB owns captured snapshots and their strings. Callers borrow
 * read-only storage until the corresponding free operation succeeds.
 * Keep snapshots live through use and serialize release against all access.
 * Release only the original pointer returned by the matching get operation;
 * do not release individual elements of a captured display collection.
 */

/** Capture all available displays as a contiguous collection.
 * Outputs are writable and distinct. An empty collection or failed capture
 * sets displays and count to zero.
 */
CRYWNLIB_API CATALYST_RESULT crywn_displays_get(
    const CRYWNLIB_DISPLAY** displays,
    CATALYST_NUINT* count
);

/** Release a live collection captured by crywn_displays_get.
 * On cleanup failure, retain the pointer for retry; do not access its contents.
 */
CRYWNLIB_API CATALYST_RESULT crywn_displays_free(
    const CRYWNLIB_DISPLAY* displays
);

/** Capture the primary display into a writable output pointer.
 * Absence of a primary display or failed capture sets display to zero.
 */
CRYWNLIB_API CATALYST_RESULT crywn_display_get_primary(
    const CRYWNLIB_DISPLAY** display
);

/** Release a live snapshot captured by crywn_display_get_primary.
 * On cleanup failure, retain the pointer for retry; do not access its contents.
 */
CRYWNLIB_API CATALYST_RESULT crywn_display_free(
    const CRYWNLIB_DISPLAY* display
);

#endif

#ifdef __cplusplus
} /* extern "C" */
#endif
#endif /* CRYWNLIB_H */
