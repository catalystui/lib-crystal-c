#include "../crywnlib.internal.hpp"
#include <CoreGraphics/CoreGraphics.h>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#define GLFW_EXPOSE_NATIVE_COCOA
#define GLFW_NATIVE_INCLUDE_NONE
#include <GLFW/glfw3native.h>

using namespace catalyst;

NINT crywn_glfw_cocoa_window(GLFWwindow* window) {
    return (NINT) glfwGetCocoaWindow(window);
}

CATALYST_BOOL crywn_glfw_cocoa_monitor_get_pixel_size(GLFWmonitor* monitor, UINT* width, UINT* height) {
    CGDirectDisplayID display = glfwGetCocoaMonitor(monitor);
    if (!display) return CATALYST_FALSE;
    CGDisplayModeRef mode = CGDisplayCopyDisplayMode(display);
    if (mode == 0) return CATALYST_FALSE;
    size_t pixel_width = CGDisplayModeGetPixelWidth(mode);
    size_t pixel_height = CGDisplayModeGetPixelHeight(mode);
    CGDisplayModeRelease(mode);
    if (!pixel_width || !pixel_height || pixel_width > CATALYST_UINT_MAX || pixel_height > CATALYST_UINT_MAX) return CATALYST_FALSE;
    *width = (UINT) pixel_width;
    *height = (UINT) pixel_height;
    return CATALYST_TRUE;
}

#if defined(CRYWNLIB_GLFW_OPENGL_APPLE_SILICON)
void crywn_glfw_cocoa_hint_opengl() {
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
}
#endif
