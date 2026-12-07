#include "app/Game.hpp"

#include <cstring>

int main(int argc, char** argv) {
    bool smokeTest = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--smoke-test") == 0) {
            smokeTest = true;
        }
    }
    tle::Game game;
    return game.Run(smokeTest);
}
