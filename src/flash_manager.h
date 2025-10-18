#ifndef FLASH_MANAGER_H
#define FLASH_MANAGER_H

#include "config_parser.h"
#include "uds_client.h"
#include <string>
#include <vector>

class FlashManager {
public:
    FlashManager();
    bool loadConfiguration(const std::string& configFile);
    bool executeFlash();

private:
    bool validateFirmware();
    bool performFlashSequence();
    void displayProgress(int current, int total);

    AppConfig config;
    std::vector<uint8_t> firmwareData;
    CANInterface can;
    UDSClient* udsClient; // Using a pointer to allow initialization after config load
};

#endif // FLASH_MANAGER_H
