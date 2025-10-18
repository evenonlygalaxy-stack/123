#ifndef BATTERY_SYSTEM_H
#define BATTERY_SYSTEM_H

#include <cstdint>
#include <string>
#include <vector>

#include "vendor/json.hpp"

class BatterySystem {
public:
    using Json = nlohmann::json;

    struct BatteryCell {
        float voltage;
        float temperature;
        uint8_t health;
    };

    struct BatteryPack {
        std::vector<BatteryCell> cells;
        float totalVoltage;
        float totalCurrent;
        float stateOfCharge;
        float stateOfHealth;
        float temperature;
        float power;
    };

    enum class ChargeStatus {
        IDLE,
        CHARGING,
        DISCHARGING,
        FAULT
    };

    BatterySystem();
    ~BatterySystem();

    bool initialize(const Json& config);
    bool update();

    float getStateOfCharge() const { return batteryPack.stateOfCharge; }
    float getStateOfHealth() const { return batteryPack.stateOfHealth; }
    float getTotalVoltage() const { return batteryPack.totalVoltage; }
    float getTotalCurrent() const { return batteryPack.totalCurrent; }
    float getTemperature() const { return batteryPack.temperature; }
    float getPower() const { return batteryPack.power; }
    float getNominalCapacity() const { return nominalCapacity; }
    ChargeStatus getChargeStatus() const { return chargeStatus; }

    void setChargingCurrent(float current);

    bool performSelfTest();
    bool performCellBalancing();
    std::string getStatusReport() const;

private:
    BatteryPack batteryPack;
    ChargeStatus chargeStatus;
    int cellCount;
    float maxVoltage;
    float minVoltage;
    float maxTemperature;
    float nominalCapacity;
    float nominalCellVoltage;
    float auxiliaryLoad;

    void applyConfiguration(const Json& config);
    void initializeCells();
    void updateCellVoltages();
    void updateTemperatures();
    void calculatePower();
    void updateStateOfHealth();
    bool checkSafety() const;
};

#endif
