#ifndef CONTROL_SYSTEM_H
#define CONTROL_SYSTEM_H

#include <cstdint>
#include <string>

#include "vendor/json.hpp"

class ControlSystem {
public:
    using Json = nlohmann::json;

    enum class DriveMode { ECO, NORMAL, SPORT, CUSTOM };

    enum class PowerMode { IDLE, DRIVE, REGEN, CHARGING };

    struct VehicleState {
        float vehicleSpeed;
        float acceleratorPedal;
        float brakePedal;
        DriveMode driveMode;
        PowerMode powerMode;
        bool ready;
        bool fault;
    };

    struct PowerDistribution {
        float batteryPower;
        float motorPower;
        float auxiliaryPower;
        float totalPower;
    };

    ControlSystem();
    ~ControlSystem();

    bool initialize(const Json& config);
    bool update();

    void setDriveMode(DriveMode mode);
    void setAcceleratorPedal(float position);
    void setBrakePedal(float position);

    DriveMode getDriveMode() const { return vehicleState.driveMode; }
    PowerMode getPowerMode() const { return vehicleState.powerMode; }
    float getVehicleSpeed() const { return vehicleState.vehicleSpeed; }
    bool isReady() const { return vehicleState.ready; }
    bool hasFault() const { return vehicleState.fault; }

    PowerDistribution getPowerDistribution() const { return powerDist; }
    void updateMeasuredPower(float batteryPower, float motorPower, float auxiliaryPower);

    float calculateTargetTorque(float batterySOC, float motorTemp);
    float calculateTargetSpeed(float motorSpeed);

    bool performSelfTest();
    std::string getStatusReport() const;

private:
    VehicleState vehicleState;
    PowerDistribution powerDist;
    float maxVehicleSpeed;
    float torqueLimit;
    float powerLimit;
    float auxiliaryBasePower;

    void applyConfiguration(const Json& config);
    void updateVehicleSpeed();
    void updatePowerMode();
    void distributePower();
    bool checkSafety() const;
    float getDriveModeMultiplier() const;
};

#endif
