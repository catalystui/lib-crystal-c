# CRYDPLIB

Provides owned display snapshots, native EDID retrieval, and EDID descriptor and manufacturer extraction.

<span data-heading-badge="CATALYST_SUPPORTS_32BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_32BIT to be 1"></span>
<span data-heading-badge="CATALYST_SUPPORTS_DOUBLE" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_DOUBLE to be 1"></span>

**C Header:** `crydplib.h`  
**C++ Header:** `crydplib.hpp`  
**Namespace:** `catalyst::display`  
**Library:** `crydp`  
**Dependencies:** CATALYST, CATMMLIB, CATTELIB, CATRLLIB (CatalystUI Core); ATHIDLIB (CatalystUI Aether, Linux only)

## Usage Notes

CRYDPLIB requires `CATALYST_SUPPORTS_32BIT` and `CATALYST_SUPPORTS_DOUBLE` to be 1. Including either public header on a target without these representations produces a compile-time error, including when using only EDID operations.

Display capture returns contiguous, read-only records and snapshot-owned, terminated `CATALYST_UTF8` storage. Collections use Core's `CATRLLIB_ARRAY`, with separately owned text per record. Descriptive text is immutable through the public interface; mutable string objects are not part of the snapshot representation. Each capture is independent. Do not mutate the Array metadata or records, apply mutating Core Array operations, free their strings, release individual collection elements, or use a snapshot after release. Release through the corresponding Crystal operation after all borrowers have finished. Empty collections have null `data` and zero `length` and `capacity`; an absent primary returns null. Neither requires release.

A partial warning returns a usable snapshot: unavailable numeric properties are zero, unknown orientation is represented by `CRYDPLIB_DISPLAY_ORIENTATION_UNKNOWN`, an unavailable descriptor is an empty string, and an unavailable manufacturer is null. Zero rotation alone does not distinguish unknown rotation from landscape. Position uses desktop coordinate units, which need not be physical pixels on a scaled desktop. Width and height use the current mode's pixel extent. PPI is a physical density estimate, not a scaling factor. The native desktop origin is used when no primary is designated, with a partial warning for a nonempty collection.

| Target | Snapshot capture | Native EDID |
| --- | --- | --- |
| Windows | Win32 monitor enumeration and current display settings. Scale via Shcore when available; raw DPI only for per-monitor-aware processes. | HMONITOR, SetupAPI and monitor registry data. |
| macOS | AppKit and CoreGraphics, on the main thread. Physical size estimates independent of EDID; suspected 72 DPI fallback dimensions are rejected. | CGDirectDisplayID, matching IOKit display records by vendor, model and available serial. |
| Linux / X11 | XRandR 1.3+, when enabled at build time; A positive, finite ASCII decimal Xft DPI resource (optionally scientific notation) / 96 provides the scaling estimate when available; malformed or out-of-range resources leave scaling unavailable. | Raw EDID operation reads a DRM connector's `edid` attribute; snapshots use the RandR output's EDID property. |
| Linux / Wayland | Not implemented; ATHIDLIB identifies Wayland even when an XWayland endpoint is also advertised. | DRM connector path, independently of the windowing session. |
| Other targets | Not implemented. | Not implemented. |

On Linux, `athid_system_get_display_server()` determines the capture backend without verifying connectivity. A headless or unidentified session reports `ERROR_NOT_FOUND`; other unsupported servers report `ERROR_SYSTEM_NOT_SUPPORTED`. A recognized X11 session without a compiled X11 backend, or a Wayland session, reports `ERROR_NOT_IMPLEMENTED`.

If native operations and cleanup both fail, the primary error status is retained and the cleanup status is recorded in detail at a distinct reporting site. For an unrecoverable private allocation release failure, fatal severity and the release status in detail take precedence; where a preceding failure cannot fit in the four bytes, only the release failure is retained. A third simultaneous cleanup failure retains the primary and last cleanup statuses and identifies the triple failure at its own site. Windows native names are converted through Core UTF-16LE conversion, including its leading BOM handling.

The native EDID operation does not synthesize bytes or validate an entire EDID. In particular, some Apple Silicon built-in panels lack a matching IOKit record; ambiguous display identity also prevents retrieval. Snapshot capture can still succeed with partial information. The standalone EDID field operations only require a readable 128-byte base block and can be used without a windowing environment.

See [Assumptions](../../assumptions/index.md) for Crystal-wide requirements.

## Summary

| Type | Meaning |
| --- | --- |
| [CRYDPLIB_DISPLAY_ORIENTATION](#crydplib_display_orientation) | Cardinal orientation. |
| [CRYDPLIB_DISPLAY](#crydplib_display) | Display property snapshot. |

| Macro / Constant | Meaning |
| --- | --- |
| [CRYDPLIB_API](#crydplib_api) | Native symbol export/import annotation. |
| [CRYDPLIB_DISPLAY_ORIENTATION_UNKNOWN](#crydplib_display_orientation_unknown) | Unavailable cardinal orientation. |
| [CRYDPLIB_DISPLAY_ORIENTATION_LANDSCAPE](#crydplib_display_orientation_landscape) | 0° clockwise. |
| [CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT](#crydplib_display_orientation_portrait) | 90° clockwise. |
| [CRYDPLIB_DISPLAY_ORIENTATION_LANDSCAPE_FLIPPED](#crydplib_display_orientation_landscape_flipped) | 180° clockwise. |
| [CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT_FLIPPED](#crydplib_display_orientation_portrait_flipped) | 270° clockwise. |

| Function | Behavior |
| --- | --- |
| [crydp_displays_get](#crydp_displays_get) | Capture all available displays. |
| [crydp_displays_free](#crydp_displays_free) | Release a captured collection. |
| [crydp_display_get_primary](#crydp_display_get_primary) | Capture the primary display. |
| [crydp_display_free](#crydp_display_free) | Release a single captured display. |
| [crydp_display_get_edid](#crydp_display_get_edid) | Query or copy native EDID bytes. |
| [crydp_edid_get_descriptor](#crydp_edid_get_descriptor) | Extract the first decodable descriptor. |
| [crydp_edid_get_manufacturer](#crydp_edid_get_manufacturer) | Extract the three-letter EISA identifier. |

## Macros

### CRYDPLIB_API

Export/import annotation for CRYDPLIB's C ABI. On Windows and Cygwin, `CRYDPLIB_EXPORTS` selects `__declspec(dllexport)` and `CRYDPLIB_USE_DLL` selects `__declspec(dllimport)`; otherwise the annotation is empty. Static and non-Windows builds normally use an empty annotation.

## Types

### CRYDPLIB_DISPLAY_ORIENTATION

Cardinal orientation of a display. The constants are byte identifiers, not angle values.

```c
typedef CATALYST_BYTE CRYDPLIB_DISPLAY_ORIENTATION;
```

**C++ equivalent:** `catalyst::display::DISPLAY_ORIENTATION`

### CRYDPLIB_DISPLAY

A snapshot of the properties of a visual display.

```c
typedef struct CRYDPLIB_DISPLAY {
    CATALYST_UTF8 descriptor;
    CATALYST_UTF8 manufacturer;
    CATALYST_DOUBLE refresh_rate;
    CATALYST_DOUBLE x;
    CATALYST_DOUBLE y;
    CATALYST_UINT width;
    CATALYST_UINT height;
    CATALYST_DOUBLE rotation;
    CRYDPLIB_DISPLAY_ORIENTATION orientation;
    CATALYST_DOUBLE ppi;
    CATALYST_DOUBLE scaling_factor;
} CRYDPLIB_DISPLAY;
```

**Fields:**

`descriptor` — Terminated UTF-8 display name; empty if unavailable.  
`manufacturer` — Terminated UTF-8 EISA manufacturer identifier, or null if unavailable.  
`refresh_rate` — Current mode refresh rate in hertz; zero if unavailable.  
`x`, `y` — Desktop position relative to the primary display, or native desktop origin when no primary is designated. Positive axes extend right and down.  
`width`, `height` — Current display mode extent in pixels.  
`rotation` — Clockwise rotation in degrees; zero if unavailable.  
`orientation` — Cardinal orientation or unknown.  
`ppi` — Estimated physical pixels per inch; zero if unavailable.  
`scaling_factor` — System scaling ratio, where 1.0 represents 100%; zero if unavailable.

**C++ equivalent:** `catalyst::display::DISPLAY` (alias of the C structure).

## Constants

### CRYDPLIB_DISPLAY_ORIENTATION_UNKNOWN

Orientation unavailable.

**Value:** `0x00`  
**C++ equivalent:** `catalyst::display::DISPLAY_ORIENTATION_UNKNOWN`

### CRYDPLIB_DISPLAY_ORIENTATION_LANDSCAPE

Landscape (0° clockwise).

**Value:** `0x01`  
**C++ equivalent:** `catalyst::display::DISPLAY_ORIENTATION_LANDSCAPE`

### CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT

Portrait (90° clockwise).

**Value:** `0x02`  
**C++ equivalent:** `catalyst::display::DISPLAY_ORIENTATION_PORTRAIT`

### CRYDPLIB_DISPLAY_ORIENTATION_LANDSCAPE_FLIPPED

Flipped landscape (180° clockwise).

**Value:** `0x03`  
**C++ equivalent:** `catalyst::display::DISPLAY_ORIENTATION_LANDSCAPE_FLIPPED`

### CRYDPLIB_DISPLAY_ORIENTATION_PORTRAIT_FLIPPED

Flipped portrait (270° clockwise).

**Value:** `0x04`  
**C++ equivalent:** `catalyst::display::DISPLAY_ORIENTATION_PORTRAIT_FLIPPED`

## Functions

### crydp_displays_get

```c
CATALYST_RESULT crydp_displays_get(CATRLLIB_ARRAY* displays);
```

Capture all currently available displays into a Core Array of `CRYDPLIB_DISPLAY` records. Success or a partial warning publishes the Array and its owned strings; absence or failure leaves an initialized empty Array with `size == sizeof(CRYDPLIB_DISPLAY)`. No stable enumeration order or persistent display identity is guaranteed. Native display configuration can change between captures. Darwin requires the main thread; X11 access must be serialized unless Xlib threading was initialized before any Xlib operation.

**Parameters:**

`displays` — Writable, unused Array storage; do not overwrite an unreleased collection. Read `length` for the number of records and borrow `data` as a `const CRYDPLIB_DISPLAY*`. The Array owns the capture and must not be copied as another owning Array.

**C++ equivalent:** `catalyst::display::displays_get`.

**Context:** `0x01`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0xC0010182` | `FATAL` | Failed capture cleanup; no snapshot published | Core release: invalid state |
| `0xC0010184` | `FATAL` | Failed capture cleanup; no snapshot published | Core release: access denied |
| `0x82010200` | `ERROR_INVALID_STATE` | Capture or dependency failure | — |
| `0x83010200` | `ERROR_MALFORMED_INPUT` | Capture or dependency failure | — |
| `0x84010200` | `ERROR_ACCESS_DENIED` | Capture or dependency failure | — |
| `0x85010200` | `ERROR_NOT_IMPLEMENTED` | Capture or dependency failure | — |
| `0x86010200` | `ERROR_SYSTEM_NOT_SUPPORTED` | Capture or dependency failure | — |
| `0x88010200` | `ERROR_NOT_FOUND` | Capture or dependency failure | — |
| `0x89010200` | `ERROR_INTERRUPTED` | Capture or dependency failure | — |
| `0x90010200` | `ERROR_BUFFER_OVERFLOW` | Capture or dependency failure | — |
| `0x91010200` | `ERROR_ALLOCATION_FAILED` | Capture or dependency failure | — |
| `0xA0010200` | `ERROR_IO_ERROR` | Capture or dependency failure | — |
| `0xC0010200` | `FATAL` | Capture or dependency failure | — |
| `0xC0010282` | `FATAL` | Unrecoverable dependency cleanup failure | Invalid state |
| `0xC0010284` | `FATAL` | Unrecoverable dependency cleanup failure | Access denied |
| `0xC00102A0` | `FATAL` | Unrecoverable dependency cleanup failure | I/O error |
| `0x83010205` | `ERROR_MALFORMED_INPUT` | Windows: convert UTF-16 name | Unpaired low surrogate |
| `0x83010207` | `ERROR_MALFORMED_INPUT` | Windows: convert UTF-16 name | Invalid surrogate pair |
| `0xSS0102A0` | Error | Windows: capture and Shcore release both failed | I/O error; SS is one of 82, 83, 84, 89, 90, 91, A0 as applicable |
| `0x01010300` | `SUCCESS_NOOP` | Empty or absent snapshot | — |
| `0x00010400` | `SUCCESS` | Publish complete snapshot | — |
| `0x41010400` | `WARNING_PARTIAL` | Publish partial snapshot | — |

**Example:**

```c
CATRLLIB_ARRAY displays;
const CRYDPLIB_DISPLAY* records;
CATALYST_NUINT i;
CATALYST_RESULT result;

result = crydp_displays_get(&displays);
if (CATALYST_STATUS_CODE_IS_SUCCESS(result.status) || CATALYST_STATUS_CODE_IS_WARNING(result.status)) {
    records = (const CRYDPLIB_DISPLAY*) displays.data;
    for (i = 0; i < displays.length; ++i) {
        /* Read records[i]. */
    }
}
result = crydp_displays_free(&displays);
/* On release failure, retain displays for cleanup retry only. */
```

**See Also:** [crydp_displays_free](#crydp_displays_free), [crydp_display_get_primary](#crydp_display_get_primary)

### crydp_displays_free

```c
CATALYST_RESULT crydp_displays_free(CATRLLIB_ARRAY* displays);
```

Release a captured Array and all its strings. A null Array pointer or an initialized empty Array with no allocation is a successful no-op. On success all borrowed pointers become invalid and Core resets `data`, `length` and `capacity`, retaining element size. The same Array storage can then receive another capture. Releasing it again is a no-op. On failure some strings may already have been released; retain the Array for cleanup retry only.

**Parameters:**

`displays` — Original Array initialized by capture, or null. All borrowers must have finished.

**C++ equivalent:** `catalyst::display::displays_free`.

**Context:** `0x02`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00020100` | `SUCCESS` | Release complete | — |
| `0x01020200` | `SUCCESS_NOOP` | Null or unallocated Array requires no release | — |
| `0x82020300` | `ERROR_INVALID_STATE` | Core string release failed; retry cleanup | — |
| `0x84020300` | `ERROR_ACCESS_DENIED` | Core string release failed; retry cleanup | — |
| `0x82020400` | `ERROR_INVALID_STATE` | Core Array release failed; retry cleanup | — |
| `0x84020400` | `ERROR_ACCESS_DENIED` | Core Array release failed; retry cleanup | — |

**See Also:** [crydp_displays_get](#crydp_displays_get)

### crydp_display_get_primary

```c
CATALYST_RESULT crydp_display_get_primary(const CRYDPLIB_DISPLAY** display);
```

Capture the designated primary display independently of any existing snapshot. Success or partial warning returns one read-only record and its strings. No primary is a successful no-op with a null output; failure also clears the output. The same native thread requirements apply as for collection capture.

**Parameters:**

`display` — Writable output slot receiving the original snapshot pointer; do not overwrite an unreleased snapshot pointer.

**C++ equivalent:** `catalyst::display::display_get_primary`.

**Context:** `0x03`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0xC0030182` | `FATAL` | Failed capture cleanup; no snapshot published | Core release: invalid state |
| `0xC0030184` | `FATAL` | Failed capture cleanup; no snapshot published | Core release: access denied |
| `0x82030200` | `ERROR_INVALID_STATE` | Capture or dependency failure | — |
| `0x83030200` | `ERROR_MALFORMED_INPUT` | Capture or dependency failure | — |
| `0x84030200` | `ERROR_ACCESS_DENIED` | Capture or dependency failure | — |
| `0x85030200` | `ERROR_NOT_IMPLEMENTED` | Capture or dependency failure | — |
| `0x86030200` | `ERROR_SYSTEM_NOT_SUPPORTED` | Capture or dependency failure | — |
| `0x88030200` | `ERROR_NOT_FOUND` | Capture or dependency failure | — |
| `0x89030200` | `ERROR_INTERRUPTED` | Capture or dependency failure | — |
| `0x90030200` | `ERROR_BUFFER_OVERFLOW` | Capture or dependency failure | — |
| `0x91030200` | `ERROR_ALLOCATION_FAILED` | Capture or dependency failure | — |
| `0xA0030200` | `ERROR_IO_ERROR` | Capture or dependency failure | — |
| `0xC0030200` | `FATAL` | Capture or dependency failure | — |
| `0xC0030282` | `FATAL` | Unrecoverable dependency cleanup failure | Invalid state |
| `0xC0030284` | `FATAL` | Unrecoverable dependency cleanup failure | Access denied |
| `0xC00302A0` | `FATAL` | Unrecoverable dependency cleanup failure | I/O error |
| `0x83030205` | `ERROR_MALFORMED_INPUT` | Windows: convert UTF-16 name | Unpaired low surrogate |
| `0x83030207` | `ERROR_MALFORMED_INPUT` | Windows: convert UTF-16 name | Invalid surrogate pair |
| `0xSS0302A0` | Error | Windows: capture and Shcore release both failed | I/O error; SS is one of 82, 83, 84, 89, 90, 91, A0 as applicable |
| `0x01030300` | `SUCCESS_NOOP` | Empty or absent snapshot | — |
| `0x00030400` | `SUCCESS` | Publish complete snapshot | — |
| `0x41030400` | `WARNING_PARTIAL` | Publish partial snapshot | — |

**See Also:** [crydp_display_free](#crydp_display_free), [crydp_displays_get](#crydp_displays_get)

### crydp_display_free

```c
CATALYST_RESULT crydp_display_free(const CRYDPLIB_DISPLAY* display);
```

Release a single captured primary display and its strings; null is a successful no-op. On success all associated pointers become invalid; the caller's pointer is not cleared. On failure some text may already have been released; retain the original pointer for cleanup retry only.

**Parameters:**

`display` — Original pointer returned by primary display capture. Null requires no release. All borrowers must have finished.

**C++ equivalent:** `catalyst::display::display_free`.

**Context:** `0x04`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00040100` | `SUCCESS` | Release complete | — |
| `0x01040200` | `SUCCESS_NOOP` | Null snapshot requires no release | — |
| `0x82040300` | `ERROR_INVALID_STATE` | Core string release failed; retry cleanup | — |
| `0x84040300` | `ERROR_ACCESS_DENIED` | Core string release failed; retry cleanup | — |
| `0x82040400` | `ERROR_INVALID_STATE` | Core Array release failed; retry cleanup | — |
| `0x84040400` | `ERROR_ACCESS_DENIED` | Core Array release failed; retry cleanup | — |

**See Also:** [crydp_display_get_primary](#crydp_display_get_primary)

### crydp_display_get_edid

```c
CATALYST_RESULT crydp_display_get_edid(CATMMLIB_POINTER display, CATALYST_NUINT display_size, CATMMLIB_POINTERW output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
```

Retrieve raw native EDID bytes for a native display reference. To query the extent, pass null output and zero capacity. To copy, supply a writable buffer of at least the queried extent; the native data can change between calls. Insufficient capacity reports the required extent without modifying the buffer. Other failures leave the buffer unchanged and set the required extent to zero. CRYDPLIB does not own the supplied reference or buffer.

**Parameters:**

`display` — Readable native reference: address of a Windows HMONITOR value, address of a Darwin CGDirectDisplayID value, or terminated UTF-8 Linux DRM connector directory path (not the EDID file itself).  
`display_size` — Readable byte extent of the reference, including the terminator for a path.  
`output` — Writable byte buffer, or null for a size query.  
`capacity` — Writable extent in bytes; zero for a size query.  
`required` — Writable output slot, not overlapping either buffer, receiving the native byte count. The reference and output buffer must also not overlap.

**C++ equivalent:** `catalyst::display::display_get_edid`.

**Context:** `0x05`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x88050100` | `ERROR_NOT_FOUND` | No native EDID bytes | — |
| `0x00050200` | `SUCCESS` | Report required extent | — |
| `0x90050300` | `ERROR_BUFFER_OVERFLOW` | Output capacity insufficient | — |
| `0x00050400` | `SUCCESS` | Copy native bytes | — |
| `0x83051000` | `ERROR_MALFORMED_INPUT` | Linux: empty or unterminated path | — |
| `0x83051100` | `ERROR_MALFORMED_INPUT` | Linux: embedded terminator | — |
| `0x83051206` | `ERROR_MALFORMED_INPUT` | Linux: validate UTF-8 connector path | Two-byte sequence: unexpected end |
| `0x83051207` | `ERROR_MALFORMED_INPUT` | Linux: validate UTF-8 connector path | Two-byte sequence: invalid continuation |
| `0x83051209` | `ERROR_MALFORMED_INPUT` | Linux: validate UTF-8 connector path | Three-byte sequence: unexpected end |
| `0x8305120A` | `ERROR_MALFORMED_INPUT` | Linux: validate UTF-8 connector path | Three-byte sequence: invalid first continuation |
| `0x8305120B` | `ERROR_MALFORMED_INPUT` | Linux: validate UTF-8 connector path | Three-byte sequence: invalid second continuation |
| `0x8305120C` | `ERROR_MALFORMED_INPUT` | Linux: validate UTF-8 connector path | Three-byte sequence: overlong encoding |
| `0x8305120D` | `ERROR_MALFORMED_INPUT` | Linux: validate UTF-8 connector path | Three-byte sequence: surrogate codepoint |
| `0x8305120F` | `ERROR_MALFORMED_INPUT` | Linux: validate UTF-8 connector path | Four-byte sequence: unexpected end |
| `0x83051210` | `ERROR_MALFORMED_INPUT` | Linux: validate UTF-8 connector path | Four-byte sequence: invalid first continuation |
| `0x83051211` | `ERROR_MALFORMED_INPUT` | Linux: validate UTF-8 connector path | Four-byte sequence: invalid second continuation |
| `0x83051212` | `ERROR_MALFORMED_INPUT` | Linux: validate UTF-8 connector path | Four-byte sequence: invalid third continuation |
| `0x83051213` | `ERROR_MALFORMED_INPUT` | Linux: validate UTF-8 connector path | Four-byte sequence: overlong encoding |
| `0x83051214` | `ERROR_MALFORMED_INPUT` | Linux: validate UTF-8 connector path | Four-byte sequence: above U+10FFFF |
| `0x83051216` | `ERROR_MALFORMED_INPUT` | Linux: validate UTF-8 connector path | Invalid leading code unit |
| `0x90051300` | `ERROR_BUFFER_OVERFLOW` | Linux: connector path too long | — |
| `0x84051400` | `ERROR_ACCESS_DENIED` | Linux: open EDID file | — |
| `0x86051400` | `ERROR_SYSTEM_NOT_SUPPORTED` | Linux: open EDID file | — |
| `0x88051400` | `ERROR_NOT_FOUND` | Linux: open EDID file | — |
| `0x89051400` | `ERROR_INTERRUPTED` | Linux: open EDID file | — |
| `0x91051400` | `ERROR_ALLOCATION_FAILED` | Linux: open EDID file | — |
| `0xA0051400` | `ERROR_IO_ERROR` | Linux: open EDID file | — |
| `0x84051500` | `ERROR_ACCESS_DENIED` | Linux: read EDID file | — |
| `0x86051500` | `ERROR_SYSTEM_NOT_SUPPORTED` | Linux: read EDID file | — |
| `0x88051500` | `ERROR_NOT_FOUND` | Linux: read EDID file | — |
| `0x89051500` | `ERROR_INTERRUPTED` | Linux: read EDID file | — |
| `0x91051500` | `ERROR_ALLOCATION_FAILED` | Linux: read EDID file | — |
| `0xA0051500` | `ERROR_IO_ERROR` | Linux: read EDID file | — |
| `0x84051600` | `ERROR_ACCESS_DENIED` | Linux: close EDID file | — |
| `0x86051600` | `ERROR_SYSTEM_NOT_SUPPORTED` | Linux: close EDID file | — |
| `0x88051600` | `ERROR_NOT_FOUND` | Linux: close EDID file | — |
| `0x89051600` | `ERROR_INTERRUPTED` | Linux: close EDID file | — |
| `0x91051600` | `ERROR_ALLOCATION_FAILED` | Linux: close EDID file | — |
| `0xA0051600` | `ERROR_IO_ERROR` | Linux: close EDID file | — |
| `0x83051700` | `ERROR_MALFORMED_INPUT` | Linux: native EDID exceeds 32,768 bytes | — |
| `0x83053000` | `ERROR_MALFORMED_INPUT` | Windows: native handle extent mismatch | — |
| `0x88053100` | `ERROR_NOT_FOUND` | Windows: null native handle | — |
| `0x84053200` | `ERROR_ACCESS_DENIED` | Windows: monitor information | — |
| `0x86053200` | `ERROR_SYSTEM_NOT_SUPPORTED` | Windows: monitor information | — |
| `0x88053200` | `ERROR_NOT_FOUND` | Windows: monitor information | — |
| `0x89053200` | `ERROR_INTERRUPTED` | Windows: monitor information | — |
| `0x91053200` | `ERROR_ALLOCATION_FAILED` | Windows: monitor information | — |
| `0xA0053200` | `ERROR_IO_ERROR` | Windows: monitor information | — |
| `0x82053300` | `ERROR_INVALID_STATE` | Windows: multiple active monitor interfaces | — |
| `0x88053400` | `ERROR_NOT_FOUND` | Windows: no active interface | — |
| `0x84053500` | `ERROR_ACCESS_DENIED` | Windows: create device information set | — |
| `0x86053500` | `ERROR_SYSTEM_NOT_SUPPORTED` | Windows: create device information set | — |
| `0x88053500` | `ERROR_NOT_FOUND` | Windows: create device information set | — |
| `0x89053500` | `ERROR_INTERRUPTED` | Windows: create device information set | — |
| `0x91053500` | `ERROR_ALLOCATION_FAILED` | Windows: create device information set | — |
| `0xA0053500` | `ERROR_IO_ERROR` | Windows: create device information set | — |
| `0x84053700` | `ERROR_ACCESS_DENIED` | Windows: open interface | — |
| `0x86053700` | `ERROR_SYSTEM_NOT_SUPPORTED` | Windows: open interface | — |
| `0x88053700` | `ERROR_NOT_FOUND` | Windows: open interface | — |
| `0x89053700` | `ERROR_INTERRUPTED` | Windows: open interface | — |
| `0x91053700` | `ERROR_ALLOCATION_FAILED` | Windows: open interface | — |
| `0xA0053700` | `ERROR_IO_ERROR` | Windows: open interface | — |
| `0x84053800` | `ERROR_ACCESS_DENIED` | Windows: retrieve interface detail | — |
| `0x86053800` | `ERROR_SYSTEM_NOT_SUPPORTED` | Windows: retrieve interface detail | — |
| `0x88053800` | `ERROR_NOT_FOUND` | Windows: retrieve interface detail | — |
| `0x89053800` | `ERROR_INTERRUPTED` | Windows: retrieve interface detail | — |
| `0x91053800` | `ERROR_ALLOCATION_FAILED` | Windows: retrieve interface detail | — |
| `0xA0053800` | `ERROR_IO_ERROR` | Windows: retrieve interface detail | — |
| `0x84053900` | `ERROR_ACCESS_DENIED` | Windows: open registry key | — |
| `0x86053900` | `ERROR_SYSTEM_NOT_SUPPORTED` | Windows: open registry key | — |
| `0x88053900` | `ERROR_NOT_FOUND` | Windows: open registry key | — |
| `0x89053900` | `ERROR_INTERRUPTED` | Windows: open registry key | — |
| `0x91053900` | `ERROR_ALLOCATION_FAILED` | Windows: open registry key | — |
| `0xA0053900` | `ERROR_IO_ERROR` | Windows: open registry key | — |
| `0x84053A00` | `ERROR_ACCESS_DENIED` | Windows: query EDID registry value | — |
| `0x86053A00` | `ERROR_SYSTEM_NOT_SUPPORTED` | Windows: query EDID registry value | — |
| `0x88053A00` | `ERROR_NOT_FOUND` | Windows: query EDID registry value | — |
| `0x89053A00` | `ERROR_INTERRUPTED` | Windows: query EDID registry value | — |
| `0x91053A00` | `ERROR_ALLOCATION_FAILED` | Windows: query EDID registry value | — |
| `0xA0053A00` | `ERROR_IO_ERROR` | Windows: query EDID registry value | — |
| `0x84053B00` | `ERROR_ACCESS_DENIED` | Windows: close registry key | — |
| `0x86053B00` | `ERROR_SYSTEM_NOT_SUPPORTED` | Windows: close registry key | — |
| `0x88053B00` | `ERROR_NOT_FOUND` | Windows: close registry key | — |
| `0x89053B00` | `ERROR_INTERRUPTED` | Windows: close registry key | — |
| `0x91053B00` | `ERROR_ALLOCATION_FAILED` | Windows: close registry key | — |
| `0xA0053B00` | `ERROR_IO_ERROR` | Windows: close registry key | — |
| `0x83053C00` | `ERROR_MALFORMED_INPUT` | Windows: invalid registry data type or extent | — |
| `0x84053D00` | `ERROR_ACCESS_DENIED` | Windows: destroy device information set | — |
| `0x86053D00` | `ERROR_SYSTEM_NOT_SUPPORTED` | Windows: destroy device information set | — |
| `0x88053D00` | `ERROR_NOT_FOUND` | Windows: destroy device information set | — |
| `0x89053D00` | `ERROR_INTERRUPTED` | Windows: destroy device information set | — |
| `0x91053D00` | `ERROR_ALLOCATION_FAILED` | Windows: destroy device information set | — |
| `0xA0053D00` | `ERROR_IO_ERROR` | Windows: destroy device information set | — |
| `0x83055000` | `ERROR_MALFORMED_INPUT` | Darwin: native ID extent mismatch | — |
| `0x88055100` | `ERROR_NOT_FOUND` | Darwin: null or offline display ID | — |
| `0x88055200` | `ERROR_NOT_FOUND` | Darwin: absent vendor ID | — |
| `0xA0055300` | `ERROR_IO_ERROR` | Darwin: online display count retrieval failed | — |
| `0x90055400` | `ERROR_BUFFER_OVERFLOW` | Darwin: display ID array extent overflow | — |
| `0x84055500` | `ERROR_ACCESS_DENIED` | Darwin: allocate display ID array | — |
| `0x86055500` | `ERROR_SYSTEM_NOT_SUPPORTED` | Darwin: allocate display ID array | — |
| `0x90055500` | `ERROR_BUFFER_OVERFLOW` | Darwin: allocate display ID array | — |
| `0x91055500` | `ERROR_ALLOCATION_FAILED` | Darwin: allocate display ID array | — |
| `0xC0055682` | `FATAL` | Darwin: unrecoverable display ID array release failure | Invalid state |
| `0xC0055684` | `FATAL` | Darwin: unrecoverable display ID array release failure | Access denied |
| `0x82055700` | `ERROR_INVALID_STATE` | Darwin: ambiguous online display identity | — |
| `0x88055700` | `ERROR_NOT_FOUND` | Darwin: requested display absent from enumeration | — |
| `0xA0055700` | `ERROR_IO_ERROR` | Darwin: display enumeration failed | — |
| `0x91055800` | `ERROR_ALLOCATION_FAILED` | Darwin: IOKit matching dictionary allocation failed | — |
| `0xA0055900` | `ERROR_IO_ERROR` | Darwin: IOKit matching services retrieval failed | — |
| `0x82055A00` | `ERROR_INVALID_STATE` | Darwin: multiple matching IOKit records | — |
| `0x88055B00` | `ERROR_NOT_FOUND` | Darwin: no matching IOKit record | — |
| `0x88055C00` | `ERROR_NOT_FOUND` | Darwin: no EDID property | — |
| `0x83055D00` | `ERROR_MALFORMED_INPUT` | Darwin: property is not CFData | — |
| `0x90055E00` | `ERROR_BUFFER_OVERFLOW` | Darwin: negative data extent | — |
| `0xA0055F00` | `ERROR_IO_ERROR` | Darwin: release display service failed | — |
| `0xA0056000` | `ERROR_IO_ERROR` | Darwin: release iterator failed | — |
| `0xSS0518DD` | Error | Linux: both read and close failed | SS is the read status and DD the close status; each is one of 84, 86, 88, 89, 91, A0 |
| `0xSS053EDD` | Error | Windows: both registry read and key close failed | SS is the read status and DD the close status; each is one of 84, 86, 88, 89, 91, A0 |
| `0xSS053FDD` | Error | Windows: EDID operation and device information set destruction failed | SS is the earlier error (83, 84, 86, 88, 89, 91, A0); DD is the destruction error (84, 86, 88, 89, 91, A0) |
| `0xSS0540DD` | Error | Windows: registry read, key close, and device information set destruction failed | SS is the read error and DD the destruction error; each is one of 84, 86, 88, 89, 91, A0; key close also failed |
| `0xC0056182` | `FATAL` | Darwin: enumeration error and unrecoverable display ID array release failure | Invalid state |
| `0xC0056184` | `FATAL` | Darwin: enumeration error and unrecoverable display ID array release failure | Access denied |
| `0xC0056282` | `FATAL` | Darwin: ambiguous display identity and unrecoverable display ID array release failure | Invalid state |
| `0xC0056284` | `FATAL` | Darwin: ambiguous display identity and unrecoverable display ID array release failure | Access denied |
| `0xC0056382` | `FATAL` | Darwin: display not found and unrecoverable display ID array release failure | Invalid state |
| `0xC0056384` | `FATAL` | Darwin: display not found and unrecoverable display ID array release failure | Access denied |
| `0xA00564A0` | `ERROR_IO_ERROR` | Darwin: both display service and iterator release failed | Iterator I/O error |
| `0x820565A0` | `ERROR_INVALID_STATE` | Darwin: ambiguous IOKit match and iterator release failed | Iterator I/O error |
| `0x85057000` | `ERROR_NOT_IMPLEMENTED` | Native backend not implemented | — |

Native error translations at the listed Windows and Linux reporting sites depend on the underlying OS error. Successful retrieval reports raw data rather than certifying its format.

**See Also:** [crydp_edid_get_descriptor](#crydp_edid_get_descriptor), [crydp_edid_get_manufacturer](#crydp_edid_get_manufacturer)

### crydp_edid_get_descriptor

```c
void crydp_edid_get_descriptor(CATMMLIB_POINTER edid, CATALYST_ASCIIW output);
```

Extract the first decodable monitor-name descriptor from the four descriptor slots of an EDID base block. Accept the standard name tag and the alternate tag placement accepted by the original NetCore implementation. Trim leading and trailing ASCII spaces, stop at newline or zero, and skip undecodable or empty descriptors. The result is terminated ASCII, at most thirteen characters, or an empty string. Does not validate the complete EDID or its checksum.

**Parameters:**

`edid` — At least 128 readable bytes of a base block.  
`output` — At least 14 writable ASCII code units including termination, not overlapping the EDID.

**C++ equivalent:** `catalyst::display::edid_get_descriptor`.

**See Also:** [crydp_edid_get_manufacturer](#crydp_edid_get_manufacturer)

### crydp_edid_get_manufacturer

```c
void crydp_edid_get_manufacturer(CATMMLIB_POINTER edid, CATALYST_ASCIIW output);
```

Extract the three EISA letters from bytes 8 and 9 of the base block. Each five-bit value must be between 1 and 26 inclusive; the unused high bit does not affect extraction. If any letter is invalid, return an empty string. Otherwise write three uppercase ASCII letters and a terminator. Does not expand the identifier into a company name or validate the entire EDID.

**Parameters:**

`edid` — At least 128 readable bytes of a base block.  
`output` — At least four writable ASCII code units including termination, not overlapping the EDID.

**C++ equivalent:** `catalyst::display::edid_get_manufacturer`.

**See Also:** [crydp_edid_get_descriptor](#crydp_edid_get_descriptor)
