//
// Created by arch on 10/29/26.
//

#include "connection.hpp"

#include <cstring>
#include <expected>
#include <iostream>
#include <ostream>
#include <arpa/inet.h>
#include <cloudlet-client/core/network/domain/socket.hpp>
#include <netinet/in.h>
#include <openssl/ssl.h>
#include <sys/socket.h>

#include "cloudlet-client/core/domain/error/core_error.hpp"
#include "cloudlet-protocol/recv/recv.hpp"
#include "cloudlet-protocol/send/send.hpp"
#include "cloudlet-protocol/utils/recv_frame.hpp"
#include "cloudlet-protocol/utils/send_frame.hpp"
#include <cloudlet-protocol/error/protocol_error.hpp>

Connection::~Connection()
{
    SSL_shutdown(ssl_);
    SSL_free(ssl_);
    ssl_ = nullptr;
    socket_.reset();
}

std::expected<void,CoreError> Connection::connect(std::string &path_to_CA_file, std::string &ip_address, std::uint16_t host)
{
    Socket socket{::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)};

    if (!socket.is_valid())
    {
        return std::unexpected{CoreError{.type = SocketFailed, .message = "can't create client socket."}};
    }

    sockaddr_in server_address;
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(host);

    if (inet_pton(AF_INET, ip_address.c_str(), &server_address.sin_addr) <= 0)
    {
        return std::unexpected{CoreError{.type = PtonError, .message = "invalid ip address."}};
    }

    if (::connect(socket.get_fd(), reinterpret_cast<sockaddr*>(&server_address), sizeof(server_address)) == -1)
    {
        return std::unexpected{CoreError{.type = TCPConnectionFailed, .message = "can't connect to server by tcp."}};
    }

    SSL_CTX* ctx = SSL_CTX_new(TLS_client_method());

    if (ctx == nullptr)
    {
        return std::unexpected{CoreError{.type = SSLCtxCreateFailed, .message = "can't create SSL context."}};
    }

    SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION);

    if (SSL_CTX_load_verify_locations(ctx, path_to_CA_file.c_str(), nullptr) <= 0)
    {
        SSL_CTX_free(ctx);
        return std::unexpected{CoreError{.type = LoadCAFileFailed, .message = "can't load CA file."}};
    }

    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, nullptr);

    SSL* ssl = SSL_new(ctx);

    SSL_set_fd(ssl, socket.get_fd());

    SSL_set1_host(ssl, ip_address.c_str());

    if (SSL_connect(ssl) == -1)
    {
        SSL_free(ssl);
        SSL_CTX_free(ctx);
        return std::unexpected{CoreError{.type = SSLHandshakeFailed, .message = "can't connect to server by tls."}};
    }

    socket.make_nonblocking();

    ctx_ = std::move(ctx);
    socket_ = std::move(socket);
    ssl_ = std::move(ssl);

    return {};
}

// use sendFrame (while not all sent)
std::expected<void, CoreError> Connection::send(std::span<std::byte> payload)
{
    if (auto sent = sendFrame(ssl_,payload); !sent.has_value())
    {
        if (sent.error().type == ProtocolErrorType::ConnectionClosed)
        {
            return std::unexpected{CoreError{.type = ConnectionClosed, .message = sent.error().message}};
        }
        return std::unexpected{CoreError{.type = SentError, .message = sent.error().message}};
    }
    return {};
}

std::expected<void, CoreError> Connection::recv(IPackageTracer& package_tracer)
{
    if (auto received = recvPart(ssl_,base_receive_buffer_); !received.has_value())
    {
        if (received.error().type == ProtocolErrorType::ConnectionClosed)
        {
            return std::unexpected{CoreError{.type = ConnectionClosed, .message = "connection closed."}};
        }
        if (received.error().type != ProtocolErrorType::WouldBlock)
        {
            return std::unexpected{CoreError{.type = RecvError, .message = received.error().message}};
        }
        return {};
    } else
    {
        std::uint64_t cursor{0};
        while (cursor < received.value())
        {
            if (state_ == ConnectionState::Length)
            {
                length_buffer_[length_received_] = base_receive_buffer_[cursor];
                ++length_received_;
                if (length_received_ == length_buffer_.size())
                {
                    std::memcpy(&length_,length_buffer_.data(),sizeof(length_));
                    length_received_ = 0;
                    length_buffer_ = {};
                    payload_buffer_.resize(length_);
                    state_ = ConnectionState::Payload;
                }
                ++cursor;
                continue;
            }
            if (state_ == ConnectionState::Payload)
            {
                payload_buffer_[payload_received_] = base_receive_buffer_[cursor];
                ++payload_received_;
                if (payload_received_ == payload_buffer_.size())
                {
                    payload_received_ = 0;
                    state_ = ConnectionState::Ready;
                }
                ++cursor;
            }
            if (state_ == ConnectionState::Ready)
            {
                state_ = ConnectionState::Length;
                if (auto traced = package_tracer.trace(payload_buffer_); !traced.has_value())
                {
                    payload_buffer_ = {};
                    return std::unexpected{traced.error()};
                }
                payload_buffer_ = {};
            }
        }
    }
    return {};
}

const Socket &Connection::get_socket() const
{
    return socket_;
}
