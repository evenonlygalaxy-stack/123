#include "motor_system.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

namespace {
constexpr float RPM_TO_RAD_PER_SEC = 2.0f * 3.1415926f / 60.0f;
}

MotorSystem::MotorSystem()
    : motorType(MotorType::PMSM),
      status(MotorStatus::STOPPED),
      targetTorque(0.0f),
      targetSpeed(0.0f),
      maxSpeed(16000.0f),
      maxTorque(400.0f),
      maxPower(120.0f),
      maxTemperature(120.0f),
      regenBrakingEnabled(false) {
    params.speed = 0.0f;
    params.torque = 0.0f;
    params.power = 0.0f;
    params.temperature = 25.0f;
    params.efficiency = 0.0f;
    params.voltage = 360.0f;
    params.current = 0.0f;
}

MotorSystem::~MotorSystem() = default;

void MotorSystem::applyConfiguration(const Json& config) {
    if (!config.contains("motor")) {
        return;
    }

    const auto& motorCfg = config["motor"];
    std::string type = motorCfg.value("type", std::string("PMSM"));
    if (type == "ACIM") {
        motorType = MotorType::ACIM;
    } else if (type == "BLDC") {
        motorType = MotorType::BLDC;
    } else {
        motorType = MotorType::PMSM;
    }

    maxSpeed = motorCfg.value("max_speed", maxSpeed);
    maxTorque = motorCfg.value("max_torque", maxTorque);
    maxPower = motorCfg.value("max_power", maxPower);
    maxTemperature = motorCfg.value("max_temperature", maxTemperature);
    params.voltage = motorCfg.value("dc_bus_voltage", params.voltage);
}

bool MotorSystem::initialize(const Json& config) {
    applyConfiguration(config);
    status = MotorStatus::STOPPED;
    params.speed = 0.0f;
    params.torque = 0.0f;
    params.power = 0.0f;
    params.temperature = 25.0f;
    params.efficiency = 0.0f;
    params.current = 0.0f;
    return true;
}

bool MotorSystem::update() {
    updateSpeed();
    updateTorque();
    updatePower();
    updateTemperature();
    calculateEfficiency();
    return checkSafety();
}

void MotorSystem::setTargetTorque(float torque) {
    float clampedTorque = std::clamp(torque, -maxTorque, maxTorque);
    targetTorque = clampedTorque;
}

void MotorSystem::setTargetSpeed(float speed) {
    targetSpeed = std::clamp(speed, 0.0f, maxSpeed);
}

void MotorSystem::enableRegenerativeBraking(bool enable) {
    regenBrakingEnabled = enable;
}

bool MotorSystem::performSelfTest() {
    if (!checkSafety()) {
        status = MotorStatus::FAULT;
        return false;
    }
    if (params.efficiency < 0.0f || params.efficiency > 1.0f) {
        status = MotorStatus::FAULT;
        return false;
    }
    return true;
}

std::string MotorSystem::getStatusReport() const {
    std::ostringstream oss;
    oss << "Motor System:\n";
    oss << "  Speed: " << std::fixed << std::setprecision(1) << params.speed << " rpm\n";
    oss << "  Torque: " << params.torque << " Nm\n";
    oss << "  Power: " << params.power << " kW\n";
    oss << "  Temperature: " << params.temperature << " °C\n";
    oss << "  Efficiency: " << params.efficiency * 100.0f << "%\n";
    oss << "  Status: ";
    switch (status) {
    case MotorStatus::STOPPED:
        oss << "Stopped";
        break;
    case MotorStatus::RUNNING:
        oss << "Running";
        break;
    case MotorStatus::REGENERATING:
        oss << "Regenerating";
        break;
    case MotorStatus::FAULT:
        oss << "Fault";
        break;
    }
    oss << "\n";
    return oss.str();
}

void MotorSystem::updateSpeed() {
    float delta = targetSpeed - params.speed;
    params.speed += delta * 0.12f;
    params.speed = std::clamp(params.speed, 0.0f, maxSpeed);

    if (params.speed < 1.0f) {
        status = MotorStatus::STOPPED;
    } else if (regenBrakingEnabled && targetTorque < 0.0f) {
        status = MotorStatus::REGENERATING;
    } else {
        status = MotorStatus::RUNNING;
    }
}

void MotorSystem::updateTorque() {
    float delta = targetTorque - params.torque;
    params.torque += delta * 0.2f;
    params.torque = std::clamp(params.torque, -maxTorque, maxTorque);
    params.current = std::abs(params.torque) * 1.2f;
}

void MotorSystem::updatePower() {
    float angularSpeed = params.speed * RPM_TO_RAD_PER_SEC;
    float mechanicalPower = angularSpeed * params.torque / 1000.0f; // kW
    params.power = std::clamp(mechanicalPower, -maxPower, maxPower);
}

void MotorSystem::updateTemperature() {
    float loadFactor = std::abs(params.torque) / std::max(1.0f, maxTorque);
    params.temperature += loadFactor * 0.5f;

    // simple cooling model
    float cooling = 0.05f * (params.temperature - 30.0f);
    params.temperature -= cooling;
    params.temperature = std::clamp(params.temperature, 20.0f, maxTemperature + 10.0f);
}

void MotorSystem::calculateEfficiency() {
    float electricalPower = params.voltage * params.current / 1000.0f;
    if (electricalPower <= 0.001f) {
        params.efficiency = 0.0f;
        return;
    }
    params.efficiency = std::clamp(params.power / electricalPower, 0.0f, 0.97f);
}

bool MotorSystem::checkSafety() const {
    if (std::abs(params.torque) > maxTorque * 1.1f) {
        return false;
    }
    if (params.speed > maxSpeed * 1.1f) {
        return false;
    }
    if (params.temperature > maxTemperature + 5.0f) {
        return false;
    }
    return true;
}
