#include "package_handler.hpp"

#include <iostream>
#include <ostream>
#include <cloudlet-protocol/utils/bytes_cast.hpp>

#include "connection/connection.hpp"

#include <nlohmann/json.hpp>

#include "connection/controller/connection_controller.hpp"
#include "database/database.hpp"

namespace
{
    nlohmann::json bytesToParsedJson(std::span<std::byte> payload_bytes)
    {
        return nlohmann::json::parse(bytesToString(payload_bytes));
    }
}

std::expected<void, Error> package_handler(Package& package, Connection& connection, ConnectionController& connection_controller, Database& database)
{
    if (connection.get_account_id() == 0)
    {
        switch (package.type)
        {
            // TODO MOVE IN FUNCTIONS
            case Login:
            {
                std::string login;
                std::string password;
                try
                {
                    nlohmann::json json_payload = bytesToParsedJson(package.data);
                    login = json_payload["login"].get<std::string>();
                    password = json_payload["password"].get<std::string>();
                } catch (nlohmann::json::exception& e)
                {
                    return std::unexpected{Error{.type = ParsePackagePayloadError, .message = e.what()}};
                }
                if (auto get = database.getByLogin(login); !get.has_value())
                {
                    return std::unexpected{get.error()};
                } else
                {
                    if (get.value() == std::nullopt)
                    {
                        nlohmann::json json_payload;
                        json_payload["error"] = "uncorrected login or password";
                        std::string payload = json_payload.dump();
                        Package pkg = Package::create(Err,package.id,stringToBytes(payload));
                        if (auto res = connection.send(pkg,connection_controller); !res.has_value())
                        {
                            return std::unexpected{res.error()};
                        }
                        return {};
                    }
                    if (get.value().value().password == password)
                    {
                        connection.set_account_id(get.value().value().id);
                        nlohmann::json json_payload;
                        json_payload["id"] = get.value().value().id;
                        json_payload["login"] = get.value().value().login;
                        json_payload["admin"] = get.value().value().admin;
                        std::string payload = json_payload.dump();
                        Package pkg = Package::create(Login,package.id,stringToBytes(payload));
                        if (auto res = connection.send(pkg,connection_controller); !res.has_value())
                        {
                            return std::unexpected{res.error()};
                        }
                        return {};
                    }
                    nlohmann::json json_payload;
                    json_payload["error"] = "uncorrected login or password";
                    std::string payload = json_payload.dump();
                    Package pkg = Package::create(Err,package.id,stringToBytes(payload));
                    if (auto res = connection.send(pkg, connection_controller); !res.has_value())
                    {
                        return std::unexpected{res.error()};
                    }
                    return {};
                }
                break;
            }
            case Register:
            {
                std::string login;
                std::string password;
                try
                {
                    nlohmann::json json_payload = bytesToParsedJson(package.data);
                    login = json_payload["login"].get<std::string>();
                    password = json_payload["password"].get<std::string>();
                } catch (nlohmann::json::exception& e)
                {
                    return std::unexpected{Error{.type = ParsePackagePayloadError, .message = e.what()}};
                }
                if (auto added = database.addUser(login,password); !added.has_value())
                {
                    nlohmann::json json_payload;
                    json_payload["error"] = "uncorrected data";
                    std::string payload = json_payload.dump();
                    Package pkg = Package::create(Err,package.id,stringToBytes(payload));
                    if (auto res = connection.send(pkg,connection_controller); !res.has_value())
                    {
                        return std::unexpected{res.error()};
                    }
                    return {};
                } else
                {
                    nlohmann::json json_payload;
                    json_payload["id"] = added.value().first;
                    json_payload["login"] = login;
                    json_payload["admin"] = added.value().second;
                    std::string payload = json_payload.dump();
                    Package pkg = Package::create(Register,package.id,stringToBytes(payload));
                    if (auto res = connection.send(pkg,connection_controller); !res.has_value())
                    {
                        return std::unexpected{res.error()};
                    }
                    return {};
                }
            }
            default:
            {
                // DON'T KILL CONNECTION (ACCEPTING IN HIGH LEVEL)
                nlohmann::json json_payload;
                json_payload["error"] = "uncorrected data";
                std::string payload = json_payload.dump();
                Package pkg = Package::create(Err,package.id,stringToBytes(payload));
                if (auto res = connection.send(pkg,connection_controller); !res.has_value())
                {
                    return std::unexpected{res.error()};
                }
                return {};
            }
        }
    }

    switch (package.type)
    {
        case Ping:
        {
            Package pkg = Package::create(Pong,package.id);
            if (auto res = connection.send(pkg,connection_controller); !res.has_value())
            {
                return std::unexpected{res.error()};
            }
            return {};
        }
        case Pong:
        {
            // now we already updated our activity
            return {};
        }
        default:
        {
            nlohmann::json json_payload;
            json_payload["error"] = "unavailable package type";
            std::string payload = json_payload.dump();
            Package pkg = Package::create(Err,package.id,stringToBytes(payload));
            if (auto res = connection.send(pkg,connection_controller); !res.has_value())
            {
                return std::unexpected{res.error()};
            }
            return {};
        }
    }
}
