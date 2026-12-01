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

    std::expected<void, Error> handle_error(Package &package, Connection &connection,
                                            ISendQueueGateway &send_queue,
                                            EpollSocket &epoll_socket,
                                            std::string message)
    {
        // DON'T KILL CONNECTION (ACCEPTING IN HIGH LEVEL)
        nlohmann::json json_payload;
        json_payload["error"] = message;
        std::string payload = json_payload.dump();
        std::vector<std::byte> payload_bytes = stringToBytes(payload);
        Send send = Send::create_package(PackageType::Err, package.id, payload_bytes);
        send_queue.add(connection.get_connection_id(), std::move(send));
        if (auto added_to_epoll = epoll_socket.mod(connection.get_socket().get_fd(), EPOLLIN | EPOLLOUT); !
            added_to_epoll.has_value())
        {
            return std::unexpected{added_to_epoll.error()};
        }
        return {};
    }

    std::expected<void, Error> handle_login(Package &package, Connection &connection,
                                            IDatabaseGateway &database, ISendQueueGateway &send_queue,
                                            EpollSocket &epoll_socket)
    {
        std::string login;
        std::string password;
        try
        {
            nlohmann::json json_payload = nlohmann::json::parse(package.data);
            login = json_payload["login"].get<std::string>();
            password = json_payload["password"].get<std::string>();
        } catch (nlohmann::json::exception &e)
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
                return handle_error(package, connection, send_queue, epoll_socket, "uncorrected login or password");
            }
            if (get.value().value().password == password)
            {
                connection.set_account_id(get.value().value().id);
                nlohmann::json json_payload;
                to_json_without_password(json_payload, get.value().value());
                std::string payload = json_payload.dump();
                Send send = Send::create_package(PackageType::Login, package.id, stringToBytes(payload));
                send_queue.add(connection.get_connection_id(), std::move(send));
                if (auto added = epoll_socket.mod(connection.get_socket().get_fd(), EPOLLIN | EPOLLOUT); !added.
                    has_value())
                {
                    return std::unexpected{added.error()};
                }
                return {};
            }

            return handle_error(package, connection, send_queue, epoll_socket, "uncorrected login or password");
        }
    }

    std::expected<void, Error> handle_register(Package &package, Connection &connection,
                                               IDatabaseGateway &database, ISendQueueGateway &send_queue,
                                               EpollSocket &epoll_socket)
    {
        std::string login;
        std::string password;
        try
        {
            nlohmann::json json_payload = bytesToParsedJson(package.data);
            login = json_payload["login"].get<std::string>();
            password = json_payload["password"].get<std::string>();
        } catch (nlohmann::json::exception &e)
        {
            return std::unexpected{Error{.type = ParsePackagePayloadError, .message = e.what()}};
        }
        if (auto added = database.addUser(login, password); !added.has_value())
        {
            return handle_error(package, connection, send_queue, epoll_socket, "database error");
        } else
        {
            connection.set_account_id(added.value().id);
            nlohmann::json json_payload;
            to_json_without_password(json_payload, added.value());
            std::string payload = json_payload.dump();
            Send send = Send::create_package(PackageType::Register, package.id, stringToBytes(payload));
            send_queue.add(connection.get_connection_id(), std::move(send));
            if (auto added_to_epoll = epoll_socket.mod(connection.get_socket().get_fd(), EPOLLIN | EPOLLOUT); !
                added_to_epoll.has_value())
            {
                return std::unexpected{added_to_epoll.error()};
            }
            return {};
        }
    }

    std::expected<void, Error> handle_ping(Package &package, Connection &connection,
                                           ISendQueueGateway &send_queue,
                                           EpollSocket &epoll_socket)
    {
        std::vector<std::byte> payload_bytes;
        Send send = Send::create_package(PackageType::Pong, package.id, payload_bytes);
        send_queue.add(connection.get_connection_id(), std::move(send));
        if (auto added_to_epoll = epoll_socket.mod(connection.get_socket().get_fd(), EPOLLIN | EPOLLOUT); !
            added_to_epoll.has_value())
        {
            return std::unexpected{added_to_epoll.error()};
        }
        return {};
    }

    std::expected<void, Error> handle_file(Package &package, Connection &connection,
                                           IDatabaseGateway &database, ISendQueueGateway &send_queue,
                                           EpollSocket &epoll_socket,
                                           std::uintmax_t filesize)
    {
        std::string path;
        try
        {
            nlohmann::json json = bytesToParsedJson(package.data);
            path = json["path"].get<std::string>();
        } catch (nlohmann::json::exception &e)
        {
            return std::unexpected{Error{.type = PARSE_ERROR, .message = e.what()}};
        }
        if (auto added = database.addFile(connection.get_account_id(), filesize, path); !added.has_value())
        {
            return handle_error(package, connection, send_queue, epoll_socket,
                                "unavailable package type: " + added.error().message);
        } else
        {
            nlohmann::json json_payload = added.value();
            std::string payload = json_payload.dump();
            Send send = Send::create_package(PackageType::FileInfo, package.id, stringToBytes(payload));
            send_queue.add(connection.get_connection_id(), std::move(send));
            if (auto modded = epoll_socket.mod(connection.get_socket().get_fd(), EPOLLIN | EPOLLOUT); !added.
                has_value())
            {
                return std::unexpected{modded.error()};
            }
            return {};
        }
        return {};
    }
}

std::expected<void, Error> package_handler(Package& package, Connection& connection, IConnectionControllerGateway& connection_controller, IDatabaseGateway& database, ISendQueueGateway& send_queue, IStorageGateway& storage, EpollSocket& epoll_socket, std::uintmax_t filesize)
{
    if (connection.get_account_id() == 0)
    {
        switch (package.type)
        {
            case PackageType::Login:
            {
                return handle_login(package,connection,database,send_queue,epoll_socket);
            }
            case PackageType::Register:
            {
                return handle_register(package,connection,database,send_queue,epoll_socket);
            }
            default:
            {
                return handle_error(package,connection,send_queue,epoll_socket,"uncorrected data");
            }
        }
    }

    switch (package.type)
    {
        case PackageType::Ping:
        {
            return handle_ping(package,connection,send_queue,epoll_socket);
        }
        case PackageType::Pong:
        {
            // now we already updated our activity
            return {};
        }
        case PackageType::File:
        {
            return handle_file(package,connection,database,send_queue,epoll_socket,filesize);
        }
        default:
        {
            return handle_error(package,connection,send_queue,epoll_socket,"uncorrected data");
        }
    }
}
