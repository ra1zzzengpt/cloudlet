//
// Created by arch on 11/16/26.
//

#ifndef CLOUDLET_CONFIG_HPP
#define CLOUDLET_CONFIG_HPP
#include <nlohmann/json.hpp>

struct Config
{
    std::string ip_address;
    std::uint16_t port;
    std::uint32_t backlog;

    std::string path_to_cert_key;
    std::string path_to_private_key;

    std::string database_username;
    std::string database_name;
    std::string database_password;
    std::string database_host;
    std::string database_port;

    std::uint32_t max_reconnection_attempts;
    std::uint32_t max_events;
    std::string default_storage_path;

    std::size_t output_length;
    std::uint64_t memory_kib;
    std::uint32_t iterations;

    static Config defaults()
    {
        return Config{
            .ip_address = "0.0.0.0",
            .port = 8787,
            .backlog = 256,
            .path_to_cert_key = "cert.pem",
            .path_to_private_key = "key.pem",
            .database_username = "USERNAME",
            .database_password = "PASSWORD",
            .database_host = "db",
            .database_port = "5432",
            .max_reconnection_attempts = 2,
            .max_events = 256,
            .default_storage_path = "storage",
            .output_length = 64,
            .memory_kib = 64 * 1024,
            .iterations = 1};
    }
};

inline void to_json(nlohmann::json& json, const Config& config)
{
    json = {
        {"ip_address", config.ip_address},
        {"port", config.port},
        {"backlog", config.backlog},
        {"path_to_cert_key", config.path_to_cert_key},
        {"path_to_private_key", config.path_to_private_key},
        {"database_username", config.database_username},
        {"database_name", config.database_name},
        {"database_password", config.database_password},
        {"database_host", config.database_host},
        {"database_port", config.database_port},
        {"max_reconnection_attempts", config.max_reconnection_attempts},
        {"max_events", config.max_events},
        {"default_storage_path", config.default_storage_path},
        {"output_length", config.output_length},
        {"memory_kib", config.memory_kib},
        {"iterations", config.iterations},
    };
}

inline void from_json(const nlohmann::json& json, Config& config)
{
    config.ip_address = json.at("ip_address").get<std::string>();
    config.port = json.at("port").get<std::uint16_t>();
    config.backlog = json.at("backlog").get<std::uint32_t>();
    config.path_to_cert_key = json.at("path_to_cert_key").get<std::string>();
    config.path_to_private_key = json.at("path_to_private_key").get<std::string>();
    config.database_username = json.at("database_username").get<std::string>();
    config.database_name = json.at("database_name").get<std::string>();
    config.database_password = json.at("database_password").get<std::string>();
    config.database_host = json.at("database_host").get<std::string>();
    config.database_port = json.at("database_port").get<std::string>();
    config.max_reconnection_attempts = json.at("max_reconnection_attempts").get<std::uint32_t>();
    config.max_events = json.at("max_events").get<std::uint32_t>();
    config.default_storage_path = json.at("default_storage_path").get<std::string>();
    config.output_length = json.at("output_length").get<std::uint32_t>();
    config.memory_kib = json.at("memory_kib").get<std::uint64_t>();
    config.iterations = json.at("iterations").get<std::uint32_t>();
}

#endif //CLOUDLET_CONFIG_HPP
