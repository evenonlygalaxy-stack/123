#ifndef CONFIG_PARSER_H
#define CONFIG_PARSER_H

#include <string>
#include <cstdint>
#include "vendor/json.hpp"

using json = nlohmann::json;

struct ECUInfo {
    std::string name;
    uint32_t can_id;
    uint32_t response_id;
};

struct FlashConfig {
    std::string firmware_file;
    uint32_t memory_address;
    uint32_t memory_size;
    uint32_t block_size;
};

struct UDSServices {
    uint8_t diagnostic_session_service_id;
    uint8_t extended_session;
    uint8_t security_access_service_id;
    uint8_t security_access_level;
    std::string seed_key_algorithm;
    uint16_t erase_routine_id;
    uint16_t checksum_routine_id;
};

struct TimingConfig {
    uint32_t p2_timeout_ms;
    uint32_t p2_star_timeout_ms;
    uint32_t s3_timeout_ms;
};

struct AppConfig {
    ECUInfo ecu_info;
    FlashConfig flash_config;
    UDSServices uds_services;
    TimingConfig timing;
};

class ConfigParser {
public:
    bool parse(const std::string& configFile, AppConfig& config);
};

#endif // CONFIG_PARSER_H
