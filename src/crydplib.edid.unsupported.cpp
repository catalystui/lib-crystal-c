#include "crydplib.h"
#include "catalyst.hpp"

CATALYST_RESULT crydp_display_get_edid(CATMMLIB_POINTER, CATALYST_NUINT,
    CATMMLIB_POINTERW, CATALYST_NUINT, CATALYST_NUINT* required) {
    *required = 0;
    return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x05, 0x70, 0);
}
