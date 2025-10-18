#ifndef MOTOR_SYSTEM_H
#define MOTOR_SYSTEM_H

#include <cstdint>
#include <string>

#include "vendor/json.hpp"

class MotorSystem {
public:
    using Json = nlohmann::json;

    enum class MotorType { PMSM, ACIM, BLDC };

    enum class MotorStatus { STOPPED, RUNNING, REGENERATING, FAULT };

    struct MotorParameters {
        float speed;
        float torque;
        float power;
        float temperature;
        float efficiency;
        float voltage;
        float current;
    };

    MotorSystem();
    ~MotorSystem();

    bool initialize(const Json& config);
    bool update();

    void setTargetTorque(float torque);
    void setTargetSpeed(float speed);
    void enableRegenerativeBraking(bool enable);

    float getSpeed() const { return params.speed; }
    float getTorque() const { return params.torque; }
    float getPower() const { return params.power; }
    float getTemperature() const { return params.temperature; }
    float getEfficiency() const { return params.efficiency; }
    MotorStatus getStatus() const { return status; }

    bool performSelfTest();
    std::string getStatusReport() const;

private:
    MotorParameters params;
    MotorType motorType;
    MotorStatus status;
    float targetTorque;
    float targetSpeed;
    float maxSpeed;
    float maxTorque;
    float maxPower;
    float maxTemperature;
    bool regenBrakingEnabled;

    void applyConfiguration(const Json& config);
    void updateSpeed();
    void updateTorque();
    void updatePower();
    void updateTemperature();
    void calculateEfficiency();
    bool checkSafety() const;
};

#endif
