#include "crydplib.internal.hpp"

#if CATALYST_SUPPORTS_32BIT && CATALYST_SUPPORTS_DOUBLE

using namespace catalyst;

struct CRYDP_NAMES {
    NUINT descriptor;
    NUINT manufacturer;
};

/* Private contexts: allocation 0x10, append 0x11, EDID 0x12,
 * native capture 0x13. Public contexts 0x01 through 0x04. */

RESULT crydp_capture_init(CRYDP_CAPTURE* capture, NUINT capacity) {
    if (!capacity) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x10, 0x01, 0);
    const NUINT stride = (NUINT) (sizeof(CRYDPLIB_DISPLAY) + sizeof(CRYDP_NAMES));
    if (capacity > CATALYST_NUINT_MAX / stride)
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x10, 0x02, 0);
    RESULT result = catmm_alloc(&capture->memory, capacity * stride);
    if (!CATALYST_STATUS_CODE_IS_SUCCESS(result.status))
        return RESULT(result.status, 0x10, 0x03, result.detail);
    capture->capacity = capacity;
    capture->used = capacity * stride;
    return RESULT(STATUS_CODE_SUCCESS, 0x10, 0x04, 0);
}

/* Descriptor_size excludes termination; manufacturer is null or three ASCII letters.
 * The input record and text are independent of the growing allocation. */
RESULT crydp_capture_append(CRYDP_CAPTURE* capture, const CRYDPLIB_DISPLAY* display,
    UTF8 descriptor, NUINT descriptor_size, UTF8 manufacturer) {
    if (capture->count == capture->capacity)
        return RESULT(STATUS_CODE_ERROR_INTERRUPTED, 0x11, 0x01, 0);
    NUINT extra = manufacturer ? (NUINT) 5 : (NUINT) 1;
    if (descriptor_size > CATALYST_NUINT_MAX - extra ||
        capture->used > CATALYST_NUINT_MAX - descriptor_size - extra)
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x11, 0x02, 0);
    NUINT end = capture->used + descriptor_size + extra;
    RESULT result = catmm_realloc(&capture->memory, end);
    if (!CATALYST_STATUS_CODE_IS_SUCCESS(result.status))
        return RESULT(result.status, 0x11, 0x03, result.detail);

    BYTE* bytes = (BYTE*) capture->memory;
    CRYDP_NAMES names;
    names.descriptor = capture->used;
    names.manufacturer = manufacturer ? capture->used + descriptor_size + 1 : 0;
    if (descriptor_size) catmm_copy(bytes + names.descriptor, descriptor, descriptor_size);
    bytes[names.descriptor + descriptor_size] = 0;
    if (manufacturer) catmm_copy(bytes + names.manufacturer, manufacturer, 4);
    catmm_copy(bytes + capture->capacity * sizeof(CRYDPLIB_DISPLAY) +
        capture->count * sizeof(CRYDP_NAMES), &names, sizeof(names));
    catmm_copy(bytes + capture->count * sizeof(CRYDPLIB_DISPLAY), display, sizeof(*display));
    ++capture->count;
    capture->used = end;
    return RESULT(STATUS_CODE_SUCCESS, 0x11, 0x04, 0);
}

static void crydp_capture_finish(CRYDP_CAPTURE* capture) {
    BYTE* bytes = (BYTE*) capture->memory;
    CRYDPLIB_DISPLAY* displays = (CRYDPLIB_DISPLAY*) bytes;
    for (NUINT i = 0; i < capture->count; ++i) {
        CRYDP_NAMES names;
        catmm_copy(&names, bytes + capture->capacity * sizeof(CRYDPLIB_DISPLAY) +
            i * sizeof(CRYDP_NAMES), sizeof(names));
        displays[i].descriptor = bytes + names.descriptor;
        displays[i].manufacturer = names.manufacturer ? bytes + names.manufacturer : 0;
    }
}

CRYDPLIB_DISPLAY_ORIENTATION crydp_orientation(DOUBLE rotation) {
    if (!(rotation >= -360.0 && rotation <= 360.0))
        return CRYDPLIB_DISPLAY_ORIENTATION_UNKNOWN;
    if (rotation < 0.0) rotation += 360.0;
    if (rotation < 45.0 || rotation >= 315.0) return CRYDPLIB_DISPLAY_ORIENTATION_LANDSCAPE;
    if (rotation < 135.0) return CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT;
    if (rotation < 225.0) return CRYDPLIB_DISPLAY_ORIENTATION_LANDSCAPE_FLIPPED;
    return CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT_FLIPPED;
}

RESULT crydp_edid_names(POINTER native, NUINT native_size, ASCIIW descriptor, ASCIIW manufacturer) {
    descriptor[0] = 0;
    manufacturer[0] = 0;
    NUINT required = 0;
    RESULT result = crydp_display_get_edid(native, native_size, 0, 0, &required);
    if (!CATALYST_STATUS_CODE_IS_SUCCESS(result.status)) {
        if (CATALYST_STATUS_CODE_IS_FATAL(result.status) ||
            result.status == STATUS_CODE_ERROR_ALLOCATION_FAILED)
            return RESULT(result.status, 0x12, 0x01, result.detail);
        return RESULT(STATUS_CODE_WARNING_PARTIAL, 0x12, 0x02, 0);
    }
    if (required < 128) return RESULT(STATUS_CODE_WARNING_PARTIAL, 0x12, 0x03, 0);
    POINTERW bytes = 0;
    result = catmm_alloc(&bytes, required);
    if (!CATALYST_STATUS_CODE_IS_SUCCESS(result.status))
        return RESULT(result.status, 0x12, 0x04, result.detail);
    NUINT actual = 0;
    result = crydp_display_get_edid(native, native_size, bytes, required, &actual);
    if (CATALYST_STATUS_CODE_IS_SUCCESS(result.status) && actual >= 128 && actual <= required) {
        crydp_edid_get_descriptor(bytes, descriptor);
        crydp_edid_get_manufacturer(bytes, manufacturer);
    }
    RESULT released = catmm_free(bytes);
    if (!CATALYST_STATUS_CODE_IS_SUCCESS(released.status))
        return RESULT(STATUS_CODE_FATAL, 0x12, 0x05, 0);
    if (CATALYST_STATUS_CODE_IS_FATAL(result.status) || result.status == STATUS_CODE_ERROR_ALLOCATION_FAILED)
        return RESULT(result.status, 0x12, 0x06, result.detail);
    if (!descriptor[0] || !manufacturer[0]) return RESULT(STATUS_CODE_WARNING_PARTIAL, 0x12, 0x07, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x12, 0x08, 0);
}

/* The native capture publishes nothing on error. An unsuccessful cleanup
 * cannot transfer a partially constructed snapshot to the caller. */
static RESULT crydp_get(const CRYDPLIB_DISPLAY** displays, NUINT* count, BOOL primary, CONTEXT_CODE context) {
    *displays = 0;
    *count = 0;
    CRYDP_CAPTURE capture = { 0, 0, 0, 0 };
    RESULT result = crydp_capture_native(&capture, primary);
    if (CATALYST_STATUS_CODE_IS_ERROR(result.status) || CATALYST_STATUS_CODE_IS_FATAL(result.status) ||
        !capture.count) {
        if (capture.memory) {
            RESULT released = catmm_free(capture.memory);
            if (!CATALYST_STATUS_CODE_IS_SUCCESS(released.status))
                return RESULT(STATUS_CODE_FATAL, context, 0x01, 0);
        }
        if (CATALYST_STATUS_CODE_IS_ERROR(result.status) || CATALYST_STATUS_CODE_IS_FATAL(result.status))
            return RESULT(result.status, context, 0x02, result.detail);
        return RESULT(STATUS_CODE_SUCCESS_NOOP, context, 0x03, 0);
    }
    crydp_capture_finish(&capture);
    *displays = (const CRYDPLIB_DISPLAY*) capture.memory;
    *count = capture.count;
    return RESULT(result.status, context, 0x04, result.detail);
}

CATALYST_RESULT crydp_displays_get(const CRYDPLIB_DISPLAY** displays, NUINT* count) {
    return crydp_get(displays, count, FALSE, 0x01);
}

CATALYST_RESULT crydp_display_get_primary(const CRYDPLIB_DISPLAY** display) {
    NUINT count = 0;
    return crydp_get(display, &count, TRUE, 0x03);
}

CATALYST_RESULT crydp_displays_free(const CRYDPLIB_DISPLAY* displays) {
    RESULT result = catmm_free((POINTERW) displays);
    return RESULT(result.status, 0x02, 0x01, result.detail);
}

CATALYST_RESULT crydp_display_free(const CRYDPLIB_DISPLAY* display) {
    RESULT result = catmm_free((POINTERW) display);
    return RESULT(result.status, 0x04, 0x01, result.detail);
}

#endif
