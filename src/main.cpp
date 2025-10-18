#include "flash_manager.h"
#include <iostream>

int main(int argc, char* argv[]) {
    std::string configFile = "config/flash_config.json";
    if (argc > 1) {
        configFile = argv[1];
    }

    FlashManager flashManager;
    if (!flashManager.loadConfiguration(configFile)) {
        return 1;
    }

    if (!flashManager.executeFlash()) {
        return 1;
    }

    return 0;
}
