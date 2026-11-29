#include "crydplib.internal.hpp"

#if CATALYST_SUPPORTS_32BIT && CATALYST_SUPPORTS_DOUBLE
catalyst::RESULT crydp_capture_native(CRYDP_CAPTURE*, CATALYST_BOOL) {
    return catalyst::RESULT(catalyst::STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x13, 0x01, 0);
}
#endif

/* -------------------------------------------------------------------------------------------------
 * C API :: NATIVE EDID OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

CATALYST_RESULT crydp_display_get_edid(CATMMLIB_POINTER, CATALYST_NUINT,
    CATMMLIB_POINTERW, CATALYST_NUINT, CATALYST_NUINT* required) {
    *required = 0;
    return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x05, 0x70, 0);
}
