#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
#include "crydplib.edid.internal.hpp"
#include "cattelib.h"
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <limits.h>

static CATALYST_STATUS_CODE crydp_errno(int error) {
    switch (error) {
        case ENOENT: case ENODEV: case ENOTDIR: return CATALYST_STATUS_CODE_ERROR_NOT_FOUND;
        case EACCES: case EPERM: return CATALYST_STATUS_CODE_ERROR_ACCESS_DENIED;
        case EINTR: return CATALYST_STATUS_CODE_ERROR_INTERRUPTED;
        case ENOMEM: return CATALYST_STATUS_CODE_ERROR_ALLOCATION_FAILED;
        case ENOSYS: return CATALYST_STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
        default: return CATALYST_STATUS_CODE_ERROR_IO_ERROR;
    }
}

CATALYST_RESULT crydp_display_get_edid(CATMMLIB_POINTER display, CATALYST_NUINT display_size,
    CATMMLIB_POINTERW output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    *required = 0;
    const CATALYST_BYTE* connector = (const CATALYST_BYTE*) display;
    if (!display_size || connector[display_size - 1] != 0 || !connector[0])
        return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 0x10, 0);
    for (CATALYST_NUINT i = 0; i < display_size - 1; ++i)
        if (!connector[i]) return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 0x11, 0);
    CATALYST_NUINT units = 0;
    catalyst::RESULT valid = catte_utf8_length((CATALYST_UTF8) connector, &units);
    if (valid.status != CATALYST_STATUS_CODE_SUCCESS)
        return catalyst::RESULT(valid.status, 0x05, 0x12, valid.detail);
    char path[PATH_MAX];
    if (display_size > sizeof(path) - 5)
        return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x05, 0x13, 0);
    catmm_copy(path, connector, display_size - 1);
    catmm_copy(path + display_size - 1, "/edid", 6);
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return catalyst::RESULT(crydp_errno(errno), 0x05, 0x14, 0);
    /* EDID base block plus 255 extension blocks; extra byte detects oversized native data. */
    CATALYST_BYTE bytes[32769];
    CATALYST_NUINT used = 0;
    CATALYST_STATUS_CODE status = CATALYST_STATUS_CODE_SUCCESS;
    while (used < sizeof(bytes)) {
        ssize_t count = read(fd, bytes + used, sizeof(bytes) - used);
        if (count < 0) { status = crydp_errno(errno); break; }
        if (!count) break;
        used += (CATALYST_NUINT) count;
    }
    int closed = close(fd);
    if (status != CATALYST_STATUS_CODE_SUCCESS) return catalyst::RESULT(status, 0x05, 0x15, 0);
    if (closed != 0) return catalyst::RESULT(crydp_errno(errno), 0x05, 0x16, 0);
    if (used == sizeof(bytes)) return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 0x17, 0);
    return crydp_copy_edid(bytes, used, output, capacity, required);
}
