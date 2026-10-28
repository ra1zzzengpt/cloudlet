#include "connection.hpp"

#include <algorithm>
#include <cstring>
#include <iostream>
#include <ostream>
#include <utility>
#include <openssl/ssl.h>

#include "cloudlet-protocol/error/protocol_error.hpp"
#include "cloudlet-protocol/parsers/protocol_parser.hpp"
#include "cloudlet-protocol/recv/recv.hpp"
#include "cloudlet-protocol/utils/send_all.hpp"
#include "cloudlet-protocol/utils/send_frame.hpp"
#include "controller/connection_controller.hpp"
#include "database/database.hpp"
#include "handlers/package_handler.hpp"

Connection::Connection(Socket socket, SSL* ssl, std::string ip_address, std::uint16_t port, std::uint32_t connection_id) : socket_(
        std::move(socket)), ssl_(ssl), ip_address_(std::move(ip_address)), port_(port), account_id_(0),
    connection_id_(connection_id),
    connection_state_(ConnectionState::Length), received_length_bytes_(0), receive_length_buffer_({}), length_(0),
    received_payload_bytes_(0)
{
}

Connection::~Connection()
{
    SSL_free(ssl_);
}

Connection::Connection(Connection &&other)  noexcept : socket_(std::move(other.socket_)),
                                                       ssl_(std::exchange(other.ssl_, nullptr)),
                                                       ip_address_(std::move(other.ip_address_)), port_(other.port_),
                                                       account_id_(0),
                                                       connection_id_(other.connection_id_),
                                                       connection_state_(other.connection_state_),
                                                       received_length_bytes_(other.received_length_bytes_),
                                                       receive_length_buffer_(other.receive_length_buffer_),
                                                       length_(other.length_),
                                                       received_payload_bytes_(other.received_payload_bytes_) {}

Connection &Connection::operator=(Connection &&other) noexcept
{
    if (this != &other)
    {
        socket_ = std::move(other.socket_);
        ssl_ = std::exchange(other.ssl_, nullptr);
    }
    return *this;
}

Socket& Connection::get_socket()
{
    return socket_;
}

SSL* Connection::get_ssl()
{
    return ssl_;
}

std::uint32_t Connection::get_connection_id()
{
    return connection_id_;
}


// Handling your connection
// Starting from receiving length bytes to buffer (8 bytes)
std::expected<void, Error> Connection::handle_connection(ConnectionController& controller, Database& database)
{
    // base buffer only for 1024 bytes
    std::array<std::byte,1024> buffer;

    if (const auto sent = recvPart(ssl_, buffer); !sent.has_value())
    {
        if (sent.error().type == ProtocolErrorType::ConnectionClosed)
        {
            controller.remove_connection(connection_id_);
            return {};
        }
        if (sent.error().type != ProtocolErrorType::WouldBlock)
        {
            return std::unexpected{Error{.type = RecvConnection, .message = sent.error().message}};
        }
        return {};
    } else
    {
        last_activity_ = std::chrono::system_clock::now();
        std::uint32_t cursor{0};
        while (cursor < sent.value())
        {
            if (connection_state_ == ConnectionState::Length)
            {
                receive_length_buffer_[received_length_bytes_] = buffer[cursor];
                ++received_length_bytes_;
                if (received_length_bytes_ == receive_length_buffer_.size())
                {
                    std::memcpy(&length_,receive_length_buffer_.data(),sizeof(length_));
                    if (length_ < MINIMUM_PAYLOAD_SIZE || length_ > MAXIMUM_PAYLOAD_SIZE)
                    {
                        controller.remove_connection(connection_id_);
                        return std::unexpected{Error{.type = UnexpectedLength, .message = "very big length"}};
                    }
                    receive_payload_buffer_.resize(length_);
                    connection_state_ = ConnectionState::Payload;
                }
                cursor++;
                continue;
            }
            if (connection_state_ == ConnectionState::Payload)
            {
                if (received_payload_bytes_ == 0)
                {
                    PackageType type = static_cast<PackageType>(static_cast<std::uint8_t>(buffer[cursor]));
                    if (account_id_ == 0 && (type != Login && type != Register))
                    {
                        controller.remove_connection(connection_id_);
                        return std::unexpected{Error{.type = UnablePackage, .message = "try to send unable package"}};
                    }
                }
                receive_payload_buffer_[received_payload_bytes_] = buffer[cursor];
                ++received_payload_bytes_;
                if (received_payload_bytes_ == length_)
                {
                    connection_state_ = ConnectionState::ReadyToProcess;
                    received_length_bytes_ = 0;
                    received_payload_bytes_ = 0;
                }
                cursor++;
            }
            if (connection_state_ == ConnectionState::ReadyToProcess)
            {
                if (auto decoded = decode_package(receive_payload_buffer_); !decoded.has_value())
                {
                    controller.remove_connection(connection_id_);
                    return std::unexpected{Error{.type = DecodeError, .message = decoded.error().message}};
                } else
                {
                    if (auto handled = package_handler(decoded.value(), *this, controller, database); !handled.has_value())
                    {
                        receive_length_buffer_ = {};
                        receive_payload_buffer_ = {};
                        connection_state_ = ConnectionState::Length;
                        return std::unexpected{handled.error()};
                    }
                }
                connection_state_ = ConnectionState::Length;
                receive_length_buffer_ = {};
                receive_payload_buffer_ = {};
                length_ = 0;
            }
        }
    }

    return {};
}

std::uint32_t Connection::get_account_id()
{
    return account_id_;
}

std::expected<void, Error> Connection::send(Package& package, ConnectionController& connection_controller)
{
    if (auto encoded = encode_package(package); !encoded.has_value())
    {
        return std::unexpected{Error{.type = SendError, .message = encoded.error().message}};
    } else
    {
        if (auto sent = sendFrame(ssl_, encoded.value()); !sent.has_value())
        {
            if (sent.error().type == ProtocolErrorType::ConnectionClosed)
            {
                connection_controller.remove_connection(connection_id_);
            }
            return std::unexpected{Error{.type = SendError, .message = sent.error().message}};
        }
    }
    return {};
}

void Connection::set_account_id(std::uint32_t new_id)
{
    account_id_ = new_id;
}

std::chrono::system_clock::time_point Connection::get_last_activity()
{
    return last_activity_;
}
