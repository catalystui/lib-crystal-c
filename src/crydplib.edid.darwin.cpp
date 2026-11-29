#include "crydplib.edid.internal.hpp"
#include <CoreGraphics/CoreGraphics.h>
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <IOKit/graphics/IOGraphicsLib.h>

static CATALYST_BOOL crydp_number(CFDictionaryRef info, CFStringRef key, uint32_t* value) {
    CFTypeRef field = CFDictionaryGetValue(info, key);
    SInt64 n = 0;
    if (!field || CFGetTypeID(field) != CFNumberGetTypeID() ||
        !CFNumberGetValue((CFNumberRef) field, kCFNumberSInt64Type, &n) || n < 0 || n > CATALYST_UINT_MAX)
        return CATALYST_FALSE;
    *value = (uint32_t) n;
    return CATALYST_TRUE;
}

CATALYST_RESULT crydp_display_get_edid(CATMMLIB_POINTER display, CATALYST_NUINT display_size,
    CATMMLIB_POINTERW output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    *required = 0;
    CGDirectDisplayID id;
    if (display_size != sizeof(id)) return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 0x50, 0);
    catmm_copy(&id, display, sizeof(id));
    if (!id || !CGDisplayIsOnline(id)) return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_NOT_FOUND, 0x05, 0x51, 0);
    uint32_t vendor = CGDisplayVendorNumber(id), product = CGDisplayModelNumber(id), serial = CGDisplaySerialNumber(id);
    if (!vendor) return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_NOT_FOUND, 0x05, 0x52, 0);

    /* A model match alone must not select between indistinguishable displays. */
    uint32_t count = 0, actual = 0;
    if (CGGetOnlineDisplayList(0, 0, &count) != kCGErrorSuccess || !count)
        return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_IO_ERROR, 0x05, 0x53, 0);
    if (count > CATALYST_NUINT_MAX / sizeof(CGDirectDisplayID))
        return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x05, 0x54, 0);
    CATMMLIB_POINTERW memory = 0;
    catalyst::RESULT allocated = catmm_alloc(&memory, (CATALYST_NUINT) count * sizeof(CGDirectDisplayID));
    if (allocated.status != CATALYST_STATUS_CODE_SUCCESS)
        return catalyst::RESULT(allocated.status, 0x05, 0x55, allocated.detail);
    CGDirectDisplayID* ids = (CGDirectDisplayID*) memory;
    CATALYST_STATUS_CODE status = CATALYST_STATUS_CODE_SUCCESS;
    if (CGGetOnlineDisplayList(count, ids, &actual) != kCGErrorSuccess || actual > count)
        status = CATALYST_STATUS_CODE_ERROR_IO_ERROR;
    else {
        CATALYST_BOOL present = CATALYST_FALSE;
        for (uint32_t j = 0; j < actual; ++j) {
            if (ids[j] == id) present = CATALYST_TRUE;
            else if (CGDisplayVendorNumber(ids[j]) == vendor && CGDisplayModelNumber(ids[j]) == product &&
                (!serial || !CGDisplaySerialNumber(ids[j]) || CGDisplaySerialNumber(ids[j]) == serial)) {
                status = CATALYST_STATUS_CODE_ERROR_INVALID_STATE; break;
            }
        }
        if (status == CATALYST_STATUS_CODE_SUCCESS && !present) status = CATALYST_STATUS_CODE_ERROR_NOT_FOUND;
    }
    catalyst::RESULT released = catmm_free(memory);
    if (released.status != CATALYST_STATUS_CODE_SUCCESS)
        return catalyst::RESULT(released.status, 0x05, 0x56, released.detail);
    if (status != CATALYST_STATUS_CODE_SUCCESS) return catalyst::RESULT(status, 0x05, 0x57, 0);

    CFMutableDictionaryRef matching = IOServiceMatching("IODisplayConnect");
    if (!matching) return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_ALLOCATION_FAILED, 0x05, 0x58, 0);
    io_iterator_t iterator = 0;
    if (IOServiceGetMatchingServices(kIOMasterPortDefault, matching, &iterator) != KERN_SUCCESS)
        return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_IO_ERROR, 0x05, 0x59, 0);
    CFDictionaryRef match = 0;
    io_service_t service;
    CATALYST_BYTE cleanup_operation = 0;
    while ((service = IOIteratorNext(iterator)) != 0) {
        CFDictionaryRef info = IODisplayCreateInfoDictionary(service, kIODisplayOnlyPreferredName);
        if (IOObjectRelease(service) != KERN_SUCCESS) {
            if (info) CFRelease(info);
            cleanup_operation = 0x5F;
            break;
        }
        if (!info) continue;
        uint32_t v = 0, p = 0, s = 0;
        if (!crydp_number(info, CFSTR("DisplayVendorID"), &v) ||
            !crydp_number(info, CFSTR("DisplayProductID"), &p) || v != vendor || p != product ||
            (serial && (!crydp_number(info, CFSTR("DisplaySerialNumber"), &s) || s != serial))) {
            CFRelease(info); continue;
        }
        if (match) { CFRelease(info); status = CATALYST_STATUS_CODE_ERROR_INVALID_STATE; break; }
        match = info;
    }
    if (IOObjectRelease(iterator) != KERN_SUCCESS && !cleanup_operation) cleanup_operation = 0x60;
    if (cleanup_operation && status == CATALYST_STATUS_CODE_SUCCESS) {
        if (match) CFRelease(match);
        return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_IO_ERROR, 0x05, cleanup_operation, 0);
    }
    if (status != CATALYST_STATUS_CODE_SUCCESS) {
        if (match) CFRelease(match);
        return catalyst::RESULT(status, 0x05, 0x5A, 0);
    }
    if (!match) return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_NOT_FOUND, 0x05, 0x5B, 0);
    CFTypeRef value = CFDictionaryGetValue(match, CFSTR("IODisplayEDID"));
    catalyst::RESULT result;
    if (!value) result = catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_NOT_FOUND, 0x05, 0x5C, 0);
    else if (CFGetTypeID(value) != CFDataGetTypeID())
        result = catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 0x5D, 0);
    else {
        CFDataRef data = (CFDataRef) value;
        CFIndex length = CFDataGetLength(data);
        if (length < 0)
            result = catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x05, 0x5E, 0);
        else result = crydp_copy_edid(CFDataGetBytePtr(data), (CATALYST_NUINT) length, output, capacity, required);
    }
    CFRelease(match);
    return result;
}
