# Assumptions

**The caller is responsible for the validity of the invocation. The function is responsible for the outcome of the operation.**

These principles apply to public C functions, C++ wrappers, and internal helpers alike. Crystal uses Core's representations and follows the [Foundational Definitions Specification (FDEFSPEC)](https://catalystui.org/specifications/languages/fdefspec/) and [Foundational Relations Specification (FRELSPEC)](https://catalystui.org/specifications/languages/frelspec/).

## Contents

- [Architecture](#architecture)
- [Numerics and Arithmetic](#numerics-and-arithmetic)
- [Validation](#validation)
- [Results](#results)
- [Native Availability](#native-availability)

## Architecture

Crystal implements Layer 2: Window of the CatalystUI model. Core supplies foundational representations and operations that do not depend on windowing; Aether owns shared native system utilities; Crystal supplies native display and windowing contracts. Rendering and higher-level UI belong to other layers. A display snapshot describes properties reported at capture time rather than a live window or a persistent hardware identity.

Public interfaces use the C ABI. The C++ aliases preserve the C types and inline wrappers forward to the same operations; they do not change ownership, synchronization, or failure guarantees. Native APIs and operating-system-specific types remain in the platform implementation, except where a native interoperability operation explicitly requires a native reference.

## Numerics and Arithmetic

Core's byte-compatible arithmetic is a foundational portability guarantee, not a requirement to emulate unavailable native windowing capabilities. Use Catalyst-defined representations, including intermediate arithmetic, where the operation permits. Native values are converted at platform boundaries. `CATALYST_SUPPORTS_*` describes available representations rather than processor width; a library requiring optional representations may reject unsupported targets at compile time. CRYDPLIB requires 32-bit and double-precision support.

Memory extents and counts use `CATALYST_NUINT`. Text uses the corresponding Core encoding types. Native byte order, numeric layout and alignment are not assumed to be universal. CRYDPLIB's EDID field extraction uses bytes, although including its public headers requires the library's supported representations.

## Validation

### Contract Validation

The caller establishes valid readable and writable extents, non-overlapping storage where required, termination, object lifetimes, and external synchronization. Borrowed snapshot storage is read-only and remains live until released through the corresponding Crystal operation. A caller must not use a pointer after release or release a member of a captured collection individually. Display collections use Core Arrays; Crystal owns their nested text and must release it through its own operation.

### Operational Validation

The function handles genuine operational failures, including unsupported native facilities, malformed native data, insufficient buffer capacity, overflow, allocation failures, and unavailable or changing display information. Native calls need not provide all requested properties. Where a valid partial snapshot can be returned, the result identifies that partial outcome; the module reference describes unavailable fields.

## Results

Return a `CATALYST_RESULT` when an operation must distinguish warning, error, or fatal outcomes; write additional outputs through parameters. Otherwise return the single ordinary value directly or use `void` for a procedure. Ordinary absence or an empty collection is not inherently an error.

Results have four ordered bytes (status, context, operation, detail). Reference tables express them as `0xSSCCOODD` independently of native endianness. Context identifies the reporting operation, operation identifies the reporting site within that context, and detail provides additional information where defined. Dependency failures retain their applicable status and detail at the reporting boundary. See [FDEFSPEC](https://catalystui.org/specifications/languages/fdefspec/) for their representation.

## Native Availability

A compiled contract is not proof of runtime support. Display discovery depends on the target's native windowing facilities and an accessible display environment. A library must distinguish an unavailable system facility from an operation that Crystal has not yet implemented. No simulated displays or fabricated hardware descriptors are provided.

Thread requirements depend on the native API: Darwin snapshot retrieval requires the main thread, and X11 access requires caller serialization unless Xlib threading was initialized before any Xlib operation. Callers serialize release against all users of the same snapshot. Crystal does not automatically dispatch capture to another thread.

See the [CRYDPLIB reference](../api-reference/crydplib/index.md) for platform support and specific contracts.
