#include "crywnlib.internal.hpp"
#if CRYWNLIB_GLFW_X11
    #define GLFW_EXPOSE_NATIVE_X11
#endif
#if CRYWNLIB_GLFW_WAYLAND
    #define GLFW_EXPOSE_NATIVE_WAYLAND
#endif
#include <GLFW/glfw3native.h>

using namespace catalyst;

RESULT crywn_native_handle(GLFWwindow* window, NINT* output) {
    switch (glfwGetPlatform()) {
#if CRYWNLIB_GLFW_X11
        case GLFW_PLATFORM_X11:
            *output = (NINT) glfwGetX11Window(window);
            break;
#endif
#if CRYWNLIB_GLFW_WAYLAND
        case GLFW_PLATFORM_WAYLAND:
            *output = (NINT) glfwGetWaylandWindow(window);
            break;
#endif
        default:
            return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, 0x32, 0x01, 0);
    }
    if (!*output) return crywn_glfw_error(0x32, 0x02, glfwGetError(0));
    return RESULT(STATUS_CODE_SUCCESS, 0x32, 0x03, 0);
}
