<div style="text-align:center;padding:1.4rem 0.65rem 1.15rem;margin-bottom:1.2rem;border-bottom:1px solid color-mix(in srgb, currentColor 15%, transparent);">

# Crystal

<p style="font-size:1.22em;font-weight:600;line-height:1.4;margin:0.75rem 0 0.35rem;">The universal translator between computers and people.</p>
<p style="font-style:italic;opacity:0.85;margin:0 0 1.2rem;">The native windowing ABI for CatalystUI.</p>

<div style="display:flex;flex-wrap:wrap;justify-content:center;align-items:center;gap:0.4rem;margin:0.4rem auto 1.2rem;">
<a href="https://github.com/catalystui/lib-crystal-c/blob/main/LICENSE"><img style="display:block;width:auto;height:20px;max-width:100% !important;padding:0 !important;margin:0;" src="https://img.shields.io/badge/License-Apache--2.0-blue?style=flat-square&amp;logo=apache&amp;logoColor=white" alt="License: Apache-2.0"></a>
<img style="display:block;width:auto;height:20px;max-width:100% !important;padding:0 !important;margin:0;" src="https://img.shields.io/badge/Interface-C%20ABI-00599C?style=flat-square&amp;logo=c&amp;logoColor=white" alt="Interface: C ABI">
<img style="display:block;width:auto;height:20px;max-width:100% !important;padding:0 !important;margin:0;" src="https://img.shields.io/badge/Build-CMake%204.3%2B-064F8C?style=flat-square&amp;logo=cmake&amp;logoColor=white" alt="Build: CMake 4.3+">
<a href="https://github.com/catalystui/lib-crystal-c/commits/main"><img style="display:block;width:auto;height:20px;max-width:100% !important;padding:0 !important;margin:0;" src="https://img.shields.io/github/last-commit/catalystui/lib-crystal-c/main?style=flat-square&amp;logo=github&amp;logoColor=white" alt="Last commit"></a>
<a href="https://github.com/catalystui/lib-crystal-c/actions/workflows/compile.yml"><img style="display:block;width:auto;height:20px;max-width:100% !important;padding:0 !important;margin:0;" src="https://img.shields.io/github/actions/workflow/status/catalystui/lib-crystal-c/compile.yml?branch=main&amp;style=flat-square&amp;logo=github&amp;logoColor=white" alt="Compile status"></a>
</div>

<div style="display:flex;flex-wrap:wrap;justify-content:center;align-items:center;gap:0.5rem 1.35rem;font-weight:600;margin:0.5rem 0 0.2rem;">

[View source on GitHub](https://github.com/catalystui/lib-crystal-c)

[Understand the design](assumptions/index.md)

[API Reference](api-reference/index.md)


</div>
</div>

Crystal implements Layer 2: Window of the CatalystUI model. It exposes portable windowing and system interaction contracts using Core's foundational representations. CRYDPLIB provides display discovery and EDID operations without depending on a windowing toolkit. Rendering and higher-level UI components belong to other layers.

> [!NOTE]
> Crystal is in early development (1.0.0-alpha.1). CRYDPLIB is implemented; CRYWNLIB provides SDL3 and GLFW3 desktop window backends. Native Wayland display discovery is not yet implemented. API and ABI stability are not guaranteed.

## Libraries

<div style="display:flex;flex-wrap:wrap;gap:0.85rem;margin:0.8rem 0 1rem;">
<div style="flex:1 1 calc(50% - 0.5rem);min-width:min(100%, 15rem);box-sizing:border-box;padding:1.2rem;border:1px solid color-mix(in srgb, currentColor 19%, transparent);border-radius:12px;background:color-mix(in srgb, currentColor 3%, transparent);display:flex;flex-direction:column;align-items:center;text-align:center;">
<svg aria-hidden="true" width="28" height="28" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round" style="display:block;width:32px;height:32px;margin:0.15rem auto 0.8rem;opacity:0.9;"><rect x="3" y="3" width="18" height="13" rx="2"/><path d="M12 16v5M8 21h8"/></svg>

**[CRYDPLIB](api-reference/crydplib/index.md)**

<p style="margin:0 0 0.85rem;max-width:20rem;">Capture display snapshots and retrieve native EDID and its fields.</p>
<small style="opacity:0.8;margin-top:auto;">Link: <code>crydp</code></small>
</div>
<div style="flex:1 1 calc(50% - 0.5rem);min-width:min(100%, 15rem);box-sizing:border-box;padding:1.2rem;border:1px solid color-mix(in srgb, currentColor 19%, transparent);border-radius:12px;text-align:center;">

**[CRYWNLIB](api-reference/crywnlib/index.md)**

Create, observe, and close desktop windows through the SDL3 or GLFW3 backend.

Link: `crywn_sdl3` or `crywn_glfw3`
</div>
</div>

## Getting Started

You'll need Git, **CMake 4.3 or later**, and a C/C++ toolchain for your target.

Clone Crystal and list the available build presets:

```powershell
git clone --recurse-submodules https://github.com/catalystui/lib-crystal-c.git
Set-Location lib-crystal-c
cmake --list-presets
```

For example, on an Apple Silicon Mac with the required Xcode toolchain:

```powershell
cmake --preset aclang17-darwin24.6-arm64
cmake --build --preset aclang17-darwin24.6-arm64-release
```

Already cloned? Run `git submodule update --init --recursive` to initialize the shared build infrastructure. CMake retrieves pinned Core and, on Linux, Aether revisions automatically when their targets have not been provided by the parent project. Presets depend on the installed toolchain and do not guarantee runtime support.

The [compile workflow](https://github.com/catalystui/lib-crystal-c/actions/workflows/compile.yml) provides the repository's configured build checks.

### Catalyst dependencies

Crystal uses the same Core dependency conventions as Aether: parent-provided targets take precedence, otherwise CMake retrieves the pinned revision using `FetchContent`. To develop against an existing Core checkout, initialize its `cmake` submodule and configure Crystal with:

```powershell
cmake --preset aclang17-darwin24.6-arm64 "-DFETCHCONTENT_SOURCE_DIR_CATALYST-CORE=$((Resolve-Path ../lib-core-c).Path)"
```

Alternatively, select an installed Core package for a compatible target, configuration, and toolchain:

```powershell
cmake --preset aclang17-darwin24.6-arm64 -DCATALYST_CRYSTAL_USE_INSTALLED_CORE=ON -DCMAKE_PREFIX_PATH="/path/to/core/package"
```

The shared `CATALYST_CORE_REVISION` cache variable allows a consuming project to select one source revision throughout its build graph. CRYDPLIB links the matching Core allocation and text encoding libraries, plus CATCVLIB when X11 capture is compiled. On Linux it also links ATHIDLIB for display-server identification. Aether reuses the same Core targets; `CATALYST_AETHER_REVISION` selects its source revision. Parent-provided `Catalyst::athid_static` and `Catalyst::athid_shared` take precedence over fetching Aether. CRYDPLIB does not depend on GLFW or SDL. Both pinned backends build by default on desktop. Disable either with `-DCATALYST_CRYSTAL_BUILD_SDL3_WINDOW=OFF` or `-DCATALYST_CRYSTAL_BUILD_GLFW3_WINDOW=OFF`. The variants expose the same API; link exactly one. Linux native builds require the development dependencies of the enabled X11 or Wayland backends.

### Consuming Crystal

| Module | Static | Shared |
| --- | --- | --- |
| CRYDPLIB | `Catalyst::crydp_static` | `Catalyst::crydp_shared` |
| CRYWNLIB (SDL3) | `Catalyst::crywn_sdl3_static` | `Catalyst::crywn_sdl3_shared` |
| CRYWNLIB (GLFW3) | `Catalyst::crywn_glfw3_static` | `Catalyst::crywn_glfw3_shared` |

When Crystal is added as a source dependency, these targets propagate the public include directory, Core's target configuration, and shared-library import definitions. Choose a consistent static or shared dependency chain.

```cmake
target_link_libraries(my_application PRIVATE Catalyst::crydp_static)
```

On Linux, ATHIDLIB selects the display server at runtime. X11 capture requires X11 and XRandR development libraries at configuration time and an accessible X11 connection at runtime. Wayland and X11 without the build-time backend report not implemented; headless or unidentified sessions report not found, and unsupported servers report system not supported. Raw DRM EDID retrieval remains available independently. macOS uses AppKit, CoreGraphics, CoreFoundation, and IOKit; Windows uses native monitor and device APIs.

### Verification

Standalone builds enable `CATALYST_CRYSTAL_BUILD_TESTS` by default. Nested builds can enable it explicitly. The build produces `test_crydplib` in the target's runtime output directory. Run it from that directory (on Windows use the `.exe` extension):

```powershell
./test_crydplib
```

The verification program can accept a Linux DRM connector directory as an argument. Hardware-dependent operations may be unavailable even when the portable EDID field extraction checks succeed.

## AI-Assisted Development

Crystal is developed with AI assistance under human direction. The owner defines the model, requirements, and design decisions. All contributions follow the same correctness, maintainability, attribution, and licensing expectations; AI-assisted code is not necessarily reviewed independently line by line.

## License

Crystal is licensed under the [Apache License 2.0](https://github.com/catalystui/lib-crystal-c/blob/main/LICENSE).
