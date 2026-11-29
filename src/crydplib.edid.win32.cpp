#include "crydplib.edid.internal.hpp"
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <setupapi.h>

static CATALYST_STATUS_CODE crydp_win_error(DWORD error) {
    switch (error) {
        case ERROR_FILE_NOT_FOUND: case ERROR_PATH_NOT_FOUND: case ERROR_INVALID_HANDLE:
        case ERROR_NO_SUCH_DEVICE: return CATALYST_STATUS_CODE_ERROR_NOT_FOUND;
        case ERROR_ACCESS_DENIED: return CATALYST_STATUS_CODE_ERROR_ACCESS_DENIED;
        case ERROR_NOT_SUPPORTED: case ERROR_CALL_NOT_IMPLEMENTED: return CATALYST_STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
        case ERROR_NOT_ENOUGH_MEMORY: case ERROR_OUTOFMEMORY: return CATALYST_STATUS_CODE_ERROR_ALLOCATION_FAILED;
        case ERROR_MORE_DATA: return CATALYST_STATUS_CODE_ERROR_INTERRUPTED;
        default: return CATALYST_STATUS_CODE_ERROR_IO_ERROR;
    }
}

CATALYST_RESULT crydp_display_get_edid(CATMMLIB_POINTER display, CATALYST_NUINT display_size,
    CATMMLIB_POINTERW output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    *required = 0;
    HMONITOR handle;
    if (display_size != sizeof(handle))
        return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 0x30, 0);
    catmm_copy(&handle, display, sizeof(handle));
    if (!handle) return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_NOT_FOUND, 0x05, 0x31, 0);
    MONITORINFOEXW info;
    catmm_fill(&info, 0, sizeof(info)); info.cbSize = sizeof(info);
    if (!GetMonitorInfoW(handle, (LPMONITORINFO) &info))
        return catalyst::RESULT(crydp_win_error(GetLastError()), 0x05, 0x32, 0);
    DISPLAY_DEVICEW monitor;
    WCHAR path[128];
    CATALYST_BOOL found = CATALYST_FALSE;
    for (DWORD index = 0; ; ++index) {
        catmm_fill(&monitor, 0, sizeof(monitor)); monitor.cb = sizeof(monitor);
        if (!EnumDisplayDevicesW(info.szDevice, index, &monitor, EDD_GET_DEVICE_INTERFACE_NAME)) break;
        if (!(monitor.StateFlags & DISPLAY_DEVICE_ACTIVE) || !monitor.DeviceID[0]) continue;
        if (found) return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_INVALID_STATE, 0x05, 0x33, 0);
        catmm_copy(path, monitor.DeviceID, sizeof(path));
        found = CATALYST_TRUE;
    }
    if (!found) return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_NOT_FOUND, 0x05, 0x34, 0);
    HDEVINFO list = SetupDiCreateDeviceInfoList(0, 0);
    if (list == INVALID_HANDLE_VALUE) return catalyst::RESULT(crydp_win_error(GetLastError()), 0x05, 0x35, 0);
    SP_DEVICE_INTERFACE_DATA iface;
    SP_DEVINFO_DATA device;
    catmm_fill(&iface, 0, sizeof(iface)); iface.cbSize = sizeof(iface);
    catmm_fill(&device, 0, sizeof(device)); device.cbSize = sizeof(device);
    union { SP_DEVICE_INTERFACE_DETAIL_DATA_W detail; CATALYST_BYTE bytes[8192]; } storage;
    catmm_fill(&storage, 0, sizeof(storage)); storage.detail.cbSize = sizeof(storage.detail);
    CATALYST_BYTE bytes[32768];
    DWORD size = sizeof(bytes), type = 0;
    catalyst::RESULT result(CATALYST_STATUS_CODE_SUCCESS, 0x05, 0x36, 0);
    if (!SetupDiOpenDeviceInterfaceW(list, path, 0, &iface))
        result = catalyst::RESULT(crydp_win_error(GetLastError()), 0x05, 0x37, 0);
    else if (!SetupDiGetDeviceInterfaceDetailW(list, &iface, &storage.detail, sizeof(storage), 0, &device))
        result = catalyst::RESULT(crydp_win_error(GetLastError()), 0x05, 0x38, 0);
    else {
        HKEY key = SetupDiOpenDevRegKey(list, &device, DICS_FLAG_GLOBAL, 0, DIREG_DEV, KEY_QUERY_VALUE);
        if (key == INVALID_HANDLE_VALUE)
            result = catalyst::RESULT(crydp_win_error(GetLastError()), 0x05, 0x39, 0);
        else {
            LSTATUS error = RegQueryValueExW(key, L"EDID", 0, &type, (PBYTE) bytes, &size);
            LSTATUS closed = RegCloseKey(key);
            if (error != ERROR_SUCCESS)
                result = catalyst::RESULT(crydp_win_error((DWORD) error), 0x05, 0x3A, 0);
            else if (closed != ERROR_SUCCESS)
                result = catalyst::RESULT(crydp_win_error((DWORD) closed), 0x05, 0x3B, 0);
            else if (type != REG_BINARY || size > sizeof(bytes))
                result = catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 0x3C, 0);
        }
    }
    if (!SetupDiDestroyDeviceInfoList(list) && result.status == CATALYST_STATUS_CODE_SUCCESS)
        return catalyst::RESULT(crydp_win_error(GetLastError()), 0x05, 0x3D, 0);
    if (result.status != CATALYST_STATUS_CODE_SUCCESS) return result;
    return crydp_copy_edid(bytes, (CATALYST_NUINT) size, output, capacity, required);
}
