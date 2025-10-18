#ifndef UDS_CLIENT_H
#define UDS_CLIENT_H

#include "can_interface.h"
#include "config_parser.h"
#include <vector>
#include <cstdint>

class UDSClient {
public:
    UDSClient(CANInterface& can, const AppConfig& config);

    bool enterExtendedSession();
    bool performSecurityAccess();
    bool controlCommunication(bool enable);
    bool controlDTCSetting(bool enable);
    bool routineControl(uint16_t routineId, uint8_t type);
    bool requestDownload(uint32_t address, uint32_t size);
    bool transferData(uint8_t blockSeq, const std::vector<uint8_t>& data);
    bool requestTransferExit();
    bool ecuReset(uint8_t resetType);

private:
    bool sendRequest(const std::vector<uint8_t>& request, std::vector<uint8_t>& response);
    bool waitForResponse(std::vector<uint8_t>& response, uint32_t timeout);
    void printResponse(const std::vector<uint8_t>& response);
    bool isPositiveResponse(const std::vector<uint8_t>& response, uint8_t sid);
    
    std::vector<uint8_t> calculateKey(const std::vector<uint8_t>& seed);

    CANInterface& can_if;
    const AppConfig& app_config;
};

#endif // UDS_CLIENT_H
