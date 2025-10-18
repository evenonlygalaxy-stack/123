#ifndef NEV_SYSTEM_MANAGER_H
#define NEV_SYSTEM_MANAGER_H

#include "battery_system.h"
#include "motor_system.h"
#include "control_system.h"
#include <string>
#include <memory>

class NEVSystemManager {
public:
    enum class SystemStatus {
        INITIALIZING,
        READY,
        RUNNING,
        FAULT,
        SHUTDOWN
    };

    NEVSystemManager();
    ~NEVSystemManager();

    bool initialize(const std::string& configFile);
    bool startSystems();
    bool stopSystems();
    bool updateSystems();
    
    BatterySystem& getBatterySystem() { return *battery; }
    MotorSystem& getMotorSystem() { return *motor; }
    ControlSystem& getControlSystem() { return *control; }
    
    SystemStatus getSystemStatus() const { return systemStatus; }
    std::string getOverallStatusReport() const;
    
    bool performSystemSelfTest();
    bool performCoordinatedControl();
    
    void setDriveCommand(float accelerator, float brake);
    void setDriveMode(ControlSystem::DriveMode mode);

private:
    std::unique_ptr<BatterySystem> battery;
    std::unique_ptr<MotorSystem> motor;
    std::unique_ptr<ControlSystem> control;
    SystemStatus systemStatus;
    
    bool coordinatePowerFlow();
    bool monitorSafety();
};

#endif
