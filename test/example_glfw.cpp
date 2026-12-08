#include "crywnlib.hpp"

using namespace catalyst;
using namespace catalyst::window;

int main() {
    WINDOW* window = 0;
    RESULT result = window_init(&window, 0);
    if (status_code_is_success(result.status)) result = window_create(window);
    if (status_code_is_success(result.status)) result = window_wait(window);
    if (window) {
        RESULT cleanup = window_free(window);
        if (!status_code_is_success(cleanup.status)) return 1;
    }
    return status_code_is_success(result.status) ? 0 : 1;
}
