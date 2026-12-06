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
