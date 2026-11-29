#include "crydplib.hpp"
#include <cstdio>
#include <cstring>
#if TARGET_PLATFORM_WIN32
#include <windows.h>
#undef TRUE
#undef FALSE
#elif TARGET_PLATFORM_DARWIN
#include <CoreGraphics/CoreGraphics.h>
#undef TRUE
#undef FALSE
#elif TARGET_PLATFORM_LINUX
#include <dirent.h>
#include <limits.h>
#endif

/* Acquire a native display independently of Crystal. Linux accepts an explicit
 * connector path; otherwise prefer a connector whose EDID attribute is nonempty. */
struct DisplayFixture {
#if TARGET_PLATFORM_WIN32
    HMONITOR value;
#elif TARGET_PLATFORM_DARWIN
    CGDirectDisplayID value;
#elif TARGET_PLATFORM_LINUX
    char value[PATH_MAX];
#else
    CATALYST_BYTE value;
#endif
    CATMMLIB_POINTER data;
    CATALYST_NUINT size;
    DisplayFixture() : data(0), size(0) {}
    bool init(const char* path = 0) {
        (void) path;
#if TARGET_PLATFORM_WIN32
        POINT origin = {0, 0};
        value = MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY);
        if (!value) return false;
#elif TARGET_PLATFORM_DARWIN
        value = CGMainDisplayID();
        if (!value) return false;
#elif TARGET_PLATFORM_LINUX
        if (path) {
            if (std::strlen(path) >= sizeof(value)) return false;
            std::strcpy(value, path);
        } else {
            DIR* dir = opendir("/sys/class/drm");
            if (!dir) return false;
            value[0] = 0;
            struct dirent* entry;
            while ((entry = readdir(dir)) != 0) {
                if (std::strlen(entry->d_name) + 21 >= sizeof(value)) continue;
                char candidate[PATH_MAX];
                std::strcpy(candidate, "/sys/class/drm/");
                std::strcat(candidate, entry->d_name);
                std::strcat(candidate, "/edid");
                FILE* file = std::fopen(candidate, "rb");
                if (!file) continue;
                int first = std::fgetc(file);
                std::fclose(file);
                candidate[std::strlen(candidate) - 5] = 0;
                if (!value[0] || first != EOF) std::strcpy(value, candidate);
                if (first != EOF) break;
            }
            closedir(dir);
            if (!value[0]) return false;
        }
        data = value; size = (CATALYST_NUINT) (std::strlen(value) + 1);
        return true;
#else
        return false;
#endif
        data = &value; size = sizeof(value);
        return true;
    }
};

#include <cstdlib>
#include <ctime>
#include <limits>
#if TARGET_PLATFORM_WIN32
#include <setupapi.h>
#elif TARGET_PLATFORM_DARWIN
#include <IOKit/IOKitLib.h>
#include <IOKit/graphics/IOGraphicsLib.h>
#undef TRUE
#undef FALSE
#endif

/* Independent native references return the same bytes on a stable display.
 * They are benchmark references, not replacements for Crystal's reporting. */
#if TARGET_PLATFORM_DARWIN
static bool number(CFDictionaryRef info, CFStringRef key, uint32_t* out) {
    CFTypeRef value = CFDictionaryGetValue(info, key);
    SInt64 n = 0;
    if (!value || CFGetTypeID(value) != CFNumberGetTypeID() ||
        !CFNumberGetValue((CFNumberRef) value, kCFNumberSInt64Type, &n) ||
        n < 0 || n > CATALYST_UINT_MAX) return false;
    *out = (uint32_t) n; return true;
}
#endif

static bool native_edid(const DisplayFixture& display, CATALYST_BYTE* output, size_t capacity, size_t* length) {
    *length = 0;
#if TARGET_PLATFORM_LINUX
    char path[PATH_MAX];
    if (std::strlen(display.value) + 6 > sizeof(path)) return false;
    std::strcpy(path, display.value); std::strcat(path, "/edid");
    FILE* file = std::fopen(path, "rb");
    if (!file) return false;
    CATALYST_BYTE bytes[32769];
    size_t n = std::fread(bytes, 1, sizeof(bytes), file);
    bool ok = !std::ferror(file) && n && n < sizeof(bytes);
    if (std::fclose(file) != 0) ok = false;
    if (!ok || (output && capacity < n)) return false;
    if (output) std::memcpy(output, bytes, n);
    *length = n; return true;
#elif TARGET_PLATFORM_WIN32
    MONITORINFOEXW info;
    std::memset(&info, 0, sizeof(info)); info.cbSize = sizeof(info);
    if (!GetMonitorInfoW(display.value, (LPMONITORINFO) &info)) return false;
    DISPLAY_DEVICEW monitor;
    WCHAR path[128]; bool found = false;
    for (DWORD i = 0; ; ++i) {
        std::memset(&monitor, 0, sizeof(monitor)); monitor.cb = sizeof(monitor);
        if (!EnumDisplayDevicesW(info.szDevice, i, &monitor, EDD_GET_DEVICE_INTERFACE_NAME)) break;
        if (!(monitor.StateFlags & DISPLAY_DEVICE_ACTIVE) || !monitor.DeviceID[0]) continue;
        if (found) return false;
        std::memcpy(path, monitor.DeviceID, sizeof(path)); found = true;
    }
    if (!found) return false;
    HDEVINFO list = SetupDiCreateDeviceInfoList(0, 0);
    if (list == INVALID_HANDLE_VALUE) return false;
    SP_DEVICE_INTERFACE_DATA iface; SP_DEVINFO_DATA dev;
    std::memset(&iface, 0, sizeof(iface)); iface.cbSize = sizeof(iface);
    std::memset(&dev, 0, sizeof(dev)); dev.cbSize = sizeof(dev);
    union { SP_DEVICE_INTERFACE_DETAIL_DATA_W detail; unsigned char bytes[8192]; } storage;
    std::memset(&storage, 0, sizeof(storage)); storage.detail.cbSize = sizeof(storage.detail);
    CATALYST_BYTE bytes[32768]; DWORD size = sizeof(bytes), type = 0;
    bool ok = false;
    if (SetupDiOpenDeviceInterfaceW(list, path, 0, &iface) &&
        SetupDiGetDeviceInterfaceDetailW(list, &iface, &storage.detail, sizeof(storage), 0, &dev)) {
        HKEY key = SetupDiOpenDevRegKey(list, &dev, DICS_FLAG_GLOBAL, 0, DIREG_DEV, KEY_QUERY_VALUE);
        if (key != INVALID_HANDLE_VALUE) {
            ok = RegQueryValueExW(key, L"EDID", 0, &type, (PBYTE) bytes, &size) == ERROR_SUCCESS &&
                type == REG_BINARY && size && size <= sizeof(bytes);
            if (RegCloseKey(key) != ERROR_SUCCESS) ok = false;
        }
    }
    if (!SetupDiDestroyDeviceInfoList(list)) ok = false;
    if (!ok || (output && capacity < size)) return false;
    if (output) std::memcpy(output, bytes, size);
    *length = size; return true;
#elif TARGET_PLATFORM_DARWIN
    CGDirectDisplayID id = display.value;
    if (!CGDisplayIsOnline(id)) return false;
    uint32_t vendor = CGDisplayVendorNumber(id), product = CGDisplayModelNumber(id), serial = CGDisplaySerialNumber(id);
    uint32_t count = 0, actual = 0;
    if (!vendor || CGGetOnlineDisplayList(0, 0, &count) != kCGErrorSuccess ||
        !count || count > (size_t) -1 / sizeof(CGDirectDisplayID)) return false;
    CGDirectDisplayID* ids = (CGDirectDisplayID*) std::malloc(count * sizeof(CGDirectDisplayID));
    if (!ids) return false;
    bool ok = CGGetOnlineDisplayList(count, ids, &actual) == kCGErrorSuccess && actual <= count;
    bool present = false;
    if (ok) for (uint32_t i = 0; i < actual; ++i) {
        if (ids[i] == id) present = true;
        else if (CGDisplayVendorNumber(ids[i]) == vendor && CGDisplayModelNumber(ids[i]) == product &&
            (!serial || !CGDisplaySerialNumber(ids[i]) || CGDisplaySerialNumber(ids[i]) == serial)) { ok = false; break; }
    }
    std::free(ids);
    if (!ok || !present) return false;
    CFMutableDictionaryRef matching = IOServiceMatching("IODisplayConnect");
    io_iterator_t iterator = 0;
    if (!matching || IOServiceGetMatchingServices(kIOMasterPortDefault, matching, &iterator) != KERN_SUCCESS) return false;
    CFDictionaryRef match = 0; io_service_t service;
    while ((service = IOIteratorNext(iterator)) != 0) {
        CFDictionaryRef info = IODisplayCreateInfoDictionary(service, kIODisplayOnlyPreferredName);
        IOObjectRelease(service);
        if (!info) continue;
        uint32_t v = 0, p = 0, s = 0;
        if (!number(info, CFSTR("DisplayVendorID"), &v) || !number(info, CFSTR("DisplayProductID"), &p) ||
            v != vendor || p != product || (serial && (!number(info, CFSTR("DisplaySerialNumber"), &s) || s != serial))) {
            CFRelease(info); continue;
        }
        if (match) { CFRelease(info); ok = false; break; }
        match = info;
    }
    IOObjectRelease(iterator);
    if (match && ok) {
        CFTypeRef value = CFDictionaryGetValue(match, CFSTR("IODisplayEDID"));
        if (value && CFGetTypeID(value) == CFDataGetTypeID()) {
            CFDataRef data = (CFDataRef) value;
            CFIndex n = CFDataGetLength(data);
            if (n > 0 && (!output || capacity >= (size_t) n)) {
                if (output) std::memcpy(output, CFDataGetBytePtr(data), (size_t) n);
                *length = (size_t) n;
            }
        }
    }
    if (match) CFRelease(match);
    return *length != 0;
#else
    (void) display; (void) output; (void) capacity; return false;
#endif
}

static volatile CATALYST_BYTE sink = 0;
static bool invoke(const DisplayFixture& fixture, unsigned mode, CATALYST_BYTE* output,
    CATALYST_NUINT capacity, CATALYST_NUINT expected) {
    if (mode == 0) {
        size_t n = 0;
        if (!native_edid(fixture, output, capacity, &n) || n != expected) return false;
        sink ^= (CATALYST_BYTE) n;
    } else {
        CATALYST_NUINT required = 0;
        CATALYST_RESULT r = mode == 1 ?
            crydp_display_get_edid(fixture.data, fixture.size, output, capacity, &required) :
            catalyst::display::display_get_edid(fixture.data, fixture.size, output, capacity, &required);
        if (r.status != CATALYST_STATUS_CODE_SUCCESS || r.context != 0x05 ||
            r.operation != (output ? 4 : 2) || r.detail || required != expected) return false;
        sink ^= (CATALYST_BYTE) (r.status ^ r.context ^ r.operation ^ r.detail ^ required);
    }
    if (output) sink ^= (CATALYST_BYTE) (output[0] ^ output[expected - 1]);
    return true;
}

static bool measure(const DisplayFixture& fixture, unsigned mode, CATALYST_BYTE* output,
    CATALYST_NUINT capacity, CATALYST_NUINT expected, unsigned long calls, double* elapsed) {
    std::clock_t start = std::clock();
    if (start == (std::clock_t) -1) return false;
    for (unsigned long j = 0; j < calls; ++j)
        if (!invoke(fixture, mode, output, capacity, expected)) return false;
    std::clock_t end = std::clock();
    if (end == (std::clock_t) -1 || end < start) return false;
    *elapsed = (double) (end - start) / CLOCKS_PER_SEC;
    return true;
}

static double median(double* s) {
    if (s[0] > s[1]) { double t = s[0]; s[0] = s[1]; s[1] = t; }
    if (s[1] > s[2]) { double t = s[1]; s[1] = s[2]; s[2] = t; }
    return s[0] > s[1] ? s[0] : s[1];
}

static bool benchmark(const DisplayFixture& fixture, CATALYST_BYTE* output, const CATALYST_BYTE* reference,
    CATALYST_NUINT length, bool native) {
    std::printf("\n%s\n", output ? "EDID output query" : "EDID size query");
    unsigned first = native ? 0 : 1;
    CATALYST_NUINT capacity = output ? length : 0;
    unsigned long calls[3] = {1, 1, 1};
    double samples[3][3];
    for (unsigned mode = first; mode < 3; ++mode) {
        double elapsed = 0;
        for (;;) {
            if (!measure(fixture, mode, output, capacity, length, calls[mode], &elapsed)) return false;
            if (elapsed >= 0.025 || calls[mode] >= 16384) break;
            calls[mode] *= 2;
        }
    }
    for (unsigned j = 0; j < 3; ++j)
        for (unsigned k = first; k < 3; ++k) {
            unsigned mode = j & 1 ? 2 + first - k : k;
            if (!measure(fixture, mode, output, capacity, length, calls[mode], &samples[mode][j]) ||
                (output && std::memcmp(output, reference, length))) return false;
        }
    const char* labels[] = {"Direct native C API", "Catalyst C", "Catalyst C++"};
    double baseline = 0;
    for (unsigned mode = first; mode < 3; ++mode) {
        double elapsed = median(samples[mode]);
        if (elapsed < 0.001 || elapsed * CLOCKS_PER_SEC < 20) {
            std::printf("  %s: timing unavailable\n", labels[mode]); continue;
        }
        double ns = elapsed * 1e9 / calls[mode];
        if (!mode) baseline = ns;
        std::printf("  %-21s %lu calls/sample; %.1f ns/call; %.0f calls/s", labels[mode], calls[mode], ns, calls[mode] / elapsed);
        if (mode && baseline > 0) std::printf("; %+.2f%% vs direct", (ns / baseline - 1) * 100);
        std::printf("\n");
    }
    if (!native) std::printf("  Direct reference unavailable or not equivalent; no native ratio.\n");
    return true;
}


/* Independent native-C references; the production manufacturer procedure
 * uses byte arithmetic instead of packing a wider integer. */
static void native_descriptor(CATMMLIB_POINTER edid, CATALYST_ASCIIW output) {
    const unsigned char* bytes = (const unsigned char*) edid;
    output[0] = 0;
    for (unsigned slot = 0; slot != 4; ++slot) {
        const unsigned char* p = bytes + 54 + slot * 18;
        if (p[0] != 0 || p[1] != 0 || p[2] != 0 ||
            !((p[3] == 252 && p[4] == 0) || (p[3] == 0 && p[4] == 252))) continue;
        const unsigned char* text = p + 5;
        size_t n = 0;
        for (; n < 13; ++n) {
            if (text[n] == 10 || text[n] == 0) break;
            if (text[n] < 32 || text[n] > 126) { n = 14; break; }
        }
        if (n > 13) continue;
        while (n && *text == 32) { ++text; --n; }
        while (n && text[n - 1] == 32) --n;
        if (!n) continue;
        std::memcpy(output, text, n);
        output[n] = 0;
        return;
    }
}

static void native_manufacturer(CATMMLIB_POINTER edid, CATALYST_ASCIIW output) {
    const unsigned char* bytes = (const unsigned char*) edid;
    unsigned packed = ((unsigned) bytes[8] << 8) | bytes[9];
    unsigned letters[3] = {(packed >> 10) & 31, (packed >> 5) & 31, packed & 31};
    output[0] = 0;
    for (unsigned j = 0; j < 3; ++j)
        if (letters[j] < 1 || letters[j] > 26) return;
    for (unsigned j = 0; j < 3; ++j)
        output[j] = (CATALYST_ASCII_CODE_UNIT) (64 + letters[j]);
    output[3] = 0;
}

typedef void (*EdidProcedure)(CATMMLIB_POINTER, CATALYST_ASCIIW);

static bool measure_field(EdidProcedure call, const CATALYST_BYTE* edid, const char* expected,
    unsigned long calls, double* elapsed) {
    CATALYST_ASCII_CODE_UNIT output[14];
    size_t length = std::strlen(expected) + 1;
    std::memset(output, 0xA5, sizeof(output));
    std::clock_t start = std::clock();
    if (start == (std::clock_t) -1) return false;
    for (unsigned long j = 0; j < calls; ++j) {
        call(edid, output);
        sink ^= (CATALYST_BYTE) (output[0] ^ output[length - 1]);
    }
    std::clock_t end = std::clock();
    if (end == (std::clock_t) -1 || end < start ||
        std::memcmp(output, expected, length) != 0) return false;
    *elapsed = (double) (end - start) / CLOCKS_PER_SEC;
    return true;
}

static bool benchmark_field(const char* name, const CATALYST_BYTE* edid, const char* expected,
    EdidProcedure native, EdidProcedure c, EdidProcedure cpp) {
    std::printf("\n%s\n", name);
    EdidProcedure procedures[] = {native, c, cpp};
    unsigned long calls[3] = {64, 64, 64};
    double samples[3][3];
    for (unsigned mode = 0; mode < 3; ++mode) {
        double elapsed = 0;
        if (!measure_field(procedures[mode], edid, expected, 1, &elapsed)) return false;
        for (;;) {
            if (!measure_field(procedures[mode], edid, expected, calls[mode], &elapsed)) return false;
            if (elapsed >= 0.025 || calls[mode] >= 16777216UL) break;
            calls[mode] *= 2;
        }
    }
    for (unsigned j = 0; j < 3; ++j)
        for (unsigned k = 0; k < 3; ++k) {
            unsigned mode = j & 1 ? 2 - k : k;
            if (!measure_field(procedures[mode], edid, expected, calls[mode], &samples[mode][j])) return false;
        }

    const char* labels[] = {"Native C reference", "Catalyst C", "Catalyst C++"};
    double baseline = 0;
    for (unsigned mode = 0; mode < 3; ++mode) {
        double elapsed = median(samples[mode]);
        if (elapsed < 0.001 || elapsed * CLOCKS_PER_SEC < 20) {
            std::printf("  %s: timing unavailable\n", labels[mode]); continue;
        }
        double ns = elapsed * 1e9 / calls[mode];
        if (!mode) baseline = ns;
        std::printf("  %-21s %lu calls/sample; %.1f ns/call; %.0f calls/s", labels[mode], calls[mode], ns, calls[mode] / elapsed);
        if (mode && baseline > 0) std::printf("; %+.2f%% vs native", (ns / baseline - 1) * 100);
        std::printf("\n");
    }
    return true;
}

static bool benchmark_edid_fields() {
    std::printf("\nEDID field extraction (synthetic base blocks; no native display required)\n");
    CATALYST_BYTE edid[128];
    std::memset(edid, 0, sizeof(edid));
    edid[0x6C + 3] = 0xFC;
    std::memcpy(edid + 0x6C + 5, "  Catalyst  \n", 13);
    edid[8] = 0x10; edid[9] = 0xAC;
    bool ok = benchmark_field("crydp_edid_get_descriptor (last slot)", edid, "Catalyst",
        native_descriptor, crydp_edid_get_descriptor, catalyst::display::edid_get_descriptor);
    if (!benchmark_field("crydp_edid_get_manufacturer (valid)", edid, "DEL",
        native_manufacturer, crydp_edid_get_manufacturer, catalyst::display::edid_get_manufacturer)) ok = false;
    std::memset(edid, 0, sizeof(edid));
    if (!benchmark_field("crydp_edid_get_descriptor (absent)", edid, "",
        native_descriptor, crydp_edid_get_descriptor, catalyst::display::edid_get_descriptor)) ok = false;
    if (!benchmark_field("crydp_edid_get_manufacturer (invalid letters)", edid, "",
        native_manufacturer, crydp_edid_get_manufacturer, catalyst::display::edid_get_manufacturer)) ok = false;
    std::printf("\nEDID field extraction failures: %d\n", ok ? 0 : 1);
    return ok;
}

#if CATALYST_SUPPORTS_32BIT && CATALYST_SUPPORTS_DOUBLE

// ------------------------------------------------------------
// Snapshot lifecycle benchmarks. Both interfaces perform the same full
// native capture, enrichment, allocation, result consumption and release.
// A raw OS enumeration does not return an equivalent owned snapshot.
// ------------------------------------------------------------
static bool snapshot_available(CATALYST_RESULT r) {
    return r.status == CATALYST_STATUS_CODE_SUCCESS || r.status == CATALYST_STATUS_CODE_WARNING_PARTIAL;
}

static bool snapshot_unavailable(CATALYST_RESULT r) {
    return r.status == CATALYST_STATUS_CODE_SUCCESS_NOOP ||
        r.status == CATALYST_STATUS_CODE_ERROR_NOT_FOUND ||
        r.status == CATALYST_STATUS_CODE_ERROR_ACCESS_DENIED ||
        r.status == CATALYST_STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED ||
        r.status == CATALYST_STATUS_CODE_ERROR_NOT_IMPLEMENTED;
}

static CATALYST_RESULT capture_snapshot(bool primary, bool cpp, const CRYDPLIB_DISPLAY** displays, CATALYST_NUINT* count) {
    CATALYST_RESULT r;
    if (primary) {
        r = cpp ? (CATALYST_RESULT) catalyst::display::display_get_primary(displays) : crydp_display_get_primary(displays);
        *count = *displays ? 1 : 0;
    } else {
        r = cpp ? (CATALYST_RESULT) catalyst::display::displays_get(displays, count) : crydp_displays_get(displays, count);
    }
    return r;
}

static CATALYST_RESULT release_snapshot(bool primary, bool cpp, const CRYDPLIB_DISPLAY* displays) {
    if (primary)
        return cpp ? (CATALYST_RESULT) catalyst::display::display_free(displays) : crydp_display_free(displays);
    return cpp ? (CATALYST_RESULT) catalyst::display::displays_free(displays) : crydp_displays_free(displays);
}

static bool consume_snapshot(CATALYST_RESULT r, bool primary, const CRYDPLIB_DISPLAY* displays, CATALYST_NUINT count) {
    if (!snapshot_available(r) || r.context != (primary ? 3 : 1) || r.operation != 4 || r.detail ||
        !displays || !count || (primary && count != 1)) return false;
    sink ^= (CATALYST_BYTE) (r.status ^ r.context ^ r.operation ^ r.detail ^ count);
    for (CATALYST_NUINT i = 0; i < count; ++i) {
        const CRYDPLIB_DISPLAY* d = displays + i;
        if (!d->descriptor || !d->width || !d->height) return false;
        sink ^= (CATALYST_BYTE) (d->width ^ d->height ^ d->orientation ^ d->descriptor[0]);
        if (d->manufacturer) sink ^= d->manufacturer[0];
    }
    return true;
}

static bool consume_release(CATALYST_RESULT r, bool primary) {
    sink ^= (CATALYST_BYTE) (r.status ^ r.context ^ r.operation ^ r.detail);
    return r.status == CATALYST_STATUS_CODE_SUCCESS && r.context == (primary ? 4 : 2) &&
        r.operation == 1 && r.detail == 0;
}

static bool measure_snapshots(bool primary, bool cpp, unsigned long calls, double* elapsed) {
    std::clock_t start = std::clock();
    if (start == (std::clock_t) -1) return false;
    for (unsigned long i = 0; i < calls; ++i) {
        const CRYDPLIB_DISPLAY* displays = 0;
        CATALYST_NUINT count = 0;
        CATALYST_RESULT r = capture_snapshot(primary, cpp, &displays, &count);
        bool ok = consume_snapshot(r, primary, displays, count);
        if (displays && !consume_release(release_snapshot(primary, cpp, displays), primary)) ok = false;
        if (!ok) return false;
    }
    std::clock_t end = std::clock();
    if (end == (std::clock_t) -1 || end < start) return false;
    *elapsed = (double) (end - start) / CLOCKS_PER_SEC;
    return true;
}

// Measure release independently. Keep the batch bounded so enumeration and
// allocations do not consume unbounded memory. Acquisition is outside timing.
static bool measure_release(bool primary, bool cpp, unsigned long calls, double* elapsed) {
    const unsigned batch = 32;
    const CRYDPLIB_DISPLAY* displays[batch];
    std::clock_t ticks = 0;
    while (calls) {
        unsigned n = calls < batch ? (unsigned) calls : batch;
        unsigned acquired = 0;
        bool ok = true;
        for (; acquired < n; ++acquired) {
            displays[acquired] = 0;
            CATALYST_NUINT count = 0;
            CATALYST_RESULT r = capture_snapshot(primary, cpp, &displays[acquired], &count);
            if (!consume_snapshot(r, primary, displays[acquired], count)) {
                if (displays[acquired]) ++acquired;
                ok = false;
                break;
            }
        }
        std::clock_t start = std::clock();
        for (unsigned j = 0; j < acquired; ++j)
            if (!consume_release(release_snapshot(primary, cpp, displays[j]), primary)) ok = false;
        std::clock_t end = std::clock();
        if (!ok || start == (std::clock_t) -1 || end == (std::clock_t) -1 || end < start ||
            end - start > (std::numeric_limits<std::clock_t>::max)() - ticks) return false;
        ticks += end - start;
        calls -= n;
    }
    *elapsed = (double) ticks / CLOCKS_PER_SEC;
    return true;
}

typedef bool (*SnapshotMeasure)(bool, bool, unsigned long, double*);

static bool benchmark_snapshot_operation(const char* name, bool primary, SnapshotMeasure measure, unsigned long limit) {
    std::printf("\n%s\n", name);
    unsigned long calls[2] = { 1, 1 };
    double samples[2][3];
    for (unsigned mode = 0; mode < 2; ++mode) {
        double elapsed = 0;
        for (;;) {
            if (!measure(primary, mode != 0, calls[mode], &elapsed)) return false;
            if (elapsed >= 0.025 || calls[mode] >= limit) break;
            calls[mode] *= 2;
        }
    }
    for (unsigned sample = 0; sample < 3; ++sample)
        for (unsigned k = 0; k < 2; ++k) {
            unsigned mode = sample & 1 ? 1 - k : k;
            if (!measure(primary, mode != 0, calls[mode], &samples[mode][sample])) return false;
        }
    double baseline = 0;
    for (unsigned mode = 0; mode < 2; ++mode) {
        double elapsed = median(samples[mode]);
        const char* label = mode ? "Catalyst C++" : "Catalyst C";
        if (elapsed < 0.001 || elapsed * CLOCKS_PER_SEC < 20) {
            std::printf("  %s: timing unavailable (clock resolution / sample limit)\n", label);
            continue;
        }
        double ns = elapsed * 1e9 / calls[mode];
        if (!mode) baseline = ns;
        std::printf("  %-21s %lu calls/sample; %.1f ns/call; %.0f calls/s", label, calls[mode], ns, calls[mode] / elapsed);
        if (mode && baseline > 0) std::printf("; %+.2f%% vs Catalyst C", (ns / baseline - 1) * 100);
        std::printf("\n");
    }
    return true;
}

static bool benchmark_snapshots() {
    std::printf("\nDisplay snapshots (capture + release; release separately)\n");
    std::printf("  No direct native ratio: OS enumeration alone is not equivalent to a full owned snapshot.\n");
    for (unsigned primary = 0; primary < 2; ++primary) {
        const CRYDPLIB_DISPLAY* displays = 0;
        CATALYST_NUINT count = 0;
        CATALYST_RESULT r = capture_snapshot(primary != 0, false, &displays, &count);
        if (snapshot_unavailable(r) && !displays && !count) {
            std::printf("  SKIP: %s unavailable (%02X %02X %02X %02X)\n", primary ? "primary" : "collection",
                (unsigned) r.status, (unsigned) r.context, (unsigned) r.operation, (unsigned) r.detail);
            continue;
        }
        bool ok = consume_snapshot(r, primary != 0, displays, count);
        if (displays && !consume_release(release_snapshot(primary != 0, false, displays), primary != 0)) ok = false;
        if (!ok) return false;
        std::printf("  %s: %lu display(s) at preflight\n", primary ? "Primary" : "Collection", (unsigned long) count);
        if (!benchmark_snapshot_operation(primary ? "crydp_display_get_primary + crydp_display_free" :
            "crydp_displays_get + crydp_displays_free", primary != 0, measure_snapshots, 1024)) return false;
        if (!benchmark_snapshot_operation(primary ? "crydp_display_free (release only)" :
            "crydp_displays_free (release only)", primary != 0, measure_release, 256)) return false;
    }
    return true;
}
#else
static bool benchmark_snapshots() {
    std::printf("\nSKIP: display snapshots require 32-bit integers and double precision\n");
    return true;
}
#endif

int main(int argc, char** argv) {
    std::printf("CRYDPLIB Performance (Release recommended)\nTarget: %s/%s/%s\n", TARGET_VENDOR, TARGET_SYSTEM, TARGET_ARCHITECTURE);
#if TARGET_PLATFORM_WIN32
    std::printf("Median of three elapsed-time clock samples (MSVC clock); native retrieval and copying included.\n");
#else
    std::printf("Median of three CPU-time samples; native retrieval and copying included.\n");
#endif
    if (!benchmark_edid_fields() || !benchmark_snapshots()) return 1;
    std::printf("\nNative EDID retrieval\n");
    DisplayFixture display;
    if (!display.init(argc > 1 ? argv[1] : 0)) { std::printf("Unavailable: no native display reference.\n"); return 0; }
    CATALYST_NUINT length = 0;
    CATALYST_RESULT r = crydp_display_get_edid(display.data, display.size, 0, 0, &length);
    if (r.status != CATALYST_STATUS_CODE_SUCCESS) {
        std::printf("EDID query status: %02X %02X %02X %02X\n", (unsigned) r.status, (unsigned) r.context, (unsigned) r.operation, (unsigned) r.detail);
        return r.status == CATALYST_STATUS_CODE_ERROR_NOT_FOUND || r.status == CATALYST_STATUS_CODE_ERROR_ACCESS_DENIED ||
            r.status == CATALYST_STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED || r.status == CATALYST_STATUS_CODE_ERROR_INVALID_STATE ||
            r.status == CATALYST_STATUS_CODE_ERROR_NOT_IMPLEMENTED ? 0 : 1;
    }
    if (!length) return 1;
    CATALYST_BYTE* bytes = (CATALYST_BYTE*) std::malloc(length);
    CATALYST_BYTE* reference = (CATALYST_BYTE*) std::malloc(length);
    if (!bytes || !reference) { std::free(bytes); std::free(reference); return 1; }
    bool ok = invoke(display, 1, reference, length, length) && invoke(display, 2, bytes, length, length) &&
        std::memcmp(bytes, reference, length) == 0;
    bool native = ok && invoke(display, 0, bytes, length, length) && std::memcmp(bytes, reference, length) == 0;
    if (ok) ok = benchmark(display, 0, reference, length, native) && benchmark(display, bytes, reference, length, native);
    std::free(bytes); std::free(reference);
    std::printf("\nFailures: %d; unavailable native comparisons: %d\n", ok ? 0 : 1, native ? 0 : 1);
    return ok ? 0 : 1;
}
