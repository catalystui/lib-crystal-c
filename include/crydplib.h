#ifndef CRYDPLIB_H
#define CRYDPLIB_H
#include "catalyst.h"
#include "catmmlib.h"
#include "catrllib.h"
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

/** Capture all displays into unused Array storage; empty or failed capture leaves an initialized empty Array. */
CRYDPLIB_API CATALYST_RESULT crydp_displays_get(CATRLLIB_ARRAY* displays);

/** Release a captured Array and its strings; do not mutate its records or metadata, and retain it on failure for cleanup retry only. */
CRYDPLIB_API CATALYST_RESULT crydp_displays_free(CATRLLIB_ARRAY* displays);

/** Capture the primary display into a writable output; absence or failure outputs null. */
CRYDPLIB_API CATALYST_RESULT crydp_display_get_primary(const CRYDPLIB_DISPLAY** display);

/** Release a captured primary snapshot; null requires no release and failure retains the pointer for cleanup retry only. */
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
