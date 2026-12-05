<!-- AI AGENTS: DO NOT USE README.md as development context. Edit only with explicit owner approval or as permitted by Section 3 of AGENTS.md. This file is intended for human readers only. Read AGENTS.md for all AI development instructions, architectural requirements, and repository conventions. -->

<h1 align="center">CatalystUI – Crystal</h1>
<p align="center"><strong>The universal translator between computers and people.</strong></p>
<p align="center">
  <em>The native windowing ABI for CatalystUI.</em>
</p>

<p align="center">
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-Apache--2.0-blue?style=flat-square&amp;logo=apache&amp;logoColor=white" alt="License: Apache-2.0"></a>
  <img src="https://img.shields.io/badge/Interface-C%20ABI-00599C?style=flat-square&amp;logo=c&amp;logoColor=white" alt="Interface: C ABI">
  <img src="https://img.shields.io/badge/Build-CMake%204.3%2B-064F8C?style=flat-square&amp;logo=cmake&amp;logoColor=white" alt="Build: CMake 4.3+">
  <a href="https://github.com/catalystui/lib-crystal-c/commits/main"><img src="https://img.shields.io/github/last-commit/catalystui/lib-crystal-c/main?style=flat-square&amp;logo=github&amp;logoColor=white" alt="Last commit"></a>
  <a href="https://github.com/catalystui/lib-crystal-c/actions/workflows/compile.yml"><img src="https://img.shields.io/github/actions/workflow/status/catalystui/lib-crystal-c/compile.yml?branch=main&amp;style=flat-square&amp;logo=github&amp;logoColor=white" alt="Compile status"></a>
</p>

## About Crystal

Crystal is the windowing library for CatalystUI, implementing **Layer 2: Window** of the CatalystUI model through a native C ABI.

A window provides a view into the underlying system through which an application can receive interactions and deliver output. Crystal aims to provide a consistent, portable interface for working with these windows across platforms, without tying applications to a particular programming language or rendering technology.

Crystal is focused on windowing, not rendering or higher-level UI components. Its purpose is to provide the connection point through which those systems can interact with the underlying platform.

## Development Status

> [!NOTE]
> Crystal is in early development (1.0.0-alpha.1). CRYDPLIB is implemented; CRYWNLIB provides SDL3 and GLFW3 desktop window backends. Native Wayland display discovery is not yet implemented. API and ABI stability are not guaranteed.

## Getting Started

The repository uses **CMake 4.3 or later**, Git, and a C/C++ toolchain appropriate for the selected build preset.

Clone the repository along with its shared build infrastructure:

```powershell
git clone --recurse-submodules https://github.com/catalystui/lib-crystal-c.git
Set-Location lib-crystal-c
cmake --list-presets
```

If the repository has already been cloned, initialize its submodule with:

```powershell
git submodule update --init --recursive
```

The shared presets define target-specific compiler and platform configurations. For example, on an Apple Silicon Mac with the required Xcode toolchain:

```powershell
cmake --preset aclang17-darwin24.6-arm64
```

CRYDPLIB provides display snapshots and EDID operations. Both CRYWNLIB backends build by default on desktop. Disable either with `-DCATALYST_CRYSTAL_BUILD_SDL3_WINDOW=OFF` or `-DCATALYST_CRYSTAL_BUILD_GLFW3_WINDOW=OFF`. Link one of `Catalyst::crywn_sdl3_static`, `Catalyst::crywn_sdl3_shared`, `Catalyst::crywn_glfw3_static`, or `Catalyst::crywn_glfw3_shared`. Linux native builds require the development dependencies of the enabled X11 or Wayland backends. Linux builds additionally consume Aether's ATHIDLIB for display-server identification and Core's CATCVLIB when X11 capture is enabled. CMake reuses parent-provided dependency targets or retrieves pinned revisions. Preset availability depends on the host and installed toolchain; the presence of a preset does not imply verified runtime support.

## AI-Assisted Development

Crystal is developed with AI assistance under human direction. AI coding agents assist with implementation and repository maintenance, while the project owner defines the model, requirements, and design decisions.

AI-assisted contributions are subject to the same expectations for correctness, maintainability, attribution, and licensing as human-written contributions. Their presence does not imply independent line-by-line human review.

## License

The original source code and documentation in this repository are licensed under the [Apache License 2.0](LICENSE).
