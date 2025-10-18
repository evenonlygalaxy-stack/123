#include "battery_system.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <sstream>

namespace {
float clampFloat(float value, float low, float high) {
    return std::max(low, std::min(value, high));
}
}

BatterySystem::BatterySystem()
    : chargeStatus(ChargeStatus::IDLE),
      cellCount(96),
      maxVoltage(4.2f),
      minVoltage(2.8f),
      maxTemperature(60.0f),
      nominalCapacity(75.0f),
      nominalCellVoltage(3.7f),
      auxiliaryLoad(0.0f) {
    batteryPack.totalVoltage = 0.0f;
    batteryPack.totalCurrent = 0.0f;
    batteryPack.stateOfCharge = 80.0f;
    batteryPack.stateOfHealth = 95.0f;
    batteryPack.temperature = 25.0f;
    batteryPack.power = 0.0f;
}

BatterySystem::~BatterySystem() = default;

void BatterySystem::applyConfiguration(const Json& config) {
    if (!config.contains("battery")) {
        return;
    }

    const auto& bat = config["battery"];
    cellCount = bat.value("cell_count", cellCount);
    maxVoltage = bat.value("max_voltage", maxVoltage);
    minVoltage = bat.value("min_voltage", minVoltage);
    maxTemperature = bat.value("max_temperature", maxTemperature);
    nominalCapacity = bat.value("nominal_capacity", nominalCapacity);
    nominalCellVoltage = bat.value("nominal_cell_voltage", nominalCellVoltage);
    auxiliaryLoad = bat.value("auxiliary_load", auxiliaryLoad);
}

void BatterySystem::initializeCells() {
    batteryPack.cells.resize(cellCount);
    for (auto& cell : batteryPack.cells) {
        cell.voltage = nominalCellVoltage;
        cell.temperature = 25.0f;
        cell.health = 100;
    }
    batteryPack.totalVoltage = cellCount * nominalCellVoltage;
}

bool BatterySystem::initialize(const Json& config) {
    applyConfiguration(config);
    initializeCells();
    return true;
}

bool BatterySystem::update() {
    updateCellVoltages();
    updateTemperatures();
    calculatePower();
    updateStateOfHealth();
    return checkSafety();
}

void BatterySystem::setChargingCurrent(float current) {
    batteryPack.totalCurrent = current;
    if (current > 0.5f) {
        chargeStatus = ChargeStatus::CHARGING;
    } else if (current < -0.5f) {
        chargeStatus = ChargeStatus::DISCHARGING;
    } else {
        chargeStatus = ChargeStatus::IDLE;
    }
}

bool BatterySystem::performSelfTest() {
    if (!checkSafety()) {
        chargeStatus = ChargeStatus::FAULT;
        return false;
    }
    if (batteryPack.stateOfHealth < 65.0f) {
        chargeStatus = ChargeStatus::FAULT;
        return false;
    }
    return true;
}

bool BatterySystem::performCellBalancing() {
    if (batteryPack.cells.empty()) {
        return true;
    }

    float averageVoltage = 0.0f;
    for (const auto& cell : batteryPack.cells) {
        averageVoltage += cell.voltage;
    }
    averageVoltage /= static_cast<float>(batteryPack.cells.size());

    for (auto& cell : batteryPack.cells) {
        if (cell.voltage > averageVoltage + 0.02f) {
            cell.voltage -= 0.01f;
        } else if (cell.voltage < averageVoltage - 0.02f) {
            cell.voltage += 0.01f;
        }
        cell.voltage = clampFloat(cell.voltage, minVoltage, maxVoltage);
    }
    return true;
}

std::string BatterySystem::getStatusReport() const {
    std::ostringstream oss;
    oss << "Battery System:\n";
    oss << "  State of Charge: " << std::fixed << std::setprecision(1)
        << batteryPack.stateOfCharge << "%\n";
    oss << "  State of Health: " << batteryPack.stateOfHealth << "%\n";
    oss << "  Total Voltage: " << batteryPack.totalVoltage << " V\n";
    oss << "  Total Current: " << batteryPack.totalCurrent << " A\n";
    oss << "  Temperature: " << batteryPack.temperature << " °C\n";
    oss << "  Power: " << batteryPack.power << " kW\n";
    oss << "  Status: ";
    switch (chargeStatus) {
    case ChargeStatus::IDLE:
        oss << "Idle";
        break;
    case ChargeStatus::CHARGING:
        oss << "Charging";
        break;
    case ChargeStatus::DISCHARGING:
        oss << "Discharging";
        break;
    case ChargeStatus::FAULT:
        oss << "Fault";
        break;
    }
    oss << "\n";
    return oss.str();
}

void BatterySystem::updateCellVoltages() {
    float totalVoltage = 0.0f;
    for (auto& cell : batteryPack.cells) {
        float variation = (static_cast<float>(rand()) / RAND_MAX - 0.5f) * 0.01f;
        cell.voltage = clampFloat(cell.voltage + variation, minVoltage, maxVoltage);
        totalVoltage += cell.voltage;
    }
    batteryPack.totalVoltage = totalVoltage;
}

void BatterySystem::updateTemperatures() {
    float heatGeneration = std::abs(batteryPack.totalCurrent) * 0.01f;
    batteryPack.temperature += heatGeneration;
    float coolingFactor = 0.02f * (batteryPack.temperature - 25.0f);
    batteryPack.temperature -= coolingFactor;
    batteryPack.temperature = clampFloat(batteryPack.temperature, 15.0f, maxTemperature);
}

void BatterySystem::calculatePower() {
    batteryPack.power = batteryPack.totalVoltage * batteryPack.totalCurrent / 1000.0f;
    batteryPack.power -= auxiliaryLoad;

    float socChange = batteryPack.totalCurrent * 0.01f;
    socChange -= auxiliaryLoad * 0.02f;
    batteryPack.stateOfCharge = clampFloat(batteryPack.stateOfCharge + socChange, 0.0f, 100.0f);
}

void BatterySystem::updateStateOfHealth() {
    float degradation = std::abs(batteryPack.totalCurrent) * 0.0001f;
    if (batteryPack.temperature > (maxTemperature - 5.0f)) {
        degradation *= 2.0f;
    }
    batteryPack.stateOfHealth = std::max(70.0f, batteryPack.stateOfHealth - degradation);
}

bool BatterySystem::checkSafety() const {
    for (const auto& cell : batteryPack.cells) {
        if (cell.voltage < minVoltage || cell.voltage > maxVoltage) {
            return false;
        }
        if (cell.temperature > maxTemperature) {
            return false;
        }
    }
    return true;
}
