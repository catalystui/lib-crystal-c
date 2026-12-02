#include "crydplib.internal.hpp"

using namespace catalyst;

/* Private contexts: release 0x10, append 0x11, EDID names 0x12, native capture 0x13, shared capture 0x14, EDID copy 0x15, platform display helpers 0x16–0x18. Public contexts 0x01 through 0x05. */

/* Descriptor_size excludes termination; manufacturer is null or three ASCII letters.
 * The record and its strings are independent of the Array storage. */
RESULT crydp_capture_append(CATRLLIB_ARRAY* capture, const CRYDPLIB_DISPLAY* display, UTF8 descriptor, NUINT descriptor_size, UTF8 manufacturer) {
    if (capture->length == capture->capacity) {
        return RESULT(STATUS_CODE_ERROR_INTERRUPTED, 0x11, 0x01, 0);
    }
    NUINT extra = manufacturer ? (NUINT) 5 : (NUINT) 1;
    if (descriptor_size > CATALYST_NUINT_MAX - extra) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x11, 0x02, 0);
    }
    POINTERW memory = 0;
    RESULT result = catmm_alloc(&memory, descriptor_size + extra);
    if (!status_code_is_success(result.status)) {
        return RESULT(result.status, 0x11, 0x03, result.detail);
    }
    BYTE* bytes = (BYTE*) memory;
    if (descriptor_size) {
        catmm_copy(bytes, descriptor, descriptor_size);
    }
    bytes[descriptor_size] = 0;
    CRYDPLIB_DISPLAY record = *display;
    record.descriptor = bytes;
    record.manufacturer = 0;
    if (manufacturer) {
        catmm_copy(bytes + descriptor_size + 1, manufacturer, 4);
        record.manufacturer = bytes + descriptor_size + 1;
    }
    catrl_array_add(capture, &record);
    return RESULT(STATUS_CODE_SUCCESS, 0x11, 0x04, 0);
}

/* Release strings before the Array. Clear released pointers so a failed
 * release can be retried without freeing a string twice. */
static RESULT crydp_release(CATRLLIB_ARRAY* displays) {
    if (!displays || !displays->data) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x10, 0x01, 0);
    }
    for (NUINT i = 0; i < displays->length; ++i) {
        CRYDPLIB_DISPLAY* display = (CRYDPLIB_DISPLAY*) catrl_array_get(displays, i);
        if (display->descriptor) {
            RESULT result = catmm_free((POINTERW) display->descriptor);
            if (!status_code_is_success(result.status)) {
                return RESULT(result.status, 0x10, 0x02, result.detail);
            }
            display->descriptor = 0;
            display->manufacturer = 0;
        }
    }
    RESULT result = catrl_array_free(displays);
    if (!status_code_is_success(result.status)) {
        return RESULT(result.status, 0x10, 0x03, result.detail);
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x10, 0x04, 0);
}

CRYDPLIB_DISPLAY_ORIENTATION crydp_orientation(DOUBLE rotation) {
    if (!(rotation >= -360.0 && rotation <= 360.0)) {
        return CRYDPLIB_DISPLAY_ORIENTATION_UNKNOWN;
    }
    if (rotation < 0.0) {
        rotation += 360.0;
    }
    if (rotation < 45.0 || rotation >= 315.0) {
        return CRYDPLIB_DISPLAY_ORIENTATION_LANDSCAPE;
    }
    if (rotation < 135.0) {
        return CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT;
    }
    if (rotation < 225.0) {
        return CRYDPLIB_DISPLAY_ORIENTATION_LANDSCAPE_FLIPPED;
    }
    return CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT_FLIPPED;
}

RESULT crydp_edid_names(POINTER native, NUINT native_size, ASCIIW descriptor, ASCIIW manufacturer) {
    descriptor[0] = 0;
    manufacturer[0] = 0;
    NUINT required = 0;
    RESULT result = crydp_display_get_edid(native, native_size, 0, 0, &required);
    if (!status_code_is_success(result.status)) {
        if (status_code_is_fatal(result.status) || result.status == STATUS_CODE_ERROR_ALLOCATION_FAILED) {
            return RESULT(result.status, 0x12, 0x01, result.detail);
        }
        return RESULT(STATUS_CODE_WARNING_PARTIAL, 0x12, 0x02, 0);
    }
    if (required < 128) {
        return RESULT(STATUS_CODE_WARNING_PARTIAL, 0x12, 0x03, 0);
    }
    POINTERW bytes = 0;
    result = catmm_alloc(&bytes, required);
    if (!status_code_is_success(result.status)) {
        return RESULT(result.status, 0x12, 0x04, result.detail);
    }
    NUINT actual = 0;
    result = crydp_display_get_edid(native, native_size, bytes, required, &actual);
    if (status_code_is_success(result.status) && actual >= 128 && actual <= required) {
        crydp_edid_get_descriptor(bytes, descriptor);
        crydp_edid_get_manufacturer(bytes, manufacturer);
    }
    RESULT released = catmm_free(bytes);
    if (!status_code_is_success(released.status)) {
        return RESULT(status_code_is_fatal(result.status) ? result.status : STATUS_CODE_FATAL, 0x12, 0x05, released.status);
    }
    if (status_code_is_fatal(result.status) || result.status == STATUS_CODE_ERROR_ALLOCATION_FAILED) {
        return RESULT(result.status, 0x12, 0x06, result.detail);
    }
    if (!descriptor[0] || !manufacturer[0]) {
        return RESULT(STATUS_CODE_WARNING_PARTIAL, 0x12, 0x07, 0);
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x12, 0x08, 0);
}

/* The native capture publishes nothing on error. An unsuccessful cleanup
 * cannot transfer a partially constructed snapshot to the caller. */
static RESULT crydp_get(CATRLLIB_ARRAY* displays, BOOL primary) {
    catrl_array_init(displays, sizeof(CRYDPLIB_DISPLAY));
    CATRLLIB_ARRAY capture;
    catrl_array_init(&capture, sizeof(CRYDPLIB_DISPLAY));
    RESULT result = crydp_capture_native(&capture, primary);
    if (status_code_is_error(result.status) || status_code_is_fatal(result.status) || !capture.length) {
        RESULT released = crydp_release(&capture);
        if (!status_code_is_success(released.status)) {
            return RESULT(status_code_is_fatal(result.status) ? result.status : STATUS_CODE_FATAL, 0x14, 0x01, released.status);
        }
        if (status_code_is_error(result.status) || status_code_is_fatal(result.status)) {
            return RESULT(result.status, 0x14, 0x02, result.detail);
        }
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x14, 0x03, 0);
    }
    *displays = capture;
    return RESULT(result.status, 0x14, 0x04, result.detail);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: DISPLAY OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

CATALYST_RESULT crydp_displays_get(CATRLLIB_ARRAY* displays) {
    RESULT result = crydp_get(displays, FALSE);
    if (result.operation == 0x01) {
        return RESULT(result.status, 0x01, 0x01, result.detail);
    }
    if (result.operation == 0x02) {
        return RESULT(result.status, 0x01, 0x02, result.detail);
    }
    if (result.operation == 0x03) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x01, 0x03, 0);
    }
    return RESULT(result.status, 0x01, 0x04, result.detail);
}

CATALYST_RESULT crydp_display_get_primary(const CRYDPLIB_DISPLAY** display) {
    CATRLLIB_ARRAY capture;
    RESULT result = crydp_get(&capture, TRUE);
    *display = (const CRYDPLIB_DISPLAY*) capture.data;
    if (result.operation == 0x01) {
        return RESULT(result.status, 0x03, 0x01, result.detail);
    }
    if (result.operation == 0x02) {
        return RESULT(result.status, 0x03, 0x02, result.detail);
    }
    if (result.operation == 0x03) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x03, 0x03, 0);
    }
    return RESULT(result.status, 0x03, 0x04, result.detail);
}

CATALYST_RESULT crydp_displays_free(CATRLLIB_ARRAY* displays) {
    RESULT result = crydp_release(displays);
    if (result.operation == 0x01) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x02, 0x02, 0);
    }
    if (result.operation == 0x02) {
        return RESULT(result.status, 0x02, 0x03, result.detail);
    }
    if (result.operation == 0x03) {
        return RESULT(result.status, 0x02, 0x04, result.detail);
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x02, 0x01, 0);
}

CATALYST_RESULT crydp_display_free(const CRYDPLIB_DISPLAY* display) {
    if (!display) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x04, 0x02, 0);
    }
    CATRLLIB_ARRAY capture = { (POINTERW) display, sizeof(CRYDPLIB_DISPLAY), 1, 1 };
    RESULT result = crydp_release(&capture);
    if (result.operation == 0x02) {
        return RESULT(result.status, 0x04, 0x03, result.detail);
    }
    if (result.operation == 0x03) {
        return RESULT(result.status, 0x04, 0x04, result.detail);
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x01, 0);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: NATIVE EDID OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

CATALYST_RESULT crydp_copy_edid(CATMMLIB_POINTER bytes, CATALYST_NUINT length, CATMMLIB_POINTERW output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    if (!length) {
        return RESULT(STATUS_CODE_ERROR_NOT_FOUND, 0x15, 0x01, 0);
    }
    *required = length;
    if (!output) {
        return RESULT(STATUS_CODE_SUCCESS, 0x15, 0x02, 0);
    }
    if (capacity < length) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x15, 0x03, 0);
    }
    catmm_copy(output, bytes, length);
    return RESULT(STATUS_CODE_SUCCESS, 0x15, 0x04, 0);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: EDID OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

void crydp_edid_get_descriptor(CATMMLIB_POINTER edid, CATALYST_ASCIIW output) {
    const BYTE* bytes = (const BYTE*) edid;
    output[0] = 0;
    for (BYTE offset = 0x36; offset <= 0x6C; offset += 18) {
        const BYTE* block = bytes + offset;
        if (block[0] || block[1] || block[2]) {
            continue;
        }
        // Standard name tag, plus the alternate placement accepted by NetCoreOLD.
        if (!((block[3] == 0xFC && block[4] == 0) || (block[3] == 0 && block[4] == 0xFC))) {
            continue;
        }

        const BYTE* name = block + 5;
        BYTE end = 0;
        while (end < 13 && name[end] != 0x0A && name[end] != 0) {
            if (name[end] < 0x20 || name[end] > 0x7E) {
                break;
            }
            ++end;
        }
        if (end < 13 && name[end] != 0x0A && name[end] != 0) {
            continue;
        }
        BYTE begin = 0;
        while (begin < end && name[begin] == 0x20) {
            ++begin;
        }
        while (end > begin && name[end - 1] == 0x20) {
            --end;
        }
        if (begin == end) {
            continue;
        }

        BYTE length = (BYTE) (end - begin);
        catmm_copy(output, name + begin, length);
        output[length] = 0;
        return;
    }
}

void crydp_edid_get_manufacturer(CATMMLIB_POINTER edid, CATALYST_ASCIIW output) {
    const BYTE* bytes = (const BYTE*) edid;
    // Three five-bit letters span two bytes, without a wider scalar.
    BYTE first = (BYTE) ((bytes[8] >> 2) & 0x1F);
    BYTE second = (BYTE) (((bytes[8] & 0x03) << 3) | (bytes[9] >> 5));
    BYTE third = (BYTE) (bytes[9] & 0x1F);
    output[0] = 0;
    if (!first || first > 26 || !second || second > 26 || !third || third > 26) {
        return;
    }
    output[0] = (ASCII_CODE_UNIT) (0x40 + first);
    output[1] = (ASCII_CODE_UNIT) (0x40 + second);
    output[2] = (ASCII_CODE_UNIT) (0x40 + third);
    output[3] = 0;
}
