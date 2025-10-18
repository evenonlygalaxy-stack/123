cmake_minimum_required(VERSION 3.10)
project(UDS_Flash_Demo CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include path for nlohmann/json
include_directories(vendor)

# Source files
set(SOURCES
    src/main.cpp
    src/uds_client.cpp
    src/can_interface.cpp
    src/flash_manager.cpp
    src/config_parser.cpp
)

# Header files
set(HEADERS
    src/uds_client.h
    src/can_interface.h
    src/flash_manager.h
    src/config_parser.h
)

# NEV Three Electric Systems source files
set(NEV_SOURCES
    src/nev_demo.cpp
    src/battery_system.cpp
    src/motor_system.cpp
    src/control_system.cpp
    src/nev_system_manager.cpp
    src/config_parser.cpp
)

# NEV Three Electric Systems header files
set(NEV_HEADERS
    src/battery_system.h
    src/motor_system.h
    src/control_system.h
    src/nev_system_manager.h
    src/config_parser.h
)

# Executable
add_executable(uds_flash_demo ${SOURCES} ${HEADERS})

# NEV Three Electric Systems Executable
add_executable(nev_demo ${NEV_SOURCES} ${NEV_HEADERS})

# Link libraries (if any)
# target_link_libraries(uds_flash_demo ...)

# Optional: Add compiler flags
# target_compile_options(uds_flash_demo PRIVATE -Wall -Wextra)
