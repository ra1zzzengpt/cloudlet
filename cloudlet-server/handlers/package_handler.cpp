#include "package_handler.hpp"

#include <iostream>
#include <ostream>
#include <cloudlet-protocol/utils/bytes_cast.hpp>

#include "connection/connection.hpp"

#include <nlohmann/json.hpp>

#include "connection/controller/connection_controller.hpp"
#include "database/database.hpp"
#include "sockets/epoll_socket.hpp"

namespace
{
    nlohmann::json bytesToParsedJson(std::span<std::byte> payload_bytes)
    {
        return nlohmann::json::parse(bytesToString(payload_bytes));
    }
}

std::expected<void, Error> package_handler(Package& package, Connection& connection, ConnectionController& connection_controller, Database& database, SendQueue& send_queue, Storage& storage, EpollSocket& epoll_socket)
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
                    nlohmann::json json_payload = nlohmann::json::parse(package.data);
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
                        std::vector<std::byte> payload_bytes = stringToBytes(payload);
                        Send send = Send::create_package(Err,package.id,payload_bytes);
                        send_queue.add(connection.get_connection_id(),std::move(send));
                        if (auto added = epoll_socket.mod(connection.get_socket().get_fd(), EPOLLIN | EPOLLOUT); !added.has_value())
                        {
                            return std::unexpected{added.error()};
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
                        std::vector<std::byte> payload_bytes = stringToBytes(payload);
                        Send send = Send::create_package(Login,package.id,payload_bytes);
                        send_queue.add(connection.get_connection_id(),std::move(send));
                        if (auto added = epoll_socket.mod(connection.get_socket().get_fd(), EPOLLIN | EPOLLOUT); !added.has_value())
                        {
                            return std::unexpected{added.error()};
                        }
                        return {};
                    }
                    nlohmann::json json_payload;
                    json_payload["error"] = "uncorrected login or password";
                    std::string payload = json_payload.dump();
                    std::vector<std::byte> payload_bytes = stringToBytes(payload);
                    Send send = Send::create_package(Err,package.id,payload_bytes);
                    send_queue.add(connection.get_connection_id(),std::move(send));
                    if (auto added = epoll_socket.mod(connection.get_socket().get_fd(), EPOLLIN | EPOLLOUT); !added.has_value())
                    {
                        return std::unexpected{added.error()};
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
                    std::vector<std::byte> payload_bytes = stringToBytes(payload);
                    Send send = Send::create_package(Err,package.id,payload_bytes);
                    send_queue.add(connection.get_connection_id(),std::move(send));
                    if (auto added_to_epoll = epoll_socket.mod(connection.get_socket().get_fd(), EPOLLIN | EPOLLOUT); !added_to_epoll.has_value())
                    {
                        return std::unexpected{added_to_epoll.error()};
                    }
                    return {};
                } else
                {
                    nlohmann::json json_payload;
                    json_payload["id"] = added.value().first;
                    json_payload["login"] = login;
                    json_payload["admin"] = added.value().second;
                    std::string payload = json_payload.dump();
                    std::vector<std::byte> payload_bytes = stringToBytes(payload);
                    Send send = Send::create_package(Register,package.id,payload_bytes);
                    send_queue.add(connection.get_connection_id(),std::move(send));
                    if (auto added_to_epoll = epoll_socket.mod(connection.get_socket().get_fd(), EPOLLIN | EPOLLOUT); !added_to_epoll.has_value())
                    {
                        return std::unexpected{added_to_epoll.error()};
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
                std::vector<std::byte> payload_bytes = stringToBytes(payload);
                Send send = Send::create_package(Err,package.id,payload_bytes);
                send_queue.add(connection.get_connection_id(),std::move(send));
                if (auto added_to_epoll = epoll_socket.mod(connection.get_socket().get_fd(), EPOLLIN | EPOLLOUT); !added_to_epoll.has_value())
                {
                    return std::unexpected{added_to_epoll.error()};
                }
                return {};
            }
        }
    }

    switch (package.type)
    {
        case Ping:
        {
            std::vector<std::byte> payload_bytes;
            Send send = Send::create_package(Pong,package.id,payload_bytes);
            send_queue.add(connection.get_connection_id(),std::move(send));
            if (auto added_to_epoll = epoll_socket.mod(connection.get_socket().get_fd(), EPOLLIN | EPOLLOUT); !added_to_epoll.has_value())
            {
                return std::unexpected{added_to_epoll.error()};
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
            std::vector<std::byte> payload_bytes = stringToBytes(payload);
            Send send = Send::create_package(Err,package.id,payload_bytes);
            send_queue.add(connection.get_connection_id(),std::move(send));
            if (auto added_to_epoll = epoll_socket.mod(connection.get_socket().get_fd(), EPOLLIN | EPOLLOUT); !added_to_epoll.has_value())
            {
                return std::unexpected{added_to_epoll.error()};
            }
            return {};
        }
    }
}
