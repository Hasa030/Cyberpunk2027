#include "cp2027/core/application.hpp"
#include <SDL.h>

int main(int argc, char* argv[]) {
    (void)argc; (void)argv;
    cp2027::core::Application app;
    app.run();
    return 0;
}
