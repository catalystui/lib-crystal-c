#ifndef CRYWNLIB_INTERNAL_HPP
#define CRYWNLIB_INTERNAL_HPP
#include "crywnlib.h"
#include "catalyst.hpp"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

/** Map a GLFW error into the reporting method and operation. */
catalyst::RESULT crywn_glfw_error(catalyst::BYTE context, catalyst::BYTE operation, int error);

/** Return the native window handle for a live window on its owner thread. */
catalyst::RESULT crywn_native_handle(GLFWwindow* window, catalyst::NINT* output);

#endif /* CRYWNLIB_INTERNAL_HPP */
