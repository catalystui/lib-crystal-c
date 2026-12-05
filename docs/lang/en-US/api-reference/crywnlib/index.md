# CRYWNLIB

**Headers:** `crywnlib.h`, `crywnlib.hpp`\
**C++ namespace:** `catalyst::window`\
**Library:** `crywn_sdl3` or `crywn_glfw3`\
**Dependencies:** CATALYST, CATTRLIB, CATMMLIB, CRYDPLIB, private SDL 3.4.20 or GLFW 3.4

The [original window contract](../index.md) remains the design baseline. Draft backend builds do not establish full conformance to that contract.

On supported desktop platforms SDL3 builds by default. Link either `Catalyst::crywn_sdl3_static` or `Catalyst::crywn_sdl3_shared`. Disable this variant with `-DCATALYST_CRYSTAL_BUILD_SDL3_WINDOW=OFF`.

GLFW3 also builds by default on supported desktops. Link either `Catalyst::crywn_glfw3_static` or `Catalyst::crywn_glfw3_shared`. Disable this variant with `-DCATALYST_CRYSTAL_BUILD_GLFW3_WINDOW=OFF`. Choose one backend when linking an application.

The desktop backends use the same window-state snapshot, synchronized by the [Core mutex draft](https://github.com/catalystui/lib-core-c/pull/3). A parent-provided or installed Core must include that API. Scalar reads do not call the platform backend or dispatch to the host thread. Host-thread `wait` is implemented; waiting from another thread still requires a Core notification primitive.
