#ifndef CRYDPLIB_INTERNAL_HPP
#define CRYDPLIB_INTERNAL_HPP
#include "crydplib.h"
#include "catalyst.hpp"
#include "catmmlib.hpp"

/* The capture Array is initialized with CRYDPLIB_DISPLAY elements. */
catalyst::RESULT crydp_capture_append(CATRLLIB_ARRAY* capture, const CRYDPLIB_DISPLAY* display, CATALYST_UTF8 descriptor, CATALYST_NUINT descriptor_size, CATALYST_UTF8 manufacturer);
catalyst::RESULT crydp_capture_native(CATRLLIB_ARRAY* capture, CATALYST_BOOL primary);
CRYDPLIB_DISPLAY_ORIENTATION crydp_orientation(CATALYST_DOUBLE rotation);

/* Retrieve optional hardware names for an exact native display reference.
 * Outputs hold 14 and 4 ASCII units respectively, including termination. */
catalyst::RESULT crydp_edid_names(CATMMLIB_POINTER native, CATALYST_NUINT native_size, CATALYST_ASCIIW descriptor, CATALYST_ASCIIW manufacturer);

/* Copy native EDID bytes into caller storage, or report the required extent. */
CATALYST_RESULT crydp_copy_edid(CATMMLIB_POINTER bytes, CATALYST_NUINT length, CATMMLIB_POINTERW output, CATALYST_NUINT capacity, CATALYST_NUINT* required);

#endif /* CRYDPLIB_INTERNAL_HPP */
