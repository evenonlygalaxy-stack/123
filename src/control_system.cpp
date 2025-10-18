#include "control_system.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

ControlSystem::ControlSystem()
    : maxVehicleSpeed(200.0f),
      torqueLimit(500.0f),
      powerLimit(120.0f),
      auxiliaryBasePower(2.0f) {
    vehicleState.vehicleSpeed = 0.0f;
    vehicleState.acceleratorPedal = 0.0f;
    vehicleState.brakePedal = 0.0f;
    vehicleState.driveMode = DriveMode::NORMAL;
    vehicleState.powerMode = PowerMode::IDLE;
    vehicleState.ready = false;
    vehicleState.fault = false;

    powerDist.batteryPower = 0.0f;
    powerDist.motorPower = 0.0f;
    powerDist.auxiliaryPower = auxiliaryBasePower;
    powerDist.totalPower = 0.0f;
}

ControlSystem::~ControlSystem() = default;

void ControlSystem::applyConfiguration(const Json& config) {
    if (!config.contains("control")) {
        return;
    }
    const auto& ctrlCfg = config["control"];
    maxVehicleSpeed = ctrlCfg.value("max_vehicle_speed", maxVehicleSpeed);
    torqueLimit = ctrlCfg.value("torque_limit", torqueLimit);
    powerLimit = ctrlCfg.value("power_limit", powerLimit);
    auxiliaryBasePower = ctrlCfg.value("auxiliary_power", auxiliaryBasePower);
}

bool ControlSystem::initialize(const Json& config) {
    applyConfiguration(config);
    vehicleState.ready = true;
    vehicleState.fault = false;
    vehicleState.vehicleSpeed = 0.0f;
    vehicleState.powerMode = PowerMode::IDLE;
    powerDist.batteryPower = 0.0f;
    powerDist.motorPower = 0.0f;
    powerDist.auxiliaryPower = auxiliaryBasePower;
    powerDist.totalPower = 0.0f;
    return true;
}

bool ControlSystem::update() {
    updateVehicleSpeed();
    updatePowerMode();
    distributePower();
    bool safe = checkSafety();
    vehicleState.fault = !safe;
    return safe;
}

void ControlSystem::setDriveMode(DriveMode mode) {
    vehicleState.driveMode = mode;
}

void ControlSystem::setAcceleratorPedal(float position) {
    vehicleState.acceleratorPedal = std::clamp(position, 0.0f, 1.0f);
}

void ControlSystem::setBrakePedal(float position) {
    vehicleState.brakePedal = std::clamp(position, 0.0f, 1.0f);
}

float ControlSystem::calculateTargetTorque(float batterySOC, float motorTemp) {
    float socFactor = std::clamp(batterySOC / 100.0f, 0.2f, 1.0f);
    float tempPenalty = std::clamp((motorTemp - 40.0f) / 80.0f, 0.0f, 0.6f);
    float modeFactor = getDriveModeMultiplier();

    float demand = vehicleState.acceleratorPedal * torqueLimit * modeFactor;
    float available = torqueLimit * socFactor * (1.0f - tempPenalty);
    float target = std::min(demand, available);

    if (vehicleState.powerMode == PowerMode::REGEN) {
        float regenDemand = vehicleState.brakePedal * torqueLimit * 0.6f;
        target = -std::min(regenDemand, torqueLimit * socFactor);
    }

    return std::clamp(target, -torqueLimit, torqueLimit);
}

float ControlSystem::calculateTargetSpeed(float motorSpeed) {
    float modeFactor = getDriveModeMultiplier();
    float accelDemand = vehicleState.acceleratorPedal * maxVehicleSpeed * modeFactor;
    float brakeInfluence = vehicleState.brakePedal * maxVehicleSpeed * 0.7f;
    float desiredSpeed = accelDemand - brakeInfluence;
    desiredSpeed = std::clamp(desiredSpeed, 0.0f, maxVehicleSpeed);

    // Smooth towards desired speed based on current motor speed proxy
    float speedDelta = desiredSpeed - motorSpeed;
    float adjusted = motorSpeed + speedDelta * 0.15f;
    return std::clamp(adjusted, 0.0f, maxVehicleSpeed);
}

bool ControlSystem::performSelfTest() {
    if (!vehicleState.ready || vehicleState.fault) {
        return false;
    }
    return true;
}

std::string ControlSystem::getStatusReport() const {
    std::ostringstream oss;
    oss << "Control System:\n";
    oss << "  Vehicle Speed: " << std::fixed << std::setprecision(1)
        << vehicleState.vehicleSpeed << " km/h\n";
    oss << "  Drive Mode: ";
    switch (vehicleState.driveMode) {
    case DriveMode::ECO:
        oss << "ECO";
        break;
    case DriveMode::NORMAL:
        oss << "NORMAL";
        break;
    case DriveMode::SPORT:
        oss << "SPORT";
        break;
    case DriveMode::CUSTOM:
        oss << "CUSTOM";
        break;
    }
    oss << "\n  Power Mode: ";
    switch (vehicleState.powerMode) {
    case PowerMode::IDLE:
        oss << "IDLE";
        break;
    case PowerMode::DRIVE:
        oss << "DRIVE";
        break;
    case PowerMode::REGEN:
        oss << "REGEN";
        break;
    case PowerMode::CHARGING:
        oss << "CHARGING";
        break;
    }
    oss << "\n  Accelerator: " << vehicleState.acceleratorPedal * 100.0f << "%\n";
    oss << "  Brake: " << vehicleState.brakePedal * 100.0f << "%\n";
    oss << "  Ready: " << (vehicleState.ready ? "Yes" : "No") << "\n";
    oss << "  Fault: " << (vehicleState.fault ? "Yes" : "No") << "\n";
    oss << "  Power Distribution: " << powerDist.totalPower << " kW (Battery "
        << powerDist.batteryPower << " kW, Motor " << powerDist.motorPower
        << " kW, Aux " << powerDist.auxiliaryPower << " kW)\n";
    return oss.str();
}

void ControlSystem::updateVehicleSpeed() {
    float acceleration = (vehicleState.acceleratorPedal - vehicleState.brakePedal) * 8.0f;
    vehicleState.vehicleSpeed += acceleration;
    vehicleState.vehicleSpeed = std::clamp(vehicleState.vehicleSpeed, 0.0f, maxVehicleSpeed);
}

void ControlSystem::updatePowerMode() {
    if (vehicleState.brakePedal > 0.15f) {
        vehicleState.powerMode = PowerMode::REGEN;
    } else if (vehicleState.acceleratorPedal > 0.1f) {
        vehicleState.powerMode = PowerMode::DRIVE;
    } else if (!vehicleState.ready) {
        vehicleState.powerMode = PowerMode::IDLE;
    } else {
        vehicleState.powerMode = PowerMode::CHARGING;
    }
}

void ControlSystem::distributePower() {
    float modeFactor = getDriveModeMultiplier();
    powerDist.auxiliaryPower = auxiliaryBasePower;

    if (vehicleState.powerMode == PowerMode::DRIVE) {
        powerDist.motorPower = vehicleState.acceleratorPedal * powerLimit * modeFactor;
        powerDist.batteryPower = powerDist.motorPower * 1.05f;
    } else if (vehicleState.powerMode == PowerMode::REGEN) {
        powerDist.motorPower = -vehicleState.brakePedal * powerLimit * 0.5f;
        powerDist.batteryPower = powerDist.motorPower * 0.9f; // negative indicates charging
    } else if (vehicleState.powerMode == PowerMode::CHARGING) {
        powerDist.motorPower = 0.0f;
        powerDist.batteryPower = -5.0f; // 5kW grid charge
    } else {
        powerDist.motorPower = 0.0f;
        powerDist.batteryPower = 0.0f;
    }

    powerDist.totalPower = powerDist.batteryPower + powerDist.auxiliaryPower;
}

bool ControlSystem::checkSafety() const {
    if (!vehicleState.ready) {
        return false;
    }
    if (vehicleState.vehicleSpeed > maxVehicleSpeed * 1.1f) {
        return false;
    }
    return true;
}

float ControlSystem::getDriveModeMultiplier() const {
    switch (vehicleState.driveMode) {
    case DriveMode::ECO:
        return 0.7f;
    case DriveMode::NORMAL:
        return 1.0f;
    case DriveMode::SPORT:
        return 1.2f;
    case DriveMode::CUSTOM:
        return 0.9f;
    }
    return 1.0f;
}

void ControlSystem::updateMeasuredPower(float batteryPower, float motorPower, float auxiliaryPower) {
    powerDist.batteryPower = batteryPower;
    powerDist.motorPower = motorPower;
    powerDist.auxiliaryPower = auxiliaryPower;
    powerDist.totalPower = batteryPower + auxiliaryPower;
}
