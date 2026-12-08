#include "crywnlib.internal.hpp"
#define GLFW_EXPOSE_NATIVE_COCOA
#include <GLFW/glfw3native.h>

using namespace catalyst;

RESULT crywn_native_handle(GLFWwindow* window, NINT* output) {
    id handle = glfwGetCocoaWindow(window);
    if (!handle) return crywn_glfw_error(0x32, 0x01, glfwGetError(0));
    *output = (NINT) handle;
    return RESULT(STATUS_CODE_SUCCESS, 0x32, 0x02, 0);
}
