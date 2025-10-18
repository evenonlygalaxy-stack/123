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

## Project Structure

```
project/
├── config/
│   └── flash_config.json          # Upgrade configuration file
├── src/
│   ├── uds_client.h/cpp           # UDS client implementation
│   ├── can_interface.h/cpp        # CAN communication interface (with simulation mode)
│   ├── flash_manager.h/cpp        # Flashing process manager
│   ├── config_parser.h/cpp        # JSON configuration parser
│   └── main.cpp                   # Test Demo entry point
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

### Running the Demo

After a successful build, an executable named `uds_flash_demo` will be created in the `build` directory. Run it from the project's root directory:

```bash
./build/uds_flash_demo
```

You can also specify a different configuration file as a command-line argument:

```bash
./build/uds_flash_demo path/to/your_config.json
```

## Configuration File (`flash_config.json`)

The JSON configuration file is central to this demo. It defines how the flashing process should behave.

- `ecu_info`: Basic information about the target ECU.
- `flash_config`: Firmware file path and memory layout.
- `uds_services`: UDS Service IDs and parameters.
- `timing`: UDS timing parameters.

See `config/flash_config.json` for a detailed example.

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
