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

#include "cloudlet-client/core/gateways/i_requests_queue_gateway.hpp"
#include "cloudlet-protocol/utils/bytes_cast.hpp"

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
std::expected<void, CoreError> Connection::send(IRequestsQueueGateway& requests_queue)
{
    while (!send_queue.get(connection_id_).empty())
    {
        if (!send_initialized_)
        {
            auto& next_send = send_queue.get(connection_id_).front();
            send_total_length_ = next_send.total_length;
            std::memcpy(send_total_length_buffer_.data(), asBytes(send_total_length_).data(), send_total_length_buffer_.size());
            std::memcpy(send_id_buffer_.data(), asBytes(next_send.id).data(), send_id_buffer_.size());
            send_package_type_ = next_send.package_type;
            send_header_buffer_ = next_send.package_header;

            if (send_package_type_ == File)
            {
                ifs_ = std::move(next_send.file_stream);
                const std::uint64_t file_header_size = next_send.header_size;
                std::memcpy(send_file_header_length_buffer_.data(), asBytes(file_header_size).data(),send_file_header_length_buffer_.size());

                if (!ifs_.is_open())
                {
                    return std::unexpected{CoreError{.type = CANT_OPEN_FILE, .message = "cannot open file."}};
                }
            }

            send_initialized_ = true;
        }
        if (send_connection_state_ == SendConnectionState::TotalLength)
        {
            if (auto sent = sendPart(ssl_,send_total_length_buffer_,sent_total_length_bytes_); !sent.has_value())
            {
                if (sent.error().type == ProtocolErrorType::ConnectionClosed)
                {
                    return std::unexpected{CoreError{.type = CONNECTION_CLOSED, .message = sent.error().message}};
                }
                if (sent.error().type == ProtocolErrorType::WouldBlock)
                {
                    return {};
                }
                return std::unexpected{CoreError{.type = SendError, . message = sent.error().message}};
            } else
            {
                sent_total_length_bytes_ += sent.value();
                if (sent_total_length_bytes_ == send_total_length_buffer_.size())
                {
                    send_connection_state_ = SendConnectionState::TotalHeader;
                }
                continue;
            }
        }
        if (send_connection_state_ == SendConnectionState::TotalHeader)
        {
            if (sent_total_header_bytes_ == 0)
            {
                if (auto sent = sendPart(ssl_,asBytes(send_package_type_),0); !sent.has_value())
                {
                    if (sent.error().type == ProtocolErrorType::ConnectionClosed)
                    {
                        return std::unexpected{Error{.type = CONNECTION_CLOSED, .message = sent.error().message}};
                    }
                    if (sent.error().type == ProtocolErrorType::WouldBlock)
                    {
                        return {};
                    }
                    return std::unexpected{Error{.type = SendError, . message = sent.error().message}};
                } else
                {
                    sent_total_header_bytes_ += sent.value();
                }
                continue;
            }

            if (auto sent = sendPart(ssl_,send_id_buffer_,sent_total_header_bytes_ - 1); !sent.has_value())
            {
                if (sent.error().type == ProtocolErrorType::ConnectionClosed)
                {
                    return std::unexpected{CoreError{.type = CONNECTION_CLOSED, .message = sent.error().message}};
                }
                if (sent.error().type == ProtocolErrorType::WouldBlock)
                {
                    return {};
                }
                return std::unexpected{CoreError{.type = SendError, . message = sent.error().message}};
            } else
            {
                sent_total_header_bytes_ += sent.value();
                if (sent_total_header_bytes_ == send_id_buffer_.size() + 1)
                {
                    if (send_package_type_ != File)
                    {
                        send_connection_state_ = SendConnectionState::PackagePayload;
                    } else
                    {
                        send_connection_state_ = SendConnectionState::FileHeaderLength;
                    }
                    continue;
                }
            }
        }
        if (send_connection_state_ == SendConnectionState::PackagePayload)
        {
            if (send_header_buffer_.empty())
            {
                send_connection_state_ = SendConnectionState::ProcessPackage;
                continue;
            }

            if (auto sent = sendPart(ssl_,send_header_buffer_,sent_header_bytes_); !sent.has_value())
            {
                if (sent.error().type == ProtocolErrorType::ConnectionClosed)
                {
                    return std::unexpected{CoreError{.type = CONNECTION_CLOSED, .message = sent.error().message}};
                }
                if (sent.error().type == ProtocolErrorType::WouldBlock)
                {
                    return {};
                }
                return std::unexpected{CoreError{.type = SendError, . message = sent.error().message}};
            } else
            {
                sent_header_bytes_ += sent.value();
                if (sent_header_bytes_ == send_header_buffer_.size())
                {
                    send_connection_state_ = SendConnectionState::ProcessPackage;
                }
                continue;
            }
        }
        if (send_connection_state_ == SendConnectionState::FileHeaderLength)
        {
            if (auto sent = sendPart(ssl_,send_file_header_length_buffer_,sent_file_header_length_bytes_); !sent.has_value())
            {
                if (sent.error().type == ProtocolErrorType::ConnectionClosed)
                {
                    return std::unexpected{CoreError{.type = CONNECTION_CLOSED, .message = sent.error().message}};
                }
                if (sent.error().type == ProtocolErrorType::WouldBlock)
                {
                    return {};
                }
                return std::unexpected{CoreError{.type = SendError, . message = sent.error().message}};
            } else
            {
                sent_file_header_length_bytes_ += sent.value();
                if (sent_file_header_length_bytes_ == send_file_header_length_buffer_.size())
                {
                    send_connection_state_ = SendConnectionState::FileHeader;
                    continue;
                }
            }
        }
        if (send_connection_state_ == SendConnectionState::FileHeader)
        {
            if (auto sent = sendPart(ssl_,send_header_buffer_,sent_header_bytes_); !sent.has_value())
            {
                if (sent.error().type == ProtocolErrorType::ConnectionClosed)
                {
                    return std::unexpected{CoreError{.type = CONNECTION_CLOSED, .message = sent.error().message}};
                }
                if (sent.error().type == ProtocolErrorType::WouldBlock)
                {
                    return {};
                }
                return std::unexpected{CoreError{.type = SendError, . message = sent.error().message}};
            } else
            {
                sent_header_bytes_ += sent.value();
                if (sent_header_bytes_ == send_header_buffer_.size())
                {
                    send_connection_state_ = SendConnectionState::FilePayload;
                }
                continue;
            }
        }
        if (send_connection_state_ == SendConnectionState::FilePayload)
        {
            const std::uint64_t file_size = send_queue.get(connection_id_).front().file_size;
            if (sent_file_payload_bytes_ == file_size)
            {
                send_connection_state_ = SendConnectionState::FileProcessPackage;
                continue;
            }

            if (sent_file_buffer_bytes_ == send_file_buffer_size_)
            {
                const auto remaining_file_bytes = file_size - sent_file_payload_bytes_;
                const auto bytes_to_read = static_cast<std::streamsize>(
                    std::min<std::uint64_t>(remaining_file_bytes, send_file_buffer_.size()));
                ifs_.read(reinterpret_cast<char*>(send_file_buffer_.data()), bytes_to_read);
                send_file_buffer_size_ = static_cast<std::size_t>(ifs_.gcount());
                sent_file_buffer_bytes_ = 0;

                if (send_file_buffer_size_ == 0)
                {
                    return std::unexpected{CoreError{.type = SendError, .message = "cannot read file."}};
                }
            }

            const std::span<const std::byte> file_chunk{send_file_buffer_.data(), send_file_buffer_size_};
            if (auto sent = sendPart(ssl_,file_chunk,sent_file_buffer_bytes_); !sent.has_value())
            {
                if (sent.error().type == ProtocolErrorType::ConnectionClosed)
                {
                    return std::unexpected{CoreError{.type = CONNECTION_CLOSED, .message = sent.error().message}};
                }
                if (sent.error().type == ProtocolErrorType::WouldBlock)
                {
                    return {};
                }
                return std::unexpected{CoreError{.type = SendError, . message = sent.error().message}};
            } else
            {
                sent_file_buffer_bytes_ += sent.value();
                sent_file_payload_bytes_ += sent.value();
                if (sent_file_buffer_bytes_ == send_file_buffer_size_)
                {
                    send_file_buffer_size_ = 0;
                    sent_file_buffer_bytes_ = 0;
                }
                if (sent_file_payload_bytes_ == file_size)
                {
                    send_connection_state_ = SendConnectionState::FileProcessPackage;
                }
                continue;
            }
        }
        if (send_connection_state_ == SendConnectionState::FileProcessPackage)
        {
            // TODO !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
            // TODO IF CONNECTION LOST BUT FILE NOT FULLY DOWNLOADED WE MUST DELETE WHIS FILE!!!
            // TODO !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
            reset_send_state();
            continue;
        }
        if (send_connection_state_ == SendConnectionState::ProcessPackage)
        {
            reset_send_state();
            continue;
        }
    }

    return std::unexpected{CoreError{.type = WOULD_STOP_EPOLLOUT, .message = "stop epollout."}};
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
