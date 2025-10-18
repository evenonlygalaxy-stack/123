#include "nev_system_manager.h"

#include "vendor/json.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>

namespace {
constexpr float MIN_PACK_VOLTAGE = 50.0f;
}

NEVSystemManager::NEVSystemManager() : systemStatus(SystemStatus::INITIALIZING) {
    battery = std::make_unique<BatterySystem>();
    motor = std::make_unique<MotorSystem>();
    control = std::make_unique<ControlSystem>();
}

NEVSystemManager::~NEVSystemManager() = default;

bool NEVSystemManager::initialize(const std::string& configFile) {
    nlohmann::json config;
    std::ifstream cfgFile(configFile);
    if (!cfgFile.is_open()) {
        std::cerr << "[WARNING] Could not open NEV config file: " << configFile
                  << ". Using default configuration.\n";
    } else {
        try {
            cfgFile >> config;
        } catch (const std::exception& e) {
            std::cerr << "[ERROR] Failed to parse JSON config: " << e.what() << "\n";
            return false;
        }
    }

    if (!battery->initialize(config)) {
        std::cerr << "[ERROR] Failed to initialize battery system.\n";
        systemStatus = SystemStatus::FAULT;
        return false;
    }

    if (!motor->initialize(config)) {
        std::cerr << "[ERROR] Failed to initialize motor system.\n";
        systemStatus = SystemStatus::FAULT;
        return false;
    }

    if (!control->initialize(config)) {
        std::cerr << "[ERROR] Failed to initialize control system.\n";
        systemStatus = SystemStatus::FAULT;
        return false;
    }

    systemStatus = SystemStatus::READY;
    return true;
}

bool NEVSystemManager::startSystems() {
    if (systemStatus != SystemStatus::READY && systemStatus != SystemStatus::SHUTDOWN) {
        std::cerr << "[ERROR] Cannot start systems in current state.\n";
        return false;
    }
    systemStatus = SystemStatus::RUNNING;
    return true;
}

bool NEVSystemManager::stopSystems() {
    systemStatus = SystemStatus::SHUTDOWN;
    return true;
}

bool NEVSystemManager::updateSystems() {
    if (systemStatus != SystemStatus::RUNNING) {
        return false;
    }

    if (!motor->update()) {
        std::cerr << "[ERROR] Motor system update failed.\n";
        systemStatus = SystemStatus::FAULT;
        return false;
    }

    if (!control->update()) {
        std::cerr << "[ERROR] Control system update failed.\n";
        systemStatus = SystemStatus::FAULT;
        return false;
    }

    if (!coordinatePowerFlow()) {
        systemStatus = SystemStatus::FAULT;
        return false;
    }

    if (!battery->update()) {
        std::cerr << "[ERROR] Battery system update failed.\n";
        systemStatus = SystemStatus::FAULT;
        return false;
    }

    battery->performCellBalancing();

    const auto requestedPower = control->getPowerDistribution();
    control->updateMeasuredPower(battery->getPower(), motor->getPower(), requestedPower.auxiliaryPower);

    if (!monitorSafety()) {
        systemStatus = SystemStatus::FAULT;
        return false;
    }

    return true;
}

std::string NEVSystemManager::getOverallStatusReport() const {
    std::ostringstream oss;
    oss << "NEV System Manager Status:\n";
    oss << "  System Status: ";
    switch (systemStatus) {
    case SystemStatus::INITIALIZING:
        oss << "Initializing";
        break;
    case SystemStatus::READY:
        oss << "Ready";
        break;
    case SystemStatus::RUNNING:
        oss << "Running";
        break;
    case SystemStatus::FAULT:
        oss << "Fault";
        break;
    case SystemStatus::SHUTDOWN:
        oss << "Shutdown";
        break;
    }
    oss << "\n\n";
    oss << battery->getStatusReport() << "\n";
    oss << motor->getStatusReport() << "\n";
    oss << control->getStatusReport() << "\n";
    return oss.str();
}

bool NEVSystemManager::performSystemSelfTest() {
    bool batteryOK = battery->performSelfTest();
    bool motorOK = motor->performSelfTest();
    bool controlOK = control->performSelfTest();

    bool result = batteryOK && motorOK && controlOK;
    if (!result) {
        std::cerr << "[ERROR] Self-test failed. Battery: " << (batteryOK ? "OK" : "FAIL")
                  << ", Motor: " << (motorOK ? "OK" : "FAIL")
                  << ", Control: " << (controlOK ? "OK" : "FAIL") << "\n";
        systemStatus = SystemStatus::FAULT;
    }
    return result;
}

bool NEVSystemManager::performCoordinatedControl() {
    if (systemStatus != SystemStatus::RUNNING) {
        return false;
    }

    float targetTorque = control->calculateTargetTorque(battery->getStateOfCharge(), motor->getTemperature());
    motor->setTargetTorque(targetTorque);
    motor->enableRegenerativeBraking(targetTorque < 0.0f);

    float targetSpeed = control->calculateTargetSpeed(motor->getSpeed());
    motor->setTargetSpeed(targetSpeed);

    return true;
}

void NEVSystemManager::setDriveCommand(float accelerator, float brake) {
    control->setAcceleratorPedal(accelerator);
    control->setBrakePedal(brake);
}

void NEVSystemManager::setDriveMode(ControlSystem::DriveMode mode) {
    control->setDriveMode(mode);
}

bool NEVSystemManager::coordinatePowerFlow() {
    const auto distribution = control->getPowerDistribution();

    float packVoltage = std::max(battery->getTotalVoltage(), MIN_PACK_VOLTAGE);
    float desiredCurrent = 0.0f;
    if (packVoltage > 0.0f) {
        desiredCurrent = -(distribution.batteryPower * 1000.0f) / packVoltage;
    }
    if (!std::isfinite(desiredCurrent)) {
        desiredCurrent = 0.0f;
    }

    battery->setChargingCurrent(desiredCurrent);

    bool regenActive = distribution.motorPower < -0.1f || motor->getTorque() < 0.0f;
    motor->enableRegenerativeBraking(regenActive);

    return true;
}

bool NEVSystemManager::monitorSafety() {
    if (battery->getChargeStatus() == BatterySystem::ChargeStatus::FAULT) {
        std::cerr << "[ERROR] Battery system fault detected.\n";
        return false;
    }
    if (motor->getStatus() == MotorSystem::MotorStatus::FAULT) {
        std::cerr << "[ERROR] Motor system fault detected.\n";
        return false;
    }
    if (control->hasFault()) {
        std::cerr << "[ERROR] Control system fault detected.\n";
        return false;
    }
    return true;
}
