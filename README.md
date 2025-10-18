# UDS ECU Flashing Demo

This project is a C++ demo for performing an ECU firmware update (flashing) using the Unified Diagnostic Services (UDS) protocol over CAN. The entire process is driven by a JSON configuration file, making it flexible and easy to adapt for different ECUs and scenarios.

## Features

- ✅ **Complete UDS Flash Sequence**: Implements the standard UDS flashing workflow from session control to ECU reset.
- ✅ **Configuration-Driven**: All parameters (CAN IDs, timeouts, file paths, etc.) are defined in a `flash_config.json` file.
- ✅ **Simulation Mode**: Runs without any physical CAN hardware, allowing for easy testing and demonstration.
- ✅ **Detailed Logging**: Provides step-by-step logging of the UDS requests and responses.
- ✅ **Progress Bar**: Displays a real-time progress bar for the firmware data transfer.
- ✅ **Cross-Platform**: Uses CMake for building, allowing it to be compiled on various operating systems.
- ✅ **Header-Only JSON**: Leverages the `nlohmann/json` library for easy JSON parsing.
- ✅ **NEV Three Electric Systems**: Integrated simulation of Battery, Motor, and Control systems for new energy vehicles (新能源汽车三电系统).

## Project Structure

```
project/
├── config/
│   ├── flash_config.json          # UDS upgrade configuration
│   └── nev_config.json            # NEV三电系统配置
├── src/
│   ├── battery_system.h/cpp       # 电池管理系统 (BMS) 模块
│   ├── motor_system.h/cpp         # 电机控制系统模块
│   ├── control_system.h/cpp       # 电控系统/整车控制器 (VCU)
│   ├── nev_system_manager.h/cpp   # 三电系统协调管理器
│   ├── nev_demo.cpp               # 新能源汽车三电演示入口
│   ├── uds_client.h/cpp           # UDS client implementation
│   ├── can_interface.h/cpp        # CAN communication interface (simulation)
│   ├── flash_manager.h/cpp        # Flashing process manager
│   ├── config_parser.h/cpp        # JSON configuration parser
│   └── main.cpp                   # UDS flashing demo入口
├── data/
│   └── firmware.bin               # Sample firmware file
├── vendor/
│   └── json.hpp                   # nlohmann/json header
├── build/                         # Created during the build process
├── CMakeLists.txt                 # Build configuration
└── README.md                      # Instructions
```

## How to Build and Run

### Prerequisites
- C++17 compatible compiler (GCC, Clang, MSVC)
- CMake (version 3.10 or higher)

### Build Steps

1. **Clone the repository** (or download the source).
2. **Create a build directory**:
   ```bash
   mkdir build
   cd build
   ```
3. **Run CMake to configure the project**:
   ```bash
   cmake ..
   ```
4. **Compile the project**:
   ```bash
   make
   ```
   On Windows with Visual Studio, you would use `cmake --build .` instead of `make`.

### Running the Demos

After a successful build, two executables will be created in the `build` directory:

#### 1. UDS Flashing Demo

Run the UDS flash demo from the project's root directory:

```bash
./build/uds_flash_demo
```

You can also specify a different configuration file:

```bash
./build/uds_flash_demo path/to/your_config.json
```

#### 2. NEV Three Electric Systems Demo (新能源汽车三电系统演示)

Run the NEV three electric systems demo:

```bash
./build/nev_demo
```

You can specify a configuration file:

```bash
./build/nev_demo config/nev_config.json
```

The demo simulates a driving scenario with the three core electric systems (Battery, Motor, Control) coordinating together.

## Configuration File (`flash_config.json`)

The JSON configuration file is central to this demo. It defines how the flashing process should behave.

- `ecu_info`: Basic information about the target ECU.
- `flash_config`: Firmware file path and memory layout.
- `uds_services`: UDS Service IDs and parameters.
- `timing`: UDS timing parameters.

See `config/flash_config.json` for a detailed example.

## NEV Configuration File (`nev_config.json`)

The NEV demo reads parameters for each of the three electric subsystems:

- `battery`: Cell count, voltage/temperature limits, nominal capacity, auxiliary loads.
- `motor`: Motor type (PMSM/ACIM/BLDC), maximum speed/torque/power, DC bus voltage.
- `control`: Drive mode limits, torque/power caps, auxiliary power consumption.

Adjust these values in `config/nev_config.json` to experiment with different vehicle behaviours.

## UDS Flashing Process

The demo implements the following sequence of UDS services:

1.  **0x10 - Diagnostic Session Control**: Switch to the Extended Diagnostic Session.
2.  **0x27 - Security Access**: Perform a seed-key exchange to unlock the ECU.
3.  **0x28 - Communication Control**: Disable normal communication.
4.  **0x85 - Control DTC Setting**: Disable Diagnostic Trouble Code storage.
5.  **0x31 - Routine Control (Erase)**: Start the memory erase routine.
6.  **0x34 - Request Download**: Inform the ECU of the upcoming firmware transfer.
7.  **0x36 - Transfer Data**: Send the firmware file in chunks.
8.  **0x37 - Request Transfer Exit**: Signal the end of the data transfer.
9.  **0x31 - Routine Control (Checksum)**: Verify the integrity of the transferred data.
10. **0x11 - ECU Reset**: Reset the ECU to apply the new firmware.

## Simulation Mode

The `CANInterface` is currently implemented in **simulation mode**. This means:
- No actual CAN hardware is required.
- `sendFrame` calls will print the CAN frame to the console.
- The `UDSClient` simulates positive responses for each request to allow the flash sequence to proceed.

### Switching to a Real CAN Interface

To use this with actual hardware, you would need to:
1.  Modify `can_interface.cpp`.
2.  Replace the simulation logic with calls to your specific CAN hardware driver/library (e.g., SocketCAN on Linux, or a vendor-specific API).
3.  Implement the `receiveFrame` function to actually read from the CAN bus.
4.  Update the `UDSClient::waitForResponse` method to properly listen for and parse incoming CAN frames.
