#include "crydplib.internal.hpp"
#include "cattelib.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellscalingapi.h>
#include <setupapi.h>

using namespace catalyst;

/* Use explicit CATALYST_BOOL where Win32 also defines BOOL. */

typedef HRESULT (WINAPI *CRYDP_GET_SCALE)(HMONITOR, DEVICE_SCALE_FACTOR*);
typedef HRESULT (WINAPI *CRYDP_GET_DPI)(HMONITOR, MONITOR_DPI_TYPE, ::UINT*, ::UINT*);
typedef HRESULT (WINAPI *CRYDP_GET_AWARENESS)(HANDLE, PROCESS_DPI_AWARENESS*);

struct CRYDP_WIN_CAPTURE {
    CATRLLIB_ARRAY* capture;
    CATALYST_BOOL primary;
    CATALYST_BOOL measuring;
    NUINT count;
    CRYDP_GET_SCALE scale;
    CRYDP_GET_DPI dpi;
    CATALYST_BOOL raw_dpi;
    STATUS_CODE status;
    DETAIL_CODE detail;
};

static RESULT crydp_win_display(CRYDP_WIN_CAPTURE* state, HMONITOR monitor, const MONITORINFOEXW* info) {
    DEVMODEW mode;
    catmm_fill(&mode, 0, sizeof(mode));
    mode.dmSize = sizeof(mode);
    if (!EnumDisplaySettingsW(info->szDevice, ENUM_CURRENT_SETTINGS, &mode)) {
        return RESULT(STATUS_CODE_ERROR_IO_ERROR, 0x16, 0x01, 0);
    }
    if (!mode.dmPelsWidth || !mode.dmPelsHeight || !(mode.dmFields & DM_POSITION)) {
        return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x16, 0x02, 0);
    }

    CRYDPLIB_DISPLAY display;
    catmm_fill(&display, 0, sizeof(display));
    display.x = (DOUBLE) mode.dmPosition.x;
    display.y = (DOUBLE) mode.dmPosition.y;
    display.width = (catalyst::UINT) mode.dmPelsWidth;
    display.height = (catalyst::UINT) mode.dmPelsHeight;
    if ((mode.dmFields & DM_DISPLAYFREQUENCY) && mode.dmDisplayFrequency > 1) {
        display.refresh_rate = (DOUBLE) mode.dmDisplayFrequency;
    }
    if (mode.dmFields & DM_DISPLAYORIENTATION) {
        switch (mode.dmDisplayOrientation) {
            case DMDO_DEFAULT: display.rotation = 0.0; break;
            case DMDO_90: display.rotation = 270.0; break;
            case DMDO_180: display.rotation = 180.0; break;
            case DMDO_270: display.rotation = 90.0; break;
            default: display.rotation = -1.0; break;
        }
        if (display.rotation >= 0.0) {
            display.orientation = crydp_orientation(display.rotation);
        } else {
            display.rotation = 0.0;
        }
    }

    DEVICE_SCALE_FACTOR scale = (DEVICE_SCALE_FACTOR) 0;
    if (state->scale && SUCCEEDED(state->scale(monitor, &scale)) && scale > 0) {
        display.scaling_factor = (DOUBLE) scale / 100.0;
    }
    ::UINT dx = 0, dy = 0;
    if (state->raw_dpi && state->dpi && SUCCEEDED(state->dpi(monitor, MDT_RAW_DPI, &dx, &dy)) && dx && dy) {
        display.ppi = ((DOUBLE) dx + (DOUBLE) dy) / 2.0;
    }

    ASCII_CODE_UNIT edid_name[14], manufacturer[4];
    RESULT names = crydp_edid_names(&monitor, sizeof(monitor), edid_name, manufacturer);
    if (status_code_is_error(names.status) || status_code_is_fatal(names.status)) {
        return RESULT(names.status, 0x16, 0x03, names.detail);
    }

    /* The native monitor name is bounded by DISPLAY_DEVICEW::DeviceString.
     * Convert into a buffer sized for its worst-case UTF-8 representation. */
    DISPLAY_DEVICEW device;
    catmm_fill(&device, 0, sizeof(device));
    device.cb = sizeof(device);
    const WCHAR* native_name = info->szDevice;
    NUINT native_capacity = sizeof(info->szDevice) / sizeof(WCHAR);
    for (DWORD i = 0; EnumDisplayDevicesW(info->szDevice, i, &device, 0); ++i) {
        if ((device.StateFlags & DISPLAY_DEVICE_ACTIVE) && device.DeviceString[0]) {
            native_name = device.DeviceString;
            native_capacity = sizeof(device.DeviceString) / sizeof(WCHAR);
            break;
        }
        catmm_fill(&device, 0, sizeof(device));
        device.cb = sizeof(device);
    }
    UTF8_CODE_UNIT name[sizeof(device.DeviceString) * 2];
    NUINT length = 0;
    if (edid_name[0]) {
        length = catte_ascii_length(edid_name);
        catmm_copy(name, edid_name, length + 1);
    } else {
        UTF16LE_CODE_UNIT units[sizeof(device.DeviceString) / sizeof(WCHAR)];
        NUINT i = 0;
        for (; i < native_capacity; ++i) {
#if CATALYST_SUPPORTS_16BIT
            units[i].value = (USHORT) native_name[i];
#else
            units[i].lsb = (BYTE) native_name[i];
            units[i].msb = (BYTE) (native_name[i] >> 8);
#endif
            if (!native_name[i]) {
                break;
            }
        }
        if (i == native_capacity) {
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x16, 0x04, 0);
        }
        RESULT converted = catte_utf16le_to_utf8(units, name, sizeof(name));
        if (!status_code_is_success(converted.status)) {
            return RESULT(converted.status, 0x16, 0x08, converted.detail);
        }
        while (name[length]) {
            ++length;
        }
    }
    RESULT appended = crydp_capture_append(state->capture, &display, name, length, manufacturer[0] ? (UTF8) manufacturer : 0);
    if (!status_code_is_success(appended.status)) {
        return RESULT(appended.status, 0x16, 0x05, appended.detail);
    }
    if (!manufacturer[0] || !display.refresh_rate || !display.orientation || !display.ppi || !display.scaling_factor) {
        return RESULT(STATUS_CODE_WARNING_PARTIAL, 0x16, 0x06, 0);
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x16, 0x07, 0);
}

static ::BOOL CALLBACK crydp_win_monitor(HMONITOR monitor, HDC, LPRECT, LPARAM parameter) {
    CRYDP_WIN_CAPTURE* state = (CRYDP_WIN_CAPTURE*) parameter;
    MONITORINFOEXW info;
    catmm_fill(&info, 0, sizeof(info));
    info.cbSize = sizeof(info);
    if (!GetMonitorInfoW(monitor, (MONITORINFO*) &info)) {
        state->status = STATUS_CODE_ERROR_IO_ERROR;
        state->detail = 0;
        return 0;
    }
    if (state->primary && !(info.dwFlags & MONITORINFOF_PRIMARY)) {
        return 1;
    }
    if (state->measuring) {
        if (state->count == CATALYST_NUINT_MAX) {
            state->status = STATUS_CODE_ERROR_BUFFER_OVERFLOW;
            state->detail = 0;
            return 0;
        }
        ++state->count;
        return 1;
    }
    RESULT result = crydp_win_display(state, monitor, &info);
    if (status_code_is_error(result.status) || status_code_is_fatal(result.status)) {
        state->status = result.status;
        state->detail = result.detail;
        return 0;
    }
    if (status_code_is_warning(result.status)) {
        state->status = result.status;
        state->detail = result.detail;
    }
    return 1;
}

RESULT crydp_capture_native(CATRLLIB_ARRAY* capture, CATALYST_BOOL primary) {
    CRYDP_WIN_CAPTURE state;
    state.capture = capture;
    state.primary = primary;
    state.measuring = CATALYST_TRUE;
    state.count = 0;
    state.scale = 0;
    state.dpi = 0;
    state.raw_dpi = CATALYST_FALSE;
    state.status = STATUS_CODE_SUCCESS;
    state.detail = 0;
    if (!EnumDisplayMonitors(0, 0, crydp_win_monitor, (LPARAM) &state)) {
        if (!status_code_is_success(state.status)) {
            return RESULT(state.status, 0x13, 0x11, state.detail);
        }
        return RESULT(STATUS_CODE_ERROR_IO_ERROR, 0x13, 0x0B, 0);
    }
    if (!state.count) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x13, 0x0C, 0);
    }
    RESULT allocated = catrl_array_expand(capture, state.count);
    if (!status_code_is_success(allocated.status)) {
        return RESULT(allocated.status, 0x13, 0x0D, allocated.detail);
    }

    /* Do not change process DPI awareness. Raw DPI is trustworthy through
     * GetDpiForMonitor only with per-monitor process awareness. */
    HMODULE shcore = LoadLibraryExW(L"shcore.dll", 0, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (shcore) {
        state.scale = (CRYDP_GET_SCALE) GetProcAddress(shcore, "GetScaleFactorForMonitor");
        state.dpi = (CRYDP_GET_DPI) GetProcAddress(shcore, "GetDpiForMonitor");
        CRYDP_GET_AWARENESS awareness = (CRYDP_GET_AWARENESS) GetProcAddress(shcore, "GetProcessDpiAwareness");
        PROCESS_DPI_AWARENESS level = PROCESS_DPI_UNAWARE;
        if (awareness && SUCCEEDED(awareness(0, &level)) && level == PROCESS_PER_MONITOR_DPI_AWARE) {
            state.raw_dpi = CATALYST_TRUE;
        }
    }
    state.measuring = CATALYST_FALSE;
    ::BOOL enumerated = EnumDisplayMonitors(0, 0, crydp_win_monitor, (LPARAM) &state);
    if (shcore && !FreeLibrary(shcore)) {
        if (status_code_is_fatal(state.status)) {
            return RESULT(state.status, 0x13, 0x12, state.detail ? state.detail : (DETAIL_CODE) STATUS_CODE_ERROR_IO_ERROR);
        }
        if (status_code_is_error(state.status)) {
            return RESULT(state.status, 0x13, 0x15, STATUS_CODE_ERROR_IO_ERROR);
        }
        if (!enumerated) {
            return RESULT(STATUS_CODE_ERROR_IO_ERROR, 0x13, 0x16, STATUS_CODE_ERROR_IO_ERROR);
        }
        return RESULT(STATUS_CODE_ERROR_IO_ERROR, 0x13, 0x0E, 0);
    }
    if (!enumerated) {
        if (status_code_is_error(state.status) || status_code_is_fatal(state.status)) {
            return RESULT(state.status, 0x13, 0x13, state.detail);
        }
        return RESULT(STATUS_CODE_ERROR_IO_ERROR, 0x13, 0x0F, 0);
    }
    if (capture->length != state.count) {
        return RESULT(STATUS_CODE_ERROR_INTERRUPTED, 0x13, 0x10, 0);
    }
    return RESULT(state.status, 0x13, 0x14, state.detail);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: NATIVE EDID OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

static CATALYST_STATUS_CODE crydp_win_error(DWORD error) {
    switch (error) {
        case ERROR_FILE_NOT_FOUND:
        case ERROR_PATH_NOT_FOUND:
        case ERROR_INVALID_HANDLE:
        case ERROR_NO_SUCH_DEVICE: return STATUS_CODE_ERROR_NOT_FOUND;
        case ERROR_ACCESS_DENIED: return STATUS_CODE_ERROR_ACCESS_DENIED;
        case ERROR_NOT_SUPPORTED:
        case ERROR_CALL_NOT_IMPLEMENTED: return STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
        case ERROR_NOT_ENOUGH_MEMORY:
        case ERROR_OUTOFMEMORY: return STATUS_CODE_ERROR_ALLOCATION_FAILED;
        case ERROR_MORE_DATA: return STATUS_CODE_ERROR_INTERRUPTED;
        default: return STATUS_CODE_ERROR_IO_ERROR;
    }
}

CATALYST_RESULT crydp_display_get_edid(CATMMLIB_POINTER display, CATALYST_NUINT display_size, CATMMLIB_POINTERW output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    *required = 0;
    HMONITOR handle;
    if (display_size != sizeof(handle)) {
        return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 0x30, 0);
    }
    catmm_copy(&handle, display, sizeof(handle));
    if (!handle) {
        return RESULT(STATUS_CODE_ERROR_NOT_FOUND, 0x05, 0x31, 0);
    }
    MONITORINFOEXW info;
    catmm_fill(&info, 0, sizeof(info));
    info.cbSize = sizeof(info);
    if (!GetMonitorInfoW(handle, (LPMONITORINFO) &info)) {
        return RESULT(crydp_win_error(GetLastError()), 0x05, 0x32, 0);
    }
    DISPLAY_DEVICEW monitor;
    WCHAR path[128];
    CATALYST_BOOL found = CATALYST_FALSE;
    for (DWORD index = 0; ; ++index) {
        catmm_fill(&monitor, 0, sizeof(monitor));
        monitor.cb = sizeof(monitor);
        if (!EnumDisplayDevicesW(info.szDevice, index, &monitor, EDD_GET_DEVICE_INTERFACE_NAME)) {
            break;
        }
        if (!(monitor.StateFlags & DISPLAY_DEVICE_ACTIVE) || !monitor.DeviceID[0]) {
            continue;
        }
        if (found) {
            return RESULT(STATUS_CODE_ERROR_INVALID_STATE, 0x05, 0x33, 0);
        }
        catmm_copy(path, monitor.DeviceID, sizeof(path));
        found = CATALYST_TRUE;
    }
    if (!found) {
        return RESULT(STATUS_CODE_ERROR_NOT_FOUND, 0x05, 0x34, 0);
    }
    HDEVINFO list = SetupDiCreateDeviceInfoList(0, 0);
    if (list == INVALID_HANDLE_VALUE) {
        return RESULT(crydp_win_error(GetLastError()), 0x05, 0x35, 0);
    }
    SP_DEVICE_INTERFACE_DATA iface;
    SP_DEVINFO_DATA device;
    catmm_fill(&iface, 0, sizeof(iface));
    iface.cbSize = sizeof(iface);
    catmm_fill(&device, 0, sizeof(device));
    device.cbSize = sizeof(device);
    union {
        SP_DEVICE_INTERFACE_DETAIL_DATA_W detail;
        BYTE bytes[8192];
    } storage;
    catmm_fill(&storage, 0, sizeof(storage));
    storage.detail.cbSize = sizeof(storage.detail);
    BYTE bytes[32768];
    DWORD size = sizeof(bytes), type = 0;
    RESULT result(STATUS_CODE_SUCCESS, 0x05, 0x36, 0);
    if (!SetupDiOpenDeviceInterfaceW(list, path, 0, &iface)) {
        result = RESULT(crydp_win_error(GetLastError()), 0x05, 0x37, 0);
    } else if (!SetupDiGetDeviceInterfaceDetailW(list, &iface, &storage.detail, sizeof(storage), 0, &device)) {
        result = RESULT(crydp_win_error(GetLastError()), 0x05, 0x38, 0);
    } else {
        HKEY key = SetupDiOpenDevRegKey(list, &device, DICS_FLAG_GLOBAL, 0, DIREG_DEV, KEY_QUERY_VALUE);
        if (key == INVALID_HANDLE_VALUE) {
            result = RESULT(crydp_win_error(GetLastError()), 0x05, 0x39, 0);
        } else {
            LSTATUS error = RegQueryValueExW(key, L"EDID", 0, &type, (PBYTE) bytes, &size);
            LSTATUS closed = RegCloseKey(key);
            if (error != ERROR_SUCCESS && closed != ERROR_SUCCESS) {
                result = RESULT(crydp_win_error((DWORD) error), 0x05, 0x3E, crydp_win_error((DWORD) closed));
            } else if (error != ERROR_SUCCESS) {
                result = RESULT(crydp_win_error((DWORD) error), 0x05, 0x3A, 0);
            } else if (closed != ERROR_SUCCESS) {
                result = RESULT(crydp_win_error((DWORD) closed), 0x05, 0x3B, 0);
            } else if (type != REG_BINARY || size > sizeof(bytes)) {
                result = RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 0x3C, 0);
            }
        }
    }
    if (!SetupDiDestroyDeviceInfoList(list)) {
        STATUS_CODE cleanup = crydp_win_error(GetLastError());
        if (result.operation == 0x3E) {
            return RESULT(result.status, 0x05, 0x40, cleanup);
        }
        if (!status_code_is_success(result.status)) {
            return RESULT(result.status, 0x05, 0x3F, cleanup);
        }
        return RESULT(cleanup, 0x05, 0x3D, 0);
    }
    switch (result.operation) {
        case 0x37: return RESULT(result.status, 0x05, 0x37, result.detail);
        case 0x38: return RESULT(result.status, 0x05, 0x38, result.detail);
        case 0x39: return RESULT(result.status, 0x05, 0x39, result.detail);
        case 0x3A: return RESULT(result.status, 0x05, 0x3A, result.detail);
        case 0x3B: return RESULT(result.status, 0x05, 0x3B, result.detail);
        case 0x3C: return RESULT(result.status, 0x05, 0x3C, result.detail);
        case 0x3E: return RESULT(result.status, 0x05, 0x3E, result.detail);
    }
    RESULT copied = crydp_copy_edid(bytes, (NUINT) size, output, capacity, required);
    if (copied.status == STATUS_CODE_ERROR_NOT_FOUND) return RESULT(copied.status, 0x05, 0x01, copied.detail);
    if (copied.status == STATUS_CODE_ERROR_BUFFER_OVERFLOW) return RESULT(copied.status, 0x05, 0x03, copied.detail);
    if (!output) return RESULT(copied.status, 0x05, 0x02, copied.detail);
    return RESULT(copied.status, 0x05, 0x04, copied.detail);
}
