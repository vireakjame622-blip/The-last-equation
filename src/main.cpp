#include "app/GameApp.hpp"

#include <cstring>
#include <string>

int main(int argc, char** argv) {
    bool smokeTest = false;
    std::string screenshotDir;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--smoke-test") == 0) {
            smokeTest = true;
        } else if (std::strcmp(argv[i], "--screenshots") == 0 && i + 1 < argc) {
            screenshotDir = argv[++i];
        }
    }
    eyes::GameApp app;
    return app.Run(smokeTest, screenshotDir);
}

