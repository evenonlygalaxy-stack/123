#ifndef CAN_INTERFACE_H
#define CAN_INTERFACE_H

#include <cstdint>
#include <vector>

class CANInterface {
public:
    enum Mode { SIMULATION, REAL_CAN };

    bool initialize(Mode mode = SIMULATION);
    bool sendFrame(uint32_t canId, const std::vector<uint8_t>& data);
    bool receiveFrame(uint32_t& canId, std::vector<uint8_t>& data, uint32_t timeout);

private:
    Mode currentMode;
};

#endif // CAN_INTERFACE_H
