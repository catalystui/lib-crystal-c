#include "crydplib.internal.hpp"

#if CATALYST_SUPPORTS_32BIT && CATALYST_SUPPORTS_DOUBLE

#import <AppKit/AppKit.h>
#include <CoreGraphics/CoreGraphics.h>

using namespace catalyst;

static RESULT crydp_darwin_display(CRYDP_CAPTURE* capture, NSScreen* screen, CGDirectDisplayID id) {
    CGDisplayModeRef mode = CGDisplayCopyDisplayMode(id);
    if (!mode) return RESULT(STATUS_CODE_ERROR_IO_ERROR, 0x13, 0x01, 0);
    size_t width = CGDisplayModeGetPixelWidth(mode);
    size_t height = CGDisplayModeGetPixelHeight(mode);
    DOUBLE refresh = (DOUBLE) CGDisplayModeGetRefreshRate(mode);
    CGDisplayModeRelease(mode);
    if (!width || !height || width > CATALYST_UINT_MAX || height > CATALYST_UINT_MAX)
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x13, 0x02, 0);
    if (!CGDisplayIsActive(id)) return RESULT(STATUS_CODE_ERROR_INTERRUPTED, 0x13, 0x03, 0);

    CRYDPLIB_DISPLAY display;
    catmm_fill(&display, 0, sizeof(display));
    CGRect bounds = CGDisplayBounds(id);
    display.x = (DOUBLE) bounds.origin.x;
    display.y = (DOUBLE) bounds.origin.y;
    display.width = (CATALYST_UINT) width;
    display.height = (CATALYST_UINT) height;
    if (refresh > 0.0) display.refresh_rate = refresh;
    DOUBLE rotation = (DOUBLE) CGDisplayRotation(id);
    display.orientation = crydp_orientation(rotation);
    if (display.orientation) {
        if (rotation < 0.0) rotation += 360.0;
        if (rotation == 360.0) rotation = 0.0;
        display.rotation = rotation;
    }
    DOUBLE scale = (DOUBLE) [screen backingScaleFactor];
    if (scale > 0.0) display.scaling_factor = scale;
    CGSize size = CGDisplayScreenSize(id);
    /* CoreGraphics may estimate millimeters from desktop bounds at 72 DPI.
     * Reject that fallback (allow for millimeter rounding), independently
     * of whether our IOKit EDID lookup found the display. */
    DOUBLE fallback_x = (DOUBLE) bounds.size.width * 25.4 / 72.0;
    DOUBLE fallback_y = (DOUBLE) bounds.size.height * 25.4 / 72.0;
    CATALYST_BOOL fallback = CATALYST_FALSE;
    if ((DOUBLE) size.width >= fallback_x - 1.0 && (DOUBLE) size.width <= fallback_x + 1.0 &&
        (DOUBLE) size.height >= fallback_y - 1.0 && (DOUBLE) size.height <= fallback_y + 1.0)
        fallback = CATALYST_TRUE;
    if (display.orientation == CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT ||
        display.orientation == CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT_FLIPPED) {
        if ((DOUBLE) size.width >= fallback_y - 1.0 && (DOUBLE) size.width <= fallback_y + 1.0 &&
            (DOUBLE) size.height >= fallback_x - 1.0 && (DOUBLE) size.height <= fallback_x + 1.0)
            fallback = CATALYST_TRUE;
    }
    if (!fallback && size.width > 0 && size.height > 0) {
        /* CGDisplayScreenSize is expressed in the display's unrotated axes. */
        DOUBLE mm_x = (DOUBLE) size.width;
        DOUBLE mm_y = (DOUBLE) size.height;
        if (display.orientation == CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT ||
            display.orientation == CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT_FLIPPED) {
            mm_x = (DOUBLE) size.height;
            mm_y = (DOUBLE) size.width;
        }
        display.ppi = ((DOUBLE) width * 25.4 / mm_x + (DOUBLE) height * 25.4 / mm_y) / 2.0;
    }

    CATALYST_ASCII_CODE_UNIT edid_name[14], manufacturer[4];
    RESULT names = crydp_edid_names(&id, sizeof(id), edid_name, manufacturer);
    if (CATALYST_STATUS_CODE_IS_ERROR(names.status) || CATALYST_STATUS_CODE_IS_FATAL(names.status))
        return RESULT(names.status, 0x13, 0x04, names.detail);
    UTF8 name = edid_name;
    NUINT length = 0;
    if (edid_name[0]) {
        while (edid_name[length]) ++length;
    } else if ([screen respondsToSelector:@selector(localizedName)]) {
        NSString* label = [screen valueForKey:@"localizedName"];
        const char* utf8 = [label UTF8String];
        if (utf8) {
            NSUInteger size = [label lengthOfBytesUsingEncoding:NSUTF8StringEncoding];
            if (size > CATALYST_NUINT_MAX)
                return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x13, 0x05, 0);
            name = (UTF8) utf8;
            length = (NUINT) size;
        }
    }
    RESULT appended = crydp_capture_append(capture, &display, name, length,
        manufacturer[0] ? (UTF8) manufacturer : 0);
    if (!CATALYST_STATUS_CODE_IS_SUCCESS(appended.status))
        return RESULT(appended.status, 0x13, 0x06, appended.detail);
    if (!length || !manufacturer[0] || !display.refresh_rate || !display.orientation ||
        !display.ppi || !display.scaling_factor)
        return RESULT(STATUS_CODE_WARNING_PARTIAL, 0x13, 0x07, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x13, 0x08, 0);
}

RESULT crydp_capture_native(CRYDP_CAPTURE* capture, CATALYST_BOOL primary) {
    if (![NSThread isMainThread]) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, 0x13, 0x09, 0);
    @autoreleasepool {
        NSArray* screens = [NSScreen screens];
        NSUInteger count = [screens count];
        if (!count) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x13, 0x0A, 0);
        if (count > CATALYST_NUINT_MAX)
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x13, 0x0B, 0);
        CGDirectDisplayID primary_id = CGMainDisplayID();
        RESULT result = crydp_capture_init(capture, primary ? (NUINT) 1 : (NUINT) count);
        if (!CATALYST_STATUS_CODE_IS_SUCCESS(result.status))
            return RESULT(result.status, 0x13, 0x0C, result.detail);
        RESULT outcome(STATUS_CODE_SUCCESS, 0x13, 0x0D, 0);
        for (NSUInteger i = 0; i < count; ++i) {
            NSScreen* screen = [screens objectAtIndex:i];
            NSNumber* number = [[screen deviceDescription] objectForKey:@"NSScreenNumber"];
            if (!number) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x13, 0x0E, 0);
            CGDirectDisplayID id = (CGDirectDisplayID) [number unsignedIntValue];
            if (primary && id != primary_id) continue;
            result = crydp_darwin_display(capture, screen, id);
            if (CATALYST_STATUS_CODE_IS_ERROR(result.status) || CATALYST_STATUS_CODE_IS_FATAL(result.status))
                return result;
            if (CATALYST_STATUS_CODE_IS_WARNING(result.status)) outcome = result;
            if (primary) break;
        }
        if (!capture->count) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x13, 0x0F, 0);
        return outcome;
    }
}

#endif
