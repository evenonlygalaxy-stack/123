#include "can_interface.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <thread>

// A simple logger
void log(const std::string& level, const std::string& msg) {
    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);
    std::cout << "[" << level << "] "
              << std::put_time(std::localtime(&in_time_t), "%Y-%m-%d %X")
              << ": " << msg << std::endl;
}

bool CANInterface::initialize(Mode mode) {
    currentMode = mode;
    if (currentMode == SIMULATION) {
        log("INFO", "CAN Interface initialized in SIMULATION mode.");
    } else {
        log("WARN", "REAL_CAN mode is not implemented yet.");
    }
    return true;
}

bool CANInterface::sendFrame(uint32_t canId, const std::vector<uint8_t>& data) {
    if (currentMode == SIMULATION) {
        std::cout << "  → TX (CAN ID: 0x" << std::hex << canId << "): ";
        for (uint8_t byte : data) {
            std::cout << std::hex << std::setw(2) << std::setfill('0') << (int)byte << " ";
        }
        std::cout << std::dec << std::endl;
        return true;
    }
    // Real CAN implementation would go here
    return false;
}

bool CANInterface::receiveFrame(uint32_t& canId, std::vector<uint8_t>& data, uint32_t timeout) {
    if (currentMode == SIMULATION) {
        // In simulation, we don't actually receive. We just pretend to.
        // The UDSClient will handle responses. This is just a placeholder.
        std::this_thread::sleep_for(std::chrono::milliseconds(10)); // Simulate delay
        return true;
    }
    // Real CAN implementation would go here
    return false;
}
