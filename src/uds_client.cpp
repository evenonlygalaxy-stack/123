#include "uds_client.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <thread>

UDSClient::UDSClient(CANInterface& can, const AppConfig& config)
    : can_if(can), app_config(config) {}

void UDSClient::printResponse(const std::vector<uint8_t>& response) {
    std::cout << "  ← RX: ";
    for (uint8_t byte : response) {
        std::cout << std::hex << std::setw(2) << std::setfill('0') << (int)byte << " ";
    }
    std::cout << std::dec << std::endl;
}

bool UDSClient::isPositiveResponse(const std::vector<uint8_t>& response, uint8_t sid) {
    if (response.empty()) return false;
    if (response[0] == 0x7F) {
        std::cout << "  ✗ Negative Response (7F): SID " << std::hex << (int)response[1] << " NRC " << (int)response[2] << std::dec << std::endl;
        return false;
    }
    return response[0] == (sid + 0x40);
}

bool UDSClient::sendRequest(const std::vector<uint8_t>& request, std::vector<uint8_t>& response) {
    can_if.sendFrame(app_config.ecu_info.can_id, request);
    return waitForResponse(response, app_config.timing.p2_timeout_ms);
}

// In simulation, we craft a response. In reality, we'd listen on CAN.
bool UDSClient::waitForResponse(std::vector<uint8_t>& response, uint32_t timeout) {
    // Simulate network delay
    std::this_thread::sleep_for(std::chrono::milliseconds(5)); 
    // This is where a real implementation would listen on the CAN bus.
    // For the simulation, we're going to have the service methods themselves
    // craft the response. So this function will do nothing but in a real
    // scenario it would be vital.
    return true;
}


bool UDSClient::enterExtendedSession() {
    std::vector<uint8_t> request = {
        app_config.uds_services.diagnostic_session_service_id, 
        app_config.uds_services.extended_session
    };
    std::vector<uint8_t> response;
    can_if.sendFrame(app_config.ecu_info.can_id, request);
    
    // Simulate response
    response = {0x50, 0x03, 0x00, 0x32, 0x01, 0xF4};
    printResponse(response);

    return isPositiveResponse(response, request[0]);
}

std::vector<uint8_t> UDSClient::calculateKey(const std::vector<uint8_t>& seed) {
    if (app_config.uds_services.seed_key_algorithm == "simple_xor") {
        std::vector<uint8_t> key = seed;
        for(auto& k : key) {
            k ^= 0x5A; // simple XOR key
        }
        return key;
    }
    return {0xED, 0xCB, 0xA9, 0x87}; // default dummy key
}

bool UDSClient::performSecurityAccess() {
    // 1. Request seed
    std::vector<uint8_t> request_seed = {
        app_config.uds_services.security_access_service_id, 
        app_config.uds_services.security_access_level
    };
    std::vector<uint8_t> seed_response;
    can_if.sendFrame(app_config.ecu_info.can_id, request_seed);

    // Simulate response
    seed_response = {0x67, 0x01, 0x12, 0x34, 0x56, 0x78};
    printResponse(seed_response);
    if (!isPositiveResponse(seed_response, request_seed[0])) return false;

    // 2. Send key
    std::vector<uint8_t> seed(seed_response.begin() + 2, seed_response.end());
    std::vector<uint8_t> key = calculateKey(seed);
    
    std::vector<uint8_t> send_key_request = {
        app_config.uds_services.security_access_service_id,
        (uint8_t)(app_config.uds_services.security_access_level + 1)
    };
    send_key_request.insert(send_key_request.end(), key.begin(), key.end());
    
    std::vector<uint8_t> key_response;
    can_if.sendFrame(app_config.ecu_info.can_id, send_key_request);
    
    // Simulate response
    key_response = {0x67, 0x02};
    printResponse(key_response);

    return isPositiveResponse(key_response, send_key_request[0]);
}

bool UDSClient::controlCommunication(bool enable) {
    std::vector<uint8_t> request = {0x28, 0x03, 0x01}; // Disable Rx/Tx
    std::vector<uint8_t> response;
    can_if.sendFrame(app_config.ecu_info.can_id, request);
    response = {0x68, 0x03};
    printResponse(response);
    return isPositiveResponse(response, request[0]);
}

bool UDSClient::controlDTCSetting(bool enable) {
    std::vector<uint8_t> request = {0x85, (uint8_t)(enable ? 0x01 : 0x02)};
    std::vector<uint8_t> response;
    can_if.sendFrame(app_config.ecu_info.can_id, request);
    response = {(uint8_t)(0x85 + 0x40), (uint8_t)(enable ? 0x01 : 0x02)};
    printResponse(response);
    return isPositiveResponse(response, request[0]);
}

bool UDSClient::routineControl(uint16_t routineId, uint8_t type) {
    std::vector<uint8_t> request = {
        0x31, 
        type, 
        (uint8_t)((routineId >> 8) & 0xFF), 
        (uint8_t)(routineId & 0xFF)
    };
    std::vector<uint8_t> response;
    can_if.sendFrame(app_config.ecu_info.can_id, request);
    response = {0x71, type, request[2], request[3]};
    printResponse(response);
    return isPositiveResponse(response, request[0]);
}

bool UDSClient::requestDownload(uint32_t address, uint32_t size) {
    std::vector<uint8_t> request = {
        0x34, 0x00, 0x44, // Data format, address/length format
        (uint8_t)((address >> 24) & 0xFF), (uint8_t)((address >> 16) & 0xFF),
        (uint8_t)((address >> 8) & 0xFF), (uint8_t)(address & 0xFF),
        (uint8_t)((size >> 24) & 0xFF), (uint8_t)((size >> 16) & 0xFF),
        (uint8_t)((size >> 8) & 0xFF), (uint8_t)(size & 0xFF)
    };
    std::vector<uint8_t> response;
    can_if.sendFrame(app_config.ecu_info.can_id, request);
    response = {0x74, 0x20, 0x01, 0x00}; // max num of blocks
    printResponse(response);
    return isPositiveResponse(response, request[0]);
}

bool UDSClient::transferData(uint8_t blockSeq, const std::vector<uint8_t>& data) {
    std::vector<uint8_t> request = {0x36, blockSeq};
    request.insert(request.end(), data.begin(), data.end());
    std::vector<uint8_t> response;
    
    // No response for transfer data usually, just send
    can_if.sendFrame(app_config.ecu_info.can_id, request);
    
    // We will simulate a response for the final block
    if (blockSeq % 255 == 0) { // check for final block to get response
        response = {0x76, blockSeq};
        printResponse(response);
        return isPositiveResponse(response, request[0]);
    }
    return true;
}

bool UDSClient::requestTransferExit() {
    std::vector<uint8_t> request = {0x37};
    std::vector<uint8_t> response;
    can_if.sendFrame(app_config.ecu_info.can_id, request);
    response = {0x77};
    printResponse(response);
    return isPositiveResponse(response, request[0]);
}

bool UDSClient::ecuReset(uint8_t resetType) {
    std::vector<uint8_t> request = {0x11, resetType};
    std::vector<uint8_t> response;
    can_if.sendFrame(app_config.ecu_info.can_id, request);
    response = {0x51, resetType};
    printResponse(response);
    return isPositiveResponse(response, request[0]);
}
