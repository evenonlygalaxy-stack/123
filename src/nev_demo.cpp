#include "nev_system_manager.h"
#include <iostream>
#include <chrono>
#include <thread>

void printHeader() {
    std::cout << "=========================================\n";
    std::cout << "  新能源汽车三电系统演示\n";
    std::cout << "  NEV Three Electric Systems Demo\n";
    std::cout << "=========================================\n\n";
}

void runSimulation(NEVSystemManager& nevSystem) {
    std::cout << "[INFO] Starting simulation...\n\n";

    nevSystem.setDriveMode(ControlSystem::DriveMode::NORMAL);
    
    for (int cycle = 0; cycle < 10; ++cycle) {
        std::cout << "=== Cycle " << (cycle + 1) << " ===\n";
        
        if (cycle < 3) {
            float accel = 0.3f + cycle * 0.2f;
            nevSystem.setDriveCommand(accel, 0.0f);
            std::cout << "[ACTION] Accelerating (pedal: " << (accel * 100.0f) << "%)\n";
        } else if (cycle < 5) {
            nevSystem.setDriveCommand(0.8f, 0.0f);
            std::cout << "[ACTION] Maintaining speed\n";
        } else if (cycle < 7) {
            float brake = (cycle - 4) * 0.3f;
            nevSystem.setDriveCommand(0.0f, brake);
            std::cout << "[ACTION] Braking (regen) (pedal: " << (brake * 100.0f) << "%)\n";
        } else {
            nevSystem.setDriveCommand(0.0f, 0.0f);
            std::cout << "[ACTION] Idle\n";
        }
        
        if (cycle == 5) {
            std::cout << "[ACTION] Switching to ECO mode\n";
            nevSystem.setDriveMode(ControlSystem::DriveMode::ECO);
        }
        
        if (!nevSystem.performCoordinatedControl()) {
            std::cerr << "[ERROR] Coordinated control failed!\n";
            break;
        }
        
        if (!nevSystem.updateSystems()) {
            std::cerr << "[ERROR] System update failed!\n";
            break;
        }
        
        std::cout << nevSystem.getOverallStatusReport() << "\n";
        
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

int main(int argc, char* argv[]) {
    printHeader();
    
    std::string configFile = "config/nev_config.json";
    if (argc > 1) {
        configFile = argv[1];
    }
    
    NEVSystemManager nevSystem;
    
    std::cout << "[INFO] Initializing NEV Three Electric Systems...\n";
    if (!nevSystem.initialize(configFile)) {
        std::cerr << "[ERROR] Failed to initialize systems.\n";
        return 1;
    }
    std::cout << "[INFO] ✓ Systems initialized.\n\n";
    
    std::cout << "[INFO] Performing self-test...\n";
    if (!nevSystem.performSystemSelfTest()) {
        std::cerr << "[ERROR] Self-test failed.\n";
        return 1;
    }
    std::cout << "[INFO] ✓ Self-test passed.\n\n";
    
    std::cout << "[INFO] Starting systems...\n";
    if (!nevSystem.startSystems()) {
        std::cerr << "[ERROR] Failed to start systems.\n";
        return 1;
    }
    std::cout << "[INFO] ✓ Systems started.\n\n";
    
    runSimulation(nevSystem);
    
    std::cout << "\n[INFO] Stopping systems...\n";
    nevSystem.stopSystems();
    std::cout << "[INFO] ✓ Systems stopped.\n";
    
    std::cout << "\n[INFO] Demo completed successfully!\n";
    return 0;
}
