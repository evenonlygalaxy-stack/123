#include "flash_manager.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <chrono>

FlashManager::FlashManager() : udsClient(nullptr) {}

bool FlashManager::loadConfiguration(const std::string& configFile) {
    ConfigParser parser;
    std::cout << "[INFO] Loading configuration from: " << configFile << std::endl;
    if (!parser.parse(configFile, config)) {
        return false;
    }

    std::cout << "[INFO] Target ECU: " << config.ecu_info.name 
              << " (0x" << std::hex << config.ecu_info.can_id 
              << " -> 0x" << config.ecu_info.response_id << std::dec << ")" << std::endl;
    
    can.initialize(CANInterface::SIMULATION);
    udsClient = new UDSClient(can, config);

    return validateFirmware();
}

bool FlashManager::validateFirmware() {
    std::ifstream fw_file(config.flash_config.firmware_file, std::ios::binary);
    if (!fw_file) {
        std::cerr << "[ERROR] Could not open firmware file: " << config.flash_config.firmware_file << std::endl;
        return false;
    }

    firmwareData = std::vector<uint8_t>((std::istreambuf_iterator<char>(fw_file)), std::istreambuf_iterator<char>());
    
    std::cout << "[INFO] Firmware file: " << config.flash_config.firmware_file 
              << " (" << firmwareData.size() / 1024.0 << " KB)" << std::endl;

    if (firmwareData.size() > config.flash_config.memory_size) {
        std::cerr << "[ERROR] Firmware size (" << firmwareData.size() 
                  << " B) exceeds memory size (" << config.flash_config.memory_size << " B)." << std::endl;
        return false;
    }

    return true;
}

void FlashManager::displayProgress(int current, int total) {
    const int barWidth = 50;
    float progress = (float)current / total;
    int pos = barWidth * progress;

    std::cout << "  Progress: [";
    for (int i = 0; i < barWidth; ++i) {
        if (i < pos) std::cout << "█";
        else std::cout << " ";
    }
    std::cout << "] " << int(progress * 100.0) << "% (" << current << "/" << total << " blocks)\r";
    std::cout.flush();
}


bool FlashManager::performFlashSequence() {
    auto step = [this](int step_num, int total_steps, const std::string& desc, auto func) {
        std::cout << "\n[STEP " << step_num << "/" << total_steps << "] " << desc << std::endl;
        if (!func()) {
            std::cerr << "\n[ERROR] Step " << step_num << " failed." << std::endl;
            return false;
        }
        std::cout << "  ✓ Success" << std::endl;
        return true;
    };

    if (!step(1, 10, "Enter Extended Diagnostic Session", [&]() { return udsClient->enterExtendedSession(); })) return false;
    if (!step(2, 10, "Security Access", [&]() { return udsClient->performSecurityAccess(); })) return false;
    if (!step(3, 10, "Communication Control (Disable)", [&]() { return udsClient->controlCommunication(false); })) return false;
    if (!step(4, 10, "Control DTC Setting (Disable)", [&]() { return udsClient->controlDTCSetting(false); })) return false;
    if (!step(5, 10, "Routine Control - Erase Memory", [&]() { return udsClient->routineControl(config.uds_services.erase_routine_id, 0x01); })) return false;
    if (!step(6, 10, "Request Download", [&]() { return udsClient->requestDownload(config.flash_config.memory_address, firmwareData.size()); })) return false;
    
    // Step 7: Transfer Data
    std::cout << "\n[STEP 7/10] Transfer Data" << std::endl;
    uint8_t blockSeq = 1;
    size_t bytesSent = 0;
    int totalBlocks = (firmwareData.size() + config.flash_config.block_size - 1) / config.flash_config.block_size;
    
    while(bytesSent < firmwareData.size()) {
        size_t chunkSize = std::min((size_t)config.flash_config.block_size, firmwareData.size() - bytesSent);
        std::vector<uint8_t> block(firmwareData.begin() + bytesSent, firmwareData.begin() + bytesSent + chunkSize);

        if(!udsClient->transferData(blockSeq, block)) {
            std::cerr << "\n[ERROR] Data transfer failed at block " << (int)blockSeq << std::endl;
            return false;
        }

        bytesSent += chunkSize;
        blockSeq = (blockSeq + 1) % 256;
        if(blockSeq == 0) blockSeq = 1;

        displayProgress(bytesSent / config.flash_config.block_size, totalBlocks);
    }
    std::cout << "\n  ✓ Success" << std::endl;

    if (!step(8, 10, "Request Transfer Exit", [&]() { return udsClient->requestTransferExit(); })) return false;
    if (!step(9, 10, "Routine Control - Checksum", [&]() { return udsClient->routineControl(config.uds_services.checksum_routine_id, 0x01); })) return false;
    if (!step(10, 10, "ECU Reset", [&]() { return udsClient->ecuReset(0x01); })) return false;

    return true;
}

bool FlashManager::executeFlash() {
    if (!udsClient) {
        std::cerr << "[ERROR] Configuration not loaded." << std::endl;
        return false;
    }

    std::cout << "[INFO] Starting flash procedure..." << std::endl;
    auto startTime = std::chrono::high_resolution_clock::now();

    bool success = performFlashSequence();

    auto endTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = endTime - startTime;

    if (success) {
        std::cout << "\n[INFO] Flash completed successfully!" << std::endl;
    } else {
        std::cout << "\n[INFO] Flash procedure failed." << std::endl;
    }

    std::cout << "[INFO] Total time: " << std::fixed << std::setprecision(2) << elapsed.count() << " seconds" << std::endl;
    
    delete udsClient;
    udsClient = nullptr;
    return success;
}
