#include <cloudlet-server/handlers/package_handler.hpp>

#include <iostream>
#include <cloudlet-protocol/utils/bytes_cast.hpp>

#include <cloudlet-server/connection/connection.hpp>

#include <nlohmann/json.hpp>

#include <cloudlet-server/connection/controller/connection_controller.hpp>
#include <cloudlet-server/database/database.hpp>
#include <cloudlet-server/sockets/epoll_socket.hpp>

namespace
{
    nlohmann::json bytesToParsedJson(std::span<std::byte> payload_bytes)
    {
        return nlohmann::json::parse(bytesToString(payload_bytes));
    }

    std::expected<void, ServerError> handle_error(Package &package, Connection &connection,
                                            ISendQueueGateway &send_queue,
                                            EpollSocket &epoll_socket,
                                            std::string message)
    {
        // DON'T KILL CONNECTION (ACCEPTING IN HIGH LEVEL)
        nlohmann::json json_payload;
        json_payload["message"] = message;
        std::string payload = json_payload.dump();
        std::vector<std::byte> payload_bytes = stringToBytes(payload);
        Send send = Send::create_package(PackageType::ERR, package.id, payload_bytes);
        send_queue.add(connection.get_connection_id(), std::move(send));
        if (auto added_to_epoll = epoll_socket.mod(connection.get_socket().get_fd(), EPOLLIN | EPOLLOUT); !
            added_to_epoll.has_value())
        {
            return std::unexpected{added_to_epoll.error()};
        }
        return {};
    }

    std::expected<void, ServerError> handle_login(Package &package, Connection &connection,
                                            IDatabaseGateway &database, ISendQueueGateway &send_queue,
                                            EpollSocket &epoll_socket, ICrypto& crypto)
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
            return std::unexpected{ServerError::create(ErrType::PARSE_PACKAGE_PAYLOAD_ERROR, e.what())};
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
            if (auto argon = crypto.argon2id(password, get.value().value().salt); !argon.has_value())
            {
                return std::unexpected{argon.error()};
            } else
            {
                if (get.value().value().password_hash == argon.value())
                {
                    connection.set_account_id(get.value().value().id);
                    nlohmann::json json_payload;
                    to_json_without_password(json_payload, get.value().value());
                    std::string payload = json_payload.dump();
                    Send send = Send::create_package(PackageType::LOGIN, package.id, stringToBytes(payload));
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
    }

    std::expected<void, ServerError> handle_register(Package &package, Connection &connection,
                                               IDatabaseGateway &database, ISendQueueGateway &send_queue,
                                               EpollSocket &epoll_socket, ICrypto& crypto)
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
            return std::unexpected{ServerError::create(ErrType::PARSE_PACKAGE_PAYLOAD_ERROR, e.what())};
        }

        std::vector<std::uint8_t> salt(32);
        if (auto r = crypto.random_bytes(salt); !r.has_value()) return std::unexpected{r.error()};
        if (auto argon = crypto.argon2id(password, salt); !argon.has_value())
        {
            return std::unexpected{argon.error()};
        } else
        {
            if (auto added = database.addUser(login, salt, argon.value()); !added.has_value())
            {
                std::cout << added.error().message << std::endl;
                return handle_error(package, connection, send_queue, epoll_socket, "database error");
            } else
            {
                connection.set_account_id(added.value().id);
                nlohmann::json json_payload;
                to_json_without_password(json_payload, added.value());
                std::string payload = json_payload.dump();
                Send send = Send::create_package(PackageType::REGISTER, package.id, stringToBytes(payload));
                send_queue.add(connection.get_connection_id(), std::move(send));
                if (auto added_to_epoll = epoll_socket.mod(connection.get_socket().get_fd(), EPOLLIN | EPOLLOUT); !
                    added_to_epoll.has_value())
                {
                    return std::unexpected{added_to_epoll.error()};
                }
                return {};
            }
        }
    }

    std::expected<void, ServerError> handle_ping(Package &package, Connection &connection,
                                           ISendQueueGateway &send_queue,
                                           EpollSocket &epoll_socket)
    {
        std::vector<std::byte> payload_bytes;
        Send send = Send::create_package(PackageType::PONG, package.id, payload_bytes);
        send_queue.add(connection.get_connection_id(), std::move(send));
        if (auto added_to_epoll = epoll_socket.mod(connection.get_socket().get_fd(), EPOLLIN | EPOLLOUT); !
            added_to_epoll.has_value())
        {
            return std::unexpected{added_to_epoll.error()};
        }
        return {};
    }

    std::expected<void, ServerError> handle_file(Package &package, Connection &connection,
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
            return std::unexpected{ServerError::create(ErrType::PARSE_ERROR, e.what())};
        }
        if (auto added = database.addFile(connection.get_account_id(), filesize, path); !added.has_value())
        {
            return handle_error(package, connection, send_queue, epoll_socket,
                                "unavailable package type: " + added.error().message);
        } else
        {
            nlohmann::json json_payload = added.value();
            std::string payload = json_payload.dump();
            Send send = Send::create_package(PackageType::FILE_INFO, package.id, stringToBytes(payload));
            send_queue.add(connection.get_connection_id(), std::move(send));
            if (auto modded = epoll_socket.mod(connection.get_socket().get_fd(), EPOLLIN | EPOLLOUT); !modded.
                has_value())
            {
                return std::unexpected{modded.error()};
            }
            return {};
        }
        return {};
    }

    std::expected<void, ServerError> handle_file_info(Package &package, Connection &connection, IDatabaseGateway &database,
                                                ISendQueueGateway &send_queue, EpollSocket &epoll_socket, IStorageGateway& storage)
    {
        std::string path;
        // todo here will be token also
        try
        {
            nlohmann::json json = bytesToParsedJson(package.data);
            path = json["path"].get<std::string>();
        } catch (nlohmann::json::exception& e)
        {
            return std::unexpected{ServerError::create(ErrType::PARSE_ERROR, e.what())};
        }
        if (auto permissions = database.hasUserPermissionsToFile(connection.get_account_id(),path); !permissions.has_value())
        {
            return std::unexpected{permissions.error()};
        } else
        {
            if (permissions.value())
            {
                nlohmann::json json_payload;
                json_payload["path"] = path;
                std::string json_payload_string = json_payload.dump();
                if (auto fstream = storage.open_ro(connection.get_account_id(), path); !fstream.has_value())
                {
                    return std::unexpected{fstream.error()};
                } else
                {
                    Send send = Send::create_file_package(PackageType::FILE, package.id,
                                                          stringToBytes(json_payload_string), std::move(fstream.value().fstream),
                                                          std::filesystem::file_size(std::filesystem::path(fstream.value().path)),
                                                          path);
                    send_queue.add(connection.get_connection_id(), std::move(send));
                    if (auto modded = epoll_socket.mod(connection.get_socket().get_fd(), EPOLLIN | EPOLLOUT); !modded.
                has_value())
                    {
                        return std::unexpected{modded.error()};
                    }
                    return {};
                }
            }
                   return handle_error(package,connection,send_queue,epoll_socket,"you dont have permissions to use this file");
            }
        }
}

std::expected<void, ServerError> package_handler(Package& package, Connection& connection,
    IConnectionControllerGateway& connection_controller, IDatabaseGateway& database, ISendQueueGateway& send_queue,
    IStorageGateway& storage, EpollSocket& epoll_socket, ICrypto& crypto, std::uintmax_t filesize)
{
    if (connection.get_account_id() == 0)
    {
        switch (package.type)
        {
            case PackageType::LOGIN:
            {
                return handle_login(package,connection,database,send_queue,epoll_socket,crypto);
            }
            case PackageType::REGISTER:
            {
                return handle_register(package,connection,database,send_queue,epoll_socket, crypto);
            }
            default:
            {
                return handle_error(package,connection,send_queue,epoll_socket,"uncorrected data");
            }
        }
    }

    switch (package.type)
    {
        case PackageType::PING:
        {
            return handle_ping(package,connection,send_queue,epoll_socket);
        }
        case PackageType::PONG:
        {
            // now we already updated our activity
            return {};
        }
        case PackageType::FILE:
        {
            return handle_file(package,connection,database,send_queue,epoll_socket,filesize);
        }
        case PackageType::FILE_INFO:
        {
            return handle_file_info(package,connection,database,send_queue,epoll_socket,storage);
        }
        default:
        {
            return handle_error(package,connection,send_queue,epoll_socket,"uncorrected data");
        }
    }
}
