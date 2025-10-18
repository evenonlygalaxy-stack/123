#include "config_parser.h"
#include <fstream>
#include <iostream>

// Helper to convert hex string to uint
template<typename T>
T hex_str_to_uint(const std::string& hex_str) {
    return static_cast<T>(std::stoul(hex_str, nullptr, 16));
}

bool ConfigParser::parse(const std::string& configFile, AppConfig& config) {
    std::ifstream f(configFile);
    if (!f.is_open()) {
        std::cerr << "Error: Could not open config file: " << configFile << std::endl;
        return false;
    }

    try {
        json data = json::parse(f);

        // ECU Info
        config.ecu_info.name = data["ecu_info"]["name"];
        config.ecu_info.can_id = hex_str_to_uint<uint32_t>(data["ecu_info"]["can_id"]);
        config.ecu_info.response_id = hex_str_to_uint<uint32_t>(data["ecu_info"]["response_id"]);

        // Flash Config
        config.flash_config.firmware_file = data["flash_config"]["firmware_file"];
        config.flash_config.memory_address = hex_str_to_uint<uint32_t>(data["flash_config"]["memory_address"]);
        config.flash_config.memory_size = hex_str_to_uint<uint32_t>(data["flash_config"]["memory_size"]);
        config.flash_config.block_size = data["flash_config"]["block_size"];

        // UDS Services
        config.uds_services.diagnostic_session_service_id = hex_str_to_uint<uint8_t>(data["uds_services"]["diagnostic_session"]["service_id"]);
        config.uds_services.extended_session = hex_str_to_uint<uint8_t>(data["uds_services"]["diagnostic_session"]["extended_session"]);
        config.uds_services.security_access_service_id = hex_str_to_uint<uint8_t>(data["uds_services"]["security_access"]["service_id"]);
        config.uds_services.security_access_level = hex_str_to_uint<uint8_t>(data["uds_services"]["security_access"]["level"]);
        config.uds_services.seed_key_algorithm = data["uds_services"]["security_access"]["seed_key_algorithm"];
        config.uds_services.erase_routine_id = hex_str_to_uint<uint16_t>(data["uds_services"]["routine_control"]["erase_routine_id"]);
        config.uds_services.checksum_routine_id = hex_str_to_uint<uint16_t>(data["uds_services"]["routine_control"]["checksum_routine_id"]);

        // Timing
        config.timing.p2_timeout_ms = data["timing"]["p2_timeout_ms"];
        config.timing.p2_star_timeout_ms = data["timing"]["p2_star_timeout_ms"];
        config.timing.s3_timeout_ms = data["timing"]["s3_timeout_ms"];

    } catch (json::exception& e) {
        std::cerr << "Error parsing JSON: " << e.what() << std::endl;
        return false;
    }

    return true;
}
