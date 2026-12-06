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

#if defined(CRYWNLIB_GLFW_OPENGL_APPLE_SILICON)
void crywn_glfw_cocoa_hint_opengl() {
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
}
#endif
