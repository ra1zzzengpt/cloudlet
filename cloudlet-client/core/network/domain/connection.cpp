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
#include <nlohmann/json.hpp>

#include "cloudlet-client/core/domain/error/core_error.hpp"
#include "cloudlet-protocol/recv/recv.hpp"
#include "cloudlet-protocol/send/send.hpp"
#include <cloudlet-protocol/error/protocol_error.hpp>

#include "cloudlet-client/core/gateways/i_local_storage_gateway.hpp"
#include "cloudlet-client/core/gateways/i_packages_queue_gateway.hpp"
#include "cloudlet-client/core/infrastructure/storage_controller.hpp"
#include "cloudlet-protocol/utils/bytes_cast.hpp"

Connection::~Connection()
{
    SSL_shutdown(ssl_);
    SSL_free(ssl_);
    ssl_ = nullptr;
    socket_.reset();
}

void Connection::reset_recv_state()
{
    if (ofs_.is_open())
    {
        ofs_.close();
    }

    recv_connection_state_ = RecvConnectionState::TotalLength;
    recv_package_type_ = PackageType::NonState;
    header_received_bytes_ = 0;
    recv_id_ = 0;
    recv_id_buffer_.fill(std::byte{});
    recv_id_bytes_ = 0;
    total_length_received_ = 0;
    total_length_buffer_.fill(std::byte{});
    total_length_recv_ = 0;
    file_header_length_bytes_ = 0;
    file_header_length_buffer_.fill(std::byte{});
    file_header_length_ = 0;
    received_file_header_bytes_ = 0;
    file_header_buffer_.clear();
    received_file_bytes_ = 0;
    recv_file_payload_size_ = 0;
    recv_payload_bytes_ = 0;
    recv_payload_buffer_.clear();
    recv_file_path_.clear();
}

void Connection::reset_send_state()
{
    if (ifs_.is_open())
    {
        ifs_.close();
    }

    send_connection_state_ = SendConnectionState::TotalLength;
    send_initialized_ = false;
    send_package_type_ = PackageType::NonState;
    send_total_length_ = 0;
    send_total_length_buffer_.fill(std::byte{});
    sent_total_length_bytes_ = 0;
    send_id_buffer_.fill(std::byte{});
    sent_total_header_bytes_ = 0;
    send_header_buffer_.clear();
    sent_header_bytes_ = 0;
    send_file_header_length_buffer_.fill(std::byte{});
    sent_file_header_length_bytes_ = 0;
    sent_file_payload_bytes_ = 0;
    send_file_buffer_.fill(std::byte{});
    send_file_buffer_size_ = 0;
    sent_file_buffer_bytes_ = 0;
    file_send_callback_ = nullptr;
}

std::expected<void,CoreError> Connection::connect(std::string &path_to_CA_file, std::string &ip_address, std::uint16_t host)
{
    Socket socket{::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)};

    if (!socket.is_valid())
    {
        return std::unexpected{CoreError{.type = SOCKET_FAILED, .message = "can't create client socket."}};
    }

    sockaddr_in server_address;
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(host);

    if (inet_pton(AF_INET, ip_address.c_str(), &server_address.sin_addr) <= 0)
    {
        return std::unexpected{CoreError{.type = PTON_FAILED, .message = "invalid ip address."}};
    }

    if (::connect(socket.get_fd(), reinterpret_cast<sockaddr*>(&server_address), sizeof(server_address)) == -1)
    {
        return std::unexpected{CoreError{.type = TCP_CONNECTION_FAILED, .message = "can't connect to server by tcp."}};
    }

    SSL_CTX* ctx = SSL_CTX_new(TLS_client_method());

    if (ctx == nullptr)
    {
        return std::unexpected{CoreError{.type = SSL_CTX_CREATE_FAILED, .message = "can't create SSL context."}};
    }

    SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION);

    if (SSL_CTX_load_verify_locations(ctx, path_to_CA_file.c_str(), nullptr) <= 0)
    {
        SSL_CTX_free(ctx);
        return std::unexpected{CoreError{.type = LOAD_CA_FILE_FAILED, .message = "can't load CA file."}};
    }

    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, nullptr);

    SSL* ssl = SSL_new(ctx);

    SSL_set_fd(ssl, socket.get_fd());

    SSL_set1_host(ssl, ip_address.c_str());

    if (SSL_connect(ssl) == -1)
    {
        SSL_free(ssl);
        SSL_CTX_free(ctx);
        return std::unexpected{CoreError{.type = SSL_HANDSHAKE_FAILED, .message = "can't connect to server by tls."}};
    }

    socket.make_nonblocking();

    ctx_ = std::move(ctx);
    socket_ = std::move(socket);
    ssl_ = std::move(ssl);

    return {};
}

// use sendFrame (while not all sent)
std::expected<void, CoreError> Connection::send(IPackagesQueueGateway& packages_queue)
{
    while (!packages_queue.get_requests().empty())
    {
        if (!send_initialized_)
        {
            auto& next_send = packages_queue.get_requests().front();
            send_total_length_ = next_send.total_length;
            std::memcpy(send_total_length_buffer_.data(), asBytes(send_total_length_).data(), send_total_length_buffer_.size());
            std::memcpy(send_id_buffer_.data(), asBytes(next_send.id).data(), send_id_buffer_.size());
            send_package_type_ = next_send.package_type;
            send_header_buffer_ = next_send.package_header;

            if (send_package_type_ == PackageType::File)
            {
                file_send_callback_ = std::move(next_send.file_callback);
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
                return std::unexpected{CoreError{.type = SEND_ERROR, . message = sent.error().message}};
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
                        return std::unexpected{CoreError{.type = CONNECTION_CLOSED, .message = sent.error().message}};
                    }
                    if (sent.error().type == ProtocolErrorType::WouldBlock)
                    {
                        return {};
                    }
                    return std::unexpected{CoreError{.type = SEND_ERROR, .message = sent.error().message}};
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
                return std::unexpected{CoreError{.type = SEND_ERROR, .message = sent.error().message}};
            } else
            {
                sent_total_header_bytes_ += sent.value();
                if (sent_total_header_bytes_ == send_id_buffer_.size() + 1)
                {
                    if (send_package_type_ != PackageType::File)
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
                return std::unexpected{CoreError{.type = SEND_ERROR, .message = sent.error().message}};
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
                return std::unexpected{CoreError{.type = SEND_ERROR, .message = sent.error().message}};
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
                return std::unexpected{CoreError{.type = SEND_ERROR, .message = sent.error().message}};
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
            const std::uint64_t file_size = packages_queue.get_requests().front().file_size;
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
                    return std::unexpected{CoreError{.type = SEND_ERROR, .message = "cannot read file."}};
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
                    return std::unexpected{CoreError{.type = WOULD_BLOCK, .message = "temp blocking"}};
                }
                return std::unexpected{CoreError{.type = SEND_ERROR, . message = sent.error().message}};
            } else
            {
                sent_file_buffer_bytes_ += sent.value();
                sent_file_payload_bytes_ += sent.value();
                if (file_send_callback_ != nullptr)
                {
                    file_send_callback_(file_size,sent_file_payload_bytes_);
                }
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
            const auto id = packages_queue.get_requests().front().id;
            packages_queue.remove_request_queue(id);
            reset_send_state();
            continue;
        }
        if (send_connection_state_ == SendConnectionState::ProcessPackage)
        {
            const auto id = packages_queue.get_requests().front().id;
            packages_queue.remove_request_queue(id);
            reset_send_state();
            continue;
        }
    }

    return std::unexpected{CoreError{.type = WOULD_STOP_POLLOUT, .message = "stop epollout."}};
}

std::expected<void, CoreError> Connection::recv(IPackageTracer& package_tracer, StorageController& storage_gateway)
{
    if (const auto recv = recvPart(ssl_, base_recv_buffer_); !recv.has_value())
    {
        if (recv.error().type == ProtocolErrorType::ConnectionClosed)
        {
            return std::unexpected{CoreError{.type = CONNECTION_CLOSED, .message = recv.error().message}};
        }
        if (recv.error().type != ProtocolErrorType::WouldBlock)
        {
            return std::unexpected{CoreError{.type = RECV_ERROR, .message = recv.error().message}};
        }
    } else
    {
        std::uint32_t cursor{0};
        // ALL PACKAGES:
        // Average package: [TOTAL LENGTH][COMMAND ID][CLIENT REQUEST ID][HEADER JSON RESPONSE]
        // File package: [TOTAL LENGTH][COMMAND ID][CLIENT REQUEST ID][SUBHEADER LENGTH][SUBHEADER JSON METADATA][FILE BYTES]
        while (cursor < recv.value())
        {
            // TAKING FIRST 8 BYTES AS TOTAL NEXT PACKAGE LENGTH
            if (recv_connection_state_ == RecvConnectionState::TotalLength)
            {
                total_length_buffer_[total_length_received_] = base_recv_buffer_[cursor];
                ++total_length_received_;
                if (total_length_received_ == total_length_buffer_.size())
                {
                    std::memcpy(&total_length_recv_,total_length_buffer_.data(),sizeof(total_length_recv_));
                    if (total_length_recv_ < MINIMUM_PAYLOAD_SIZE || total_length_recv_ > MAXIMUM_PAYLOAD_SIZE)
                    {
                        return std::unexpected{CoreError{.type = UNEXPECTED_LENGTH, .message = "very big length"}};
                    }
                    recv_connection_state_ = RecvConnectionState::TotalHeader;
                }
                ++cursor;
                continue;
            }
            // taking bytes after total length
            // TAKING
            // COMMAND BYTE
            // ID BYTE
            if (recv_connection_state_ == RecvConnectionState::TotalHeader)
            {
                if (header_received_bytes_ == 0)
                {
                    recv_package_type_ = static_cast<PackageType>(static_cast<std::uint8_t>(base_recv_buffer_[cursor]));
                    ++header_received_bytes_;
                    if (recv_package_type_ != PackageType::File)
                    {
                        recv_payload_buffer_.resize(total_length_recv_ - MINIMUM_PAYLOAD_SIZE);
                    }
                    ++cursor;
                    continue;
                }
                recv_id_buffer_[recv_id_bytes_] = base_recv_buffer_[cursor];
                ++recv_id_bytes_;
                if (recv_id_bytes_ == recv_id_buffer_.size())
                {
                    std::memcpy(&recv_id_,recv_id_buffer_.data(),sizeof(recv_id_));
                    if (recv_package_type_ == PackageType::File)
                    {
                        recv_connection_state_ = RecvConnectionState::FileHeaderLength;
                    } else if (recv_payload_buffer_.empty())
                    {
                        recv_connection_state_ = RecvConnectionState::ProcessPackage;
                    } else
                    {
                        recv_connection_state_ = RecvConnectionState::PackagePayload;
                    }
                }
                ++cursor;
                if (recv_connection_state_ != RecvConnectionState::ProcessPackage)
                {
                    continue;
                }
            }
            if (recv_connection_state_ == RecvConnectionState::PackagePayload)
            {
                recv_payload_buffer_[recv_payload_bytes_] = base_recv_buffer_[cursor];
                ++recv_payload_bytes_;
                ++cursor;
                if (recv_payload_bytes_ == total_length_recv_ - MINIMUM_PAYLOAD_SIZE)
                {
                    recv_connection_state_ = RecvConnectionState::ProcessPackage;
                } else
                {
                    continue;
                }
            }
            // TAKES 8 BYTES FOR KNOWN LENGTH OF METADATA
            if (recv_connection_state_ == RecvConnectionState::FileHeaderLength)
            {
                file_header_length_buffer_[file_header_length_bytes_] = base_recv_buffer_[cursor];
                ++file_header_length_bytes_;
                if (file_header_length_bytes_ == file_header_length_buffer_.size())
                {
                    std::memcpy(&file_header_length_,file_header_length_buffer_.data(),sizeof(file_header_length_));
                    constexpr std::uint64_t file_frame_overhead = MINIMUM_PAYLOAD_SIZE + sizeof(std::uint64_t);
                    if (total_length_recv_ < file_frame_overhead ||
                        file_header_length_ == 0 ||
                        file_header_length_ > MAXIMUM_HEADER_SIZE ||
                        file_header_length_ > total_length_recv_ - file_frame_overhead)
                    {
                        return std::unexpected{CoreError{.type = UNABLE_PACKAGE, .message = "try to send unable package"}};
                    }
                    recv_file_payload_size_ = total_length_recv_ - file_frame_overhead - file_header_length_;
                    file_header_buffer_.resize(file_header_length_);
                    recv_connection_state_ = RecvConnectionState::FileHeader;
                }
                ++cursor;
                continue;
            }
            // TAKES BYTES OF JSON METADATA
            if (recv_connection_state_ == RecvConnectionState::FileHeader)
            {
                file_header_buffer_[received_file_header_bytes_] = base_recv_buffer_[cursor];
                ++received_file_header_bytes_;
                if (received_file_header_bytes_ == file_header_length_)
                {
                    auto parsed = bytesToString(file_header_buffer_);
                    try
                    {
                        // {
                        // path:
                        // }
                        nlohmann::json json = nlohmann::json::parse(parsed);

                        recv_file_path_ = json["path"].get<std::string>();
                    } catch (nlohmann::json::exception& e)
                    {
                        return std::unexpected{CoreError{.type = UNABLE_PACKAGE,
                            .message = "can't parse header of file package" + std::string(e.what())}};
                    }
                    if (auto opened = storage_gateway.create_and_open<std::ofstream>(recv_file_path_); !opened.has_value())
                    {
                        // closing connection because next N bytes will wake up our epoll thread
                        return std::unexpected{opened.error()};
                    } else
                    {
                        ofs_ = std::move(opened.value());
                    }
                    recv_connection_state_ = recv_file_payload_size_ == 0
                        ? RecvConnectionState::FileProcessPackage
                        : RecvConnectionState::FilePayload;
                }
                ++cursor;
                if (recv_connection_state_ != RecvConnectionState::FileProcessPackage)
                {
                    continue;
                }
            }
            if (recv_connection_state_ == RecvConnectionState::FilePayload)
            {
                // todo rewrite for second buffer (cost of write for 1 byte)
                ofs_.write(reinterpret_cast<const char *>(&base_recv_buffer_[cursor]),1);
                ++received_file_bytes_;
                ++cursor;
                if (received_file_bytes_ == recv_file_payload_size_)
                {
                    recv_connection_state_ = RecvConnectionState::FileProcessPackage;
                } else
                {
                    continue;
                }
            }
            if (recv_connection_state_ == RecvConnectionState::ProcessPackage)
            {
                Package package{.type = recv_package_type_, .id = recv_id_, .data = recv_payload_buffer_};
                reset_recv_state();
                if (auto handled = package_tracer.trace(package); !handled.has_value())
                {
                    return std::unexpected{handled.error()};
                }
                continue;
            }
            if (recv_connection_state_ == RecvConnectionState::FileProcessPackage)
            {
                Package package = Package::create(recv_package_type_, recv_id_, file_header_buffer_);
                reset_recv_state();
                if (auto handled = package_tracer.trace(package); !handled.has_value())
                {
                    return std::unexpected{handled.error()};
                }
                continue;
            }
        }
    }

    return {};
}

const Socket &Connection::get_socket() const
{
    return socket_;
}
