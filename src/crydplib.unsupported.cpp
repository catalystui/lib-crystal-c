#include "crydplib.internal.hpp"

using namespace catalyst;

RESULT crydp_capture_native(CATRLLIB_ARRAY*, CATALYST_BOOL) {
    return RESULT(STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x13, 0x01, 0);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: NATIVE EDID OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

CATALYST_RESULT crydp_display_get_edid(CATMMLIB_POINTER, CATALYST_NUINT, CATMMLIB_POINTERW, CATALYST_NUINT, CATALYST_NUINT* required) {
    *required = 0;
    return RESULT(STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x05, 0x70, 0);
}
