#include "crydplib.internal.hpp"

#if CATALYST_SUPPORTS_32BIT && CATALYST_SUPPORTS_DOUBLE
catalyst::RESULT crydp_capture_native(CRYDP_CAPTURE*, CATALYST_BOOL) {
    return catalyst::RESULT(catalyst::STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x13, 0x01, 0);
}
#endif
