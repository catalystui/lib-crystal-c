#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
#include "crydplib.internal.hpp"
#include "cattelib.h"
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <limits.h>

#if CRYDPLIB_HAS_X11
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <cfloat>
#include <X11/extensions/Xrandr.h>
#include <stdlib.h>
#endif

using namespace catalyst;

#if CRYDPLIB_HAS_X11

static const XRRModeInfo* crydp_x11_mode(const XRRScreenResources* resources, RRMode id) {
    for (int i = 0; i < resources->nmode; ++i) {
        if (resources->modes[i].id == id) {
            return resources->modes + i;
        }
    }
    return 0;
}

static DOUBLE crydp_x11_scale(Display* connection) {
    const char* value = XGetDefault(connection, "Xft", "dpi");
    if (!value) {
        return 0.0;
    }
    char* end = 0;
    errno = 0;
    double dpi = strtod(value, &end);
    if (errno || end == value || !(dpi > 0.0 && dpi <= DBL_MAX)) {
        return 0.0;
    }
    while (*end == ' ' || *end == '\t' || *end == '\n') {
        ++end;
    }
    return *end ? 0.0 : (DOUBLE) dpi / 96.0;
}

static RESULT crydp_x11_display(CRYDP_CAPTURE* capture, Display* connection, XRRScreenResources* resources, RROutput output_id, XRROutputInfo* output, DOUBLE origin_x, DOUBLE origin_y, DOUBLE scale) {
    XRRCrtcInfo* crtc = XRRGetCrtcInfo(connection, resources, output->crtc);
    if (!crtc) {
        return RESULT(STATUS_CODE_ERROR_INTERRUPTED, 0x13, 0x01, 0);
    }
    const XRRModeInfo* mode = crydp_x11_mode(resources, crtc->mode);
    if (!mode || !mode->width || !mode->height) {
        XRRFreeCrtcInfo(crtc);
        return RESULT(STATUS_CODE_ERROR_INTERRUPTED, 0x13, 0x02, 0);
    }
    CRYDPLIB_DISPLAY display;
    catmm_fill(&display, 0, sizeof(display));
    display.x = (DOUBLE) crtc->x - origin_x;
    display.y = (DOUBLE) crtc->y - origin_y;
    display.scaling_factor = scale;
    Rotation rotation = crtc->rotation;
    switch (rotation & (RR_Rotate_0 | RR_Rotate_90 | RR_Rotate_180 | RR_Rotate_270)) {
        case RR_Rotate_0: display.rotation = 0.0; display.orientation = CRYDPLIB_DISPLAY_ORIENTATION_LANDSCAPE; break;
        case RR_Rotate_90: display.rotation = 270.0; display.orientation = CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT_FLIPPED; break;
        case RR_Rotate_180: display.rotation = 180.0; display.orientation = CRYDPLIB_DISPLAY_ORIENTATION_LANDSCAPE_FLIPPED; break;
        case RR_Rotate_270: display.rotation = 90.0; display.orientation = CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT; break;
        default: break;
    }
    BOOL rotated = (rotation & (RR_Rotate_90 | RR_Rotate_270)) ? TRUE : FALSE;
    display.width = (UINT) (rotated ? mode->height : mode->width);
    display.height = (UINT) (rotated ? mode->width : mode->height);
    if (mode->hTotal && mode->vTotal && mode->dotClock) {
        display.refresh_rate = (DOUBLE) mode->dotClock / ((DOUBLE) mode->hTotal * (DOUBLE) mode->vTotal);
        if (mode->modeFlags & RR_Interlace) {
            display.refresh_rate *= 2.0;
        }
        if (mode->modeFlags & RR_DoubleScan) {
            display.refresh_rate /= 2.0;
        }
    }
    if (output->mm_width && output->mm_height) {
        display.ppi = ((DOUBLE) mode->width * 25.4 / (DOUBLE) output->mm_width + (DOUBLE) mode->height * 25.4 / (DOUBLE) output->mm_height) / 2.0;
    }
    XRRFreeCrtcInfo(crtc);

    if (output->nameLen < 0 || (unsigned long) output->nameLen > CATALYST_NUINT_MAX) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x13, 0x03, 0);
    }
    /* RandR connector names are byte strings. Reject non-ASCII names rather
     * than publishing arbitrary native bytes as UTF-8. */
    for (int i = 0; i < output->nameLen; ++i) {
        if ((unsigned char) output->name[i] < 0x20 || (unsigned char) output->name[i] > 0x7E) {
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x13, 0x04, 0);
        }
    }
    ASCII_CODE_UNIT descriptor[14] = { 0 }, manufacturer[4] = { 0 };
    Atom edid = XInternAtom(connection, "EDID", True);
    if (edid != None) {
        Atom type = None;
        int format = 0;
        unsigned long length = 0, remaining = 0;
        unsigned char* bytes = 0;
        int fetched = XRRGetOutputProperty(connection, output_id, edid, 0, 8192, False, False, AnyPropertyType, &type, &format, &length, &remaining, &bytes);
        if (fetched == Success && type == XA_INTEGER && format == 8 && bytes && length >= 128 && length <= 32768 && !remaining) {
            crydp_edid_get_descriptor(bytes, descriptor);
            crydp_edid_get_manufacturer(bytes, manufacturer);
        }
        if (bytes) {
            XFree(bytes);
        }
    }
    UTF8 name = (UTF8) output->name;
    NUINT length = (NUINT) output->nameLen;
    if (descriptor[0]) {
        name = descriptor;
        length = 0;
        while (descriptor[length]) {
            ++length;
        }
    }
    RESULT appended = crydp_capture_append(capture, &display, name, length, manufacturer[0] ? (UTF8) manufacturer : 0);
    if (!status_code_is_success(appended.status)) {
        return RESULT(appended.status, 0x13, 0x05, appended.detail);
    }
    if (!manufacturer[0] || !display.refresh_rate || !display.orientation || !display.ppi || !display.scaling_factor) {
        return RESULT(STATUS_CODE_WARNING_PARTIAL, 0x13, 0x06, 0);
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x13, 0x12, 0);
}

RESULT crydp_capture_native(CRYDP_CAPTURE* capture, CATALYST_BOOL primary_only) {
    /* XWayland outputs need not describe the physical desktop. Native
     * Wayland enumeration is a separate, not-yet-implemented backend. */
    const char* wayland = getenv("WAYLAND_DISPLAY");
    if (wayland && *wayland) {
        return RESULT(STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x13, 0x07, 0);
    }
    Display* connection = XOpenDisplay(0);
    if (!connection) {
        return RESULT(STATUS_CODE_ERROR_NOT_FOUND, 0x13, 0x08, 0);
    }
    int major = 0, minor = 0;
    if (!XRRQueryVersion(connection, &major, &minor) || major < 1 || (major == 1 && minor < 3)) {
        XCloseDisplay(connection);
        return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, 0x13, 0x09, 0);
    }
    Window root = DefaultRootWindow(connection);
    XRRScreenResources* resources = XRRGetScreenResourcesCurrent(connection, root);
    if (!resources) {
        XCloseDisplay(connection);
        return RESULT(STATUS_CODE_ERROR_IO_ERROR, 0x13, 0x0A, 0);
    }
    RROutput primary = XRRGetOutputPrimary(connection, root);
    DOUBLE origin_x = 0.0, origin_y = 0.0;
    RESULT result(STATUS_CODE_SUCCESS, 0x13, 0x0B, 0);
    if (primary != None) {
        XRROutputInfo* output = XRRGetOutputInfo(connection, resources, primary);
        if (!output) {
            result = RESULT(STATUS_CODE_ERROR_INTERRUPTED, 0x13, 0x0C, 0);
        } else {
            if (output->connection == RR_Connected && output->crtc != None) {
                XRRCrtcInfo* crtc = XRRGetCrtcInfo(connection, resources, output->crtc);
                if (!crtc) {
                    result = RESULT(STATUS_CODE_ERROR_INTERRUPTED, 0x13, 0x0D, 0);
                } else {
                    origin_x = (DOUBLE) crtc->x;
                    origin_y = (DOUBLE) crtc->y;
                    XRRFreeCrtcInfo(crtc);
                }
            } else {
                primary = None;
            }
            XRRFreeOutputInfo(output);
        }
    }
    if (status_code_is_success(result.status)) {
        if (primary_only && primary == None) {
            result = RESULT(STATUS_CODE_SUCCESS_NOOP, 0x13, 0x0E, 0);
        } else if (resources->noutput < 0 || (unsigned long) resources->noutput > CATALYST_NUINT_MAX) {
            result = RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x13, 0x0F, 0);
        } else if (!resources->noutput) {
            result = RESULT(STATUS_CODE_SUCCESS_NOOP, 0x13, 0x10, 0);
        } else {
            result = crydp_capture_init(capture, primary_only ? (NUINT) 1 : (NUINT) resources->noutput);
            if (status_code_is_success(result.status)) {
                DOUBLE scale = crydp_x11_scale(connection);
                if (primary == None) {
                    result = RESULT(STATUS_CODE_WARNING_PARTIAL, 0x13, 0x13, 0);
                }
                for (int i = 0; i < resources->noutput; ++i) {
                    RROutput id = resources->outputs[i];
                    if (primary_only && id != primary) {
                        continue;
                    }
                    XRROutputInfo* output = XRRGetOutputInfo(connection, resources, id);
                    if (!output) {
                        result = RESULT(STATUS_CODE_ERROR_INTERRUPTED, 0x13, 0x11, 0);
                        break;
                    }
                    if (output->connection == RR_Connected && output->crtc != None) {
                        RESULT captured = crydp_x11_display(capture, connection, resources, id, output, origin_x, origin_y, scale);
                        if (!status_code_is_success(captured.status)) {
                            result = captured;
                        }
                    }
                    XRRFreeOutputInfo(output);
                    if (status_code_is_error(result.status) || status_code_is_fatal(result.status)) {
                        break;
                    }
                }
            }
        }
    }
    XRRFreeScreenResources(resources);
    XCloseDisplay(connection);
    return result;
}

#else

RESULT crydp_capture_native(CRYDP_CAPTURE*, CATALYST_BOOL) {
    return RESULT(STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x13, 0x01, 0);
}

#endif

/* -------------------------------------------------------------------------------------------------
 * C API :: NATIVE EDID OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

static CATALYST_STATUS_CODE crydp_errno(int error) {
    switch (error) {
        case ENOENT:
        case ENODEV:
        case ENOTDIR: return STATUS_CODE_ERROR_NOT_FOUND;
        case EACCES:
        case EPERM: return STATUS_CODE_ERROR_ACCESS_DENIED;
        case EINTR: return STATUS_CODE_ERROR_INTERRUPTED;
        case ENOMEM: return STATUS_CODE_ERROR_ALLOCATION_FAILED;
        case ENOSYS: return STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
        default: return STATUS_CODE_ERROR_IO_ERROR;
    }
}

CATALYST_RESULT crydp_display_get_edid(CATMMLIB_POINTER display, CATALYST_NUINT display_size, CATMMLIB_POINTERW output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    *required = 0;
    const BYTE* connector = (const BYTE*) display;
    if (!display_size || connector[display_size - 1] != 0 || !connector[0]) {
        return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 0x10, 0);
    }
    for (NUINT i = 0; i < display_size - 1; ++i) {
        if (!connector[i]) {
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 0x11, 0);
        }
    }
    NUINT units = 0;
    RESULT valid = catte_utf8_length((UTF8) connector, &units);
    if (valid.status != STATUS_CODE_SUCCESS) {
        return RESULT(valid.status, 0x05, 0x12, valid.detail);
    }
    char path[PATH_MAX];
    if (display_size > sizeof(path) - 5) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x05, 0x13, 0);
    }
    catmm_copy(path, connector, display_size - 1);
    catmm_copy(path + display_size - 1, "/edid", 6);
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        return RESULT(crydp_errno(errno), 0x05, 0x14, 0);
    }
    // EDID base block plus 255 extension blocks; extra byte detects oversized native data.
    BYTE bytes[32769];
    NUINT used = 0;
    STATUS_CODE status = STATUS_CODE_SUCCESS;
    while (used < sizeof(bytes)) {
        ssize_t count = read(fd, bytes + used, sizeof(bytes) - used);
        if (count < 0) {
            status = crydp_errno(errno);
            break;
        }
        if (!count) {
            break;
        }
        used += (NUINT) count;
    }
    int closed = close(fd);
    if (status != STATUS_CODE_SUCCESS) {
        return RESULT(status, 0x05, 0x15, 0);
    }
    if (closed != 0) {
        return RESULT(crydp_errno(errno), 0x05, 0x16, 0);
    }
    if (used == sizeof(bytes)) {
        return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 0x17, 0);
    }
    return crydp_copy_edid(bytes, used, output, capacity, required);
}
