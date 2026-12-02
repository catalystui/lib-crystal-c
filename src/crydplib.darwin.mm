#include "crydplib.internal.hpp"
#include "cattelib.h"

#import <AppKit/AppKit.h>
#include <CoreGraphics/CoreGraphics.h>
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <IOKit/graphics/IOGraphicsLib.h>

using namespace catalyst;

/* Use explicit CATALYST_BOOL where Objective-C also defines BOOL. */

static RESULT crydp_darwin_display(CATRLLIB_ARRAY* capture, NSScreen* screen, CGDirectDisplayID id) {
    CGDisplayModeRef mode = CGDisplayCopyDisplayMode(id);
    if (!mode) {
        return RESULT(STATUS_CODE_ERROR_IO_ERROR, 0x17, 0x01, 0);
    }
    size_t width = CGDisplayModeGetPixelWidth(mode);
    size_t height = CGDisplayModeGetPixelHeight(mode);
    DOUBLE refresh = (DOUBLE) CGDisplayModeGetRefreshRate(mode);
    CGDisplayModeRelease(mode);
    if (!width || !height || width > CATALYST_UINT_MAX || height > CATALYST_UINT_MAX) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x17, 0x02, 0);
    }
    if (!CGDisplayIsActive(id)) {
        return RESULT(STATUS_CODE_ERROR_INTERRUPTED, 0x17, 0x03, 0);
    }

    CRYDPLIB_DISPLAY display;
    catmm_fill(&display, 0, sizeof(display));
    CGRect bounds = CGDisplayBounds(id);
    display.x = (DOUBLE) bounds.origin.x;
    display.y = (DOUBLE) bounds.origin.y;
    display.width = (UINT) width;
    display.height = (UINT) height;
    if (refresh > 0.0) {
        display.refresh_rate = refresh;
    }
    DOUBLE rotation = (DOUBLE) CGDisplayRotation(id);
    display.orientation = crydp_orientation(rotation);
    if (display.orientation) {
        if (rotation < 0.0) {
            rotation += 360.0;
        }
        if (rotation == 360.0) {
            rotation = 0.0;
        }
        display.rotation = rotation;
    }
    DOUBLE scale = (DOUBLE) [screen backingScaleFactor];
    if (scale > 0.0) {
        display.scaling_factor = scale;
    }
    CGSize size = CGDisplayScreenSize(id);
    /* CoreGraphics may estimate millimeters from desktop bounds at 72 DPI.
     * Reject that fallback (allow for millimeter rounding), independently
     * of whether our IOKit EDID lookup found the display. */
    DOUBLE fallback_x = (DOUBLE) bounds.size.width * 25.4 / 72.0;
    DOUBLE fallback_y = (DOUBLE) bounds.size.height * 25.4 / 72.0;
    CATALYST_BOOL fallback = CATALYST_FALSE;
    if ((DOUBLE) size.width >= fallback_x - 1.0 && (DOUBLE) size.width <= fallback_x + 1.0 && (DOUBLE) size.height >= fallback_y - 1.0 && (DOUBLE) size.height <= fallback_y + 1.0) {
        fallback = CATALYST_TRUE;
    }
    if (display.orientation == CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT || display.orientation == CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT_FLIPPED) {
        if ((DOUBLE) size.width >= fallback_y - 1.0 && (DOUBLE) size.width <= fallback_y + 1.0 && (DOUBLE) size.height >= fallback_x - 1.0 && (DOUBLE) size.height <= fallback_x + 1.0) {
            fallback = CATALYST_TRUE;
        }
    }
    if (!fallback && size.width > 0 && size.height > 0) {
        // CGDisplayScreenSize is expressed in the display's unrotated axes.
        DOUBLE mm_x = (DOUBLE) size.width;
        DOUBLE mm_y = (DOUBLE) size.height;
        if (display.orientation == CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT || display.orientation == CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT_FLIPPED) {
            mm_x = (DOUBLE) size.height;
            mm_y = (DOUBLE) size.width;
        }
        display.ppi = ((DOUBLE) width * 25.4 / mm_x + (DOUBLE) height * 25.4 / mm_y) / 2.0;
    }

    ASCII_CODE_UNIT edid_name[14], manufacturer[4];
    RESULT names = crydp_edid_names(&id, sizeof(id), edid_name, manufacturer);
    if (status_code_is_error(names.status) || status_code_is_fatal(names.status)) {
        return RESULT(names.status, 0x17, 0x04, names.detail);
    }
    UTF8 name = edid_name;
    NUINT length = 0;
    if (edid_name[0]) {
        length = catte_ascii_length(edid_name);
    } else if ([screen respondsToSelector:@selector(localizedName)]) {
        NSString* label = [screen valueForKey:@"localizedName"];
        const char* utf8 = [label UTF8String];
        if (utf8) {
            NSUInteger size = [label lengthOfBytesUsingEncoding:NSUTF8StringEncoding];
            if (size > CATALYST_NUINT_MAX) {
                return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x17, 0x05, 0);
            }
            name = (UTF8) utf8;
            length = (NUINT) size;
        }
    }
    RESULT appended = crydp_capture_append(capture, &display, name, length, manufacturer[0] ? (UTF8) manufacturer : 0);
    if (!status_code_is_success(appended.status)) {
        return RESULT(appended.status, 0x17, 0x06, appended.detail);
    }
    if (!length || !manufacturer[0] || !display.refresh_rate || !display.orientation || !display.ppi || !display.scaling_factor) {
        return RESULT(STATUS_CODE_WARNING_PARTIAL, 0x17, 0x07, 0);
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x17, 0x08, 0);
}

RESULT crydp_capture_native(CATRLLIB_ARRAY* capture, CATALYST_BOOL primary) {
    if (![NSThread isMainThread]) {
        return RESULT(STATUS_CODE_ERROR_INVALID_STATE, 0x13, 0x09, 0);
    }
    @autoreleasepool {
        NSArray* screens = [NSScreen screens];
        NSUInteger count = [screens count];
        if (!count) {
            return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x13, 0x0A, 0);
        }
        if (count > CATALYST_NUINT_MAX) {
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x13, 0x0B, 0);
        }
        CGDirectDisplayID primary_id = CGMainDisplayID();
        RESULT result = catrl_array_expand(capture, primary ? (NUINT) 1 : (NUINT) count);
        if (!status_code_is_success(result.status)) {
            return RESULT(result.status, 0x13, 0x0C, result.detail);
        }
        RESULT outcome(STATUS_CODE_SUCCESS, 0x13, 0x0D, 0);
        for (NSUInteger i = 0; i < count; ++i) {
            NSScreen* screen = [screens objectAtIndex:i];
            NSNumber* number = [[screen deviceDescription] objectForKey:@"NSScreenNumber"];
            if (!number) {
                return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x13, 0x0E, 0);
            }
            CGDirectDisplayID id = (CGDirectDisplayID) [number unsignedIntValue];
            if (primary && id != primary_id) {
                continue;
            }
            result = crydp_darwin_display(capture, screen, id);
            if (status_code_is_error(result.status) || status_code_is_fatal(result.status)) {
                return RESULT(result.status, 0x13, 0x10, result.detail);
            }
            if (status_code_is_warning(result.status)) {
                outcome = RESULT(result.status, 0x13, 0x11, result.detail);
            }
            if (primary) {
                break;
            }
        }
        if (!capture->length) {
            return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x13, 0x0F, 0);
        }
        if (status_code_is_warning(outcome.status)) {
            return RESULT(outcome.status, 0x13, 0x11, outcome.detail);
        }
        return RESULT(STATUS_CODE_SUCCESS, 0x13, 0x0D, 0);
    }
}

/* -------------------------------------------------------------------------------------------------
 * C API :: NATIVE EDID OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

static CATALYST_BOOL crydp_number(CFDictionaryRef info, CFStringRef key, uint32_t* value) {
    CFTypeRef field = CFDictionaryGetValue(info, key);
    SInt64 n = 0;
    if (!field || CFGetTypeID(field) != CFNumberGetTypeID() || !CFNumberGetValue((CFNumberRef) field, kCFNumberSInt64Type, &n) || n < 0 || n > CATALYST_UINT_MAX) {
        return CATALYST_FALSE;
    }
    *value = (uint32_t) n;
    return CATALYST_TRUE;
}

CATALYST_RESULT crydp_display_get_edid(CATMMLIB_POINTER display, CATALYST_NUINT display_size, CATMMLIB_POINTERW output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    *required = 0;
    CGDirectDisplayID id;
    if (display_size != sizeof(id)) {
        return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 0x50, 0);
    }
    catmm_copy(&id, display, sizeof(id));
    if (!id || !CGDisplayIsOnline(id)) {
        return RESULT(STATUS_CODE_ERROR_NOT_FOUND, 0x05, 0x51, 0);
    }
    uint32_t vendor = CGDisplayVendorNumber(id), product = CGDisplayModelNumber(id), serial = CGDisplaySerialNumber(id);
    if (!vendor) {
        return RESULT(STATUS_CODE_ERROR_NOT_FOUND, 0x05, 0x52, 0);
    }

    // A model match alone must not select between indistinguishable displays.
    uint32_t count = 0, actual = 0;
    if (CGGetOnlineDisplayList(0, 0, &count) != kCGErrorSuccess || !count) {
        return RESULT(STATUS_CODE_ERROR_IO_ERROR, 0x05, 0x53, 0);
    }
    if (count > CATALYST_NUINT_MAX / sizeof(CGDirectDisplayID)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x05, 0x54, 0);
    }
    POINTERW memory = 0;
    RESULT allocated = catmm_alloc(&memory, (NUINT) count * sizeof(CGDirectDisplayID));
    if (allocated.status != STATUS_CODE_SUCCESS) {
        return RESULT(allocated.status, 0x05, 0x55, allocated.detail);
    }
    CGDirectDisplayID* ids = (CGDirectDisplayID*) memory;
    STATUS_CODE status = STATUS_CODE_SUCCESS;
    if (CGGetOnlineDisplayList(count, ids, &actual) != kCGErrorSuccess || actual > count) {
        status = STATUS_CODE_ERROR_IO_ERROR;
    } else {
        CATALYST_BOOL present = CATALYST_FALSE;
        for (uint32_t j = 0; j < actual; ++j) {
            if (ids[j] == id) {
                present = CATALYST_TRUE;
            } else if (CGDisplayVendorNumber(ids[j]) == vendor && CGDisplayModelNumber(ids[j]) == product && (!serial || !CGDisplaySerialNumber(ids[j]) || CGDisplaySerialNumber(ids[j]) == serial)) {
                status = STATUS_CODE_ERROR_INVALID_STATE;
                break;
            }
        }
        if (status == STATUS_CODE_SUCCESS && !present) {
            status = STATUS_CODE_ERROR_NOT_FOUND;
        }
    }
    RESULT released = catmm_free(memory);
    if (!status_code_is_success(released.status)) {
        if (status == STATUS_CODE_ERROR_IO_ERROR) {
            return RESULT(STATUS_CODE_FATAL, 0x05, 0x61, released.status);
        }
        if (status == STATUS_CODE_ERROR_INVALID_STATE) {
            return RESULT(STATUS_CODE_FATAL, 0x05, 0x62, released.status);
        }
        if (status == STATUS_CODE_ERROR_NOT_FOUND) {
            return RESULT(STATUS_CODE_FATAL, 0x05, 0x63, released.status);
        }
        return RESULT(STATUS_CODE_FATAL, 0x05, 0x56, released.status);
    }
    if (status != STATUS_CODE_SUCCESS) {
        return RESULT(status, 0x05, 0x57, 0);
    }

    CFMutableDictionaryRef matching = IOServiceMatching("IODisplayConnect");
    if (!matching) {
        return RESULT(STATUS_CODE_ERROR_ALLOCATION_FAILED, 0x05, 0x58, 0);
    }
    io_iterator_t iterator = 0;
    if (IOServiceGetMatchingServices(kIOMasterPortDefault, matching, &iterator) != KERN_SUCCESS) {
        return RESULT(STATUS_CODE_ERROR_IO_ERROR, 0x05, 0x59, 0);
    }
    CFDictionaryRef match = 0;
    io_service_t service;
    CATALYST_BOOL service_release_failed = CATALYST_FALSE;
    while ((service = IOIteratorNext(iterator)) != 0) {
        CFDictionaryRef info = IODisplayCreateInfoDictionary(service, kIODisplayOnlyPreferredName);
        if (IOObjectRelease(service) != KERN_SUCCESS) {
            if (info) {
                CFRelease(info);
            }
            service_release_failed = CATALYST_TRUE;
            break;
        }
        if (!info) {
            continue;
        }
        uint32_t v = 0, p = 0, s = 0;
        if (!crydp_number(info, CFSTR("DisplayVendorID"), &v) || !crydp_number(info, CFSTR("DisplayProductID"), &p) || v != vendor || p != product || (serial && (!crydp_number(info, CFSTR("DisplaySerialNumber"), &s) || s != serial))) {
            CFRelease(info);
            continue;
        }
        if (match) {
            CFRelease(info);
            status = STATUS_CODE_ERROR_INVALID_STATE;
            break;
        }
        match = info;
    }
    CATALYST_BOOL iterator_release_failed = IOObjectRelease(iterator) != KERN_SUCCESS ? CATALYST_TRUE : CATALYST_FALSE;
    if (service_release_failed || iterator_release_failed) {
        if (match) {
            CFRelease(match);
        }
        if (service_release_failed && iterator_release_failed) {
            return RESULT(STATUS_CODE_ERROR_IO_ERROR, 0x05, 0x64, STATUS_CODE_ERROR_IO_ERROR);
        }
        if (service_release_failed) {
            return RESULT(STATUS_CODE_ERROR_IO_ERROR, 0x05, 0x5F, 0);
        }
        if (!status_code_is_success(status)) {
            return RESULT(status, 0x05, 0x65, STATUS_CODE_ERROR_IO_ERROR);
        }
        return RESULT(STATUS_CODE_ERROR_IO_ERROR, 0x05, 0x60, 0);
    }
    if (status != STATUS_CODE_SUCCESS) {
        if (match) {
            CFRelease(match);
        }
        return RESULT(status, 0x05, 0x5A, 0);
    }
    if (!match) {
        return RESULT(STATUS_CODE_ERROR_NOT_FOUND, 0x05, 0x5B, 0);
    }
    CFTypeRef value = CFDictionaryGetValue(match, CFSTR("IODisplayEDID"));
    if (!value) {
        CFRelease(match);
        return RESULT(STATUS_CODE_ERROR_NOT_FOUND, 0x05, 0x5C, 0);
    }
    if (CFGetTypeID(value) != CFDataGetTypeID()) {
        CFRelease(match);
        return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 0x5D, 0);
    }
    CFDataRef data = (CFDataRef) value;
    CFIndex length = CFDataGetLength(data);
    if (length < 0) {
        CFRelease(match);
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x05, 0x5E, 0);
    }
    RESULT copied = crydp_copy_edid(CFDataGetBytePtr(data), (NUINT) length, output, capacity, required);
    CFRelease(match);
    if (copied.status == STATUS_CODE_ERROR_NOT_FOUND) return RESULT(copied.status, 0x05, 0x01, copied.detail);
    if (copied.status == STATUS_CODE_ERROR_BUFFER_OVERFLOW) return RESULT(copied.status, 0x05, 0x03, copied.detail);
    if (!output) return RESULT(copied.status, 0x05, 0x02, copied.detail);
    return RESULT(copied.status, 0x05, 0x04, copied.detail);
}
