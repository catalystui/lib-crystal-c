#ifndef CRYDPLIB_INTERNAL_HPP
#define CRYDPLIB_INTERNAL_HPP
#include "crydplib.h"
#include "catalyst.hpp"
#include "catmmlib.hpp"

#if CATALYST_SUPPORTS_32BIT && CATALYST_SUPPORTS_DOUBLE

/* One allocation contains the contiguous public records, private string offsets
 * and terminated strings. Offsets remain valid while the allocation grows. */
struct CRYDP_CAPTURE {
    CATMMLIB_POINTERW memory;
    CATALYST_NUINT capacity;
    CATALYST_NUINT count;
    CATALYST_NUINT used;
};

catalyst::RESULT crydp_capture_init(CRYDP_CAPTURE* capture, CATALYST_NUINT capacity);
catalyst::RESULT crydp_capture_append(CRYDP_CAPTURE* capture, const CRYDPLIB_DISPLAY* display,
    CATALYST_UTF8 descriptor, CATALYST_NUINT descriptor_size, CATALYST_UTF8 manufacturer);
catalyst::RESULT crydp_capture_native(CRYDP_CAPTURE* capture, CATALYST_BOOL primary);
CRYDPLIB_DISPLAY_ORIENTATION crydp_orientation(CATALYST_DOUBLE rotation);

/* Retrieve optional hardware names for an exact native display reference.
 * Outputs hold 14 and 4 ASCII units respectively, including termination. */
catalyst::RESULT crydp_edid_names(CATMMLIB_POINTER native, CATALYST_NUINT native_size,
    CATALYST_ASCIIW descriptor, CATALYST_ASCIIW manufacturer);

/* Copy native EDID bytes into caller storage, or report the required extent. */
CATALYST_RESULT crydp_copy_edid(CATMMLIB_POINTER bytes, CATALYST_NUINT length, CATMMLIB_POINTERW output, CATALYST_NUINT capacity, CATALYST_NUINT* required);

#endif
#endif
