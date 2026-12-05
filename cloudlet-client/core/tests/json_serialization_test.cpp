#include <gtest/gtest.h>

#include <cloudlet-client/core/domain/config.hpp>
#include <cloudlet-client/core/domain/file_info.hpp>

TEST(JsonSerializationTest, ConfigJsonSerialization)
{
    Config config;
    config.login = "login";
    config.password = "password";
    config.path_to_CA = "path_to_CA";
    config.remember = true;
    config.server_host = 8080;
    config.server_ip_address = "127.0.0.1";

    nlohmann::json json = config;

    nlohmann::json expected_json = nlohmann::json{};
    expected_json["login"] = config.login;
    expected_json["password"] = config.password;
    expected_json["path_to_CA"] = config.path_to_CA;
    expected_json["remember"] = config.remember;
    expected_json["server_host"] = config.server_host;
    expected_json["server_ip_address"] = config.server_ip_address;

    EXPECT_EQ(json,expected_json);

    Config after_deserialization = json;

    EXPECT_EQ(config,after_deserialization);
}

TEST(JsonSerializationTest, FileJsonSerialization)
{
    FileInfo file_info;
    file_info.id = 1;
    file_info.path = "path";
    file_info.size = 100;

    nlohmann::json json = file_info;

    nlohmann::json expected_json = nlohmann::json{};
    expected_json["id"] = 1;
    expected_json["path"] = file_info.path;
    expected_json["size"] = file_info.size;

    EXPECT_EQ(json,expected_json);

    FileInfo after_deserialization = json;

    EXPECT_EQ(file_info,after_deserialization);
}