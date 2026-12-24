#include <cloudlet-client/core/network/domain/connection.hpp>

#include <expected>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <openssl/ssl.h>
#include <sys/socket.h>
#include <nlohmann/json.hpp>

#include <cloudlet-client/core/network/domain/socket.hpp>
#include <cloudlet-client/core/domain/error/core_error.hpp>
#include <cloudlet-client/core/gateways/i_local_storage_gateway.hpp>
#include <cloudlet-client/core/gateways/i_packages_queue_gateway.hpp>
#include <cloudlet-client/core/parsers/response_parser.hpp>
#include <cloudlet-protocol/utils/bytes_cast.hpp>

#include <cloudlet-protocol/recv/recv.hpp>
#include <cloudlet-protocol/send/send.hpp>
#include <cloudlet-protocol/error/protocol_error.hpp>

Connection::~Connection()
{
    SSL_shutdown(ssl_);
    SSL_free(ssl_);
    ssl_ = nullptr;
    socket_.reset();
}

void Connection::reset_recv_state()
{
    recv_connection_state_ = RecvConnectionState::TOTAL_LENGTH;
    recv_package_type_ = PackageType::NON_STATE;
    header_received_bytes_ = 0;
    recv_id_ = 0;
    recv_id_buffer_.fill(std::byte{});
    recv_id_bytes_ = 0;
    total_length_received_ = 0;
    total_length_buffer_.fill(std::byte{});
    total_length_recv_ = 0;
    recv_payload_bytes_ = 0;
    recv_payload_buffer_.clear();
}

void Connection::reset_recv_file_state()
{
    if (recv_download_file_info_.get_ofstream().is_open())
    {
        recv_download_file_info_.get_ofstream().close();
    }

    recv_connection_state_ = RecvConnectionState::TOTAL_LENGTH;
    recv_package_type_ = PackageType::NON_STATE;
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
    recv_download_file_info_.get_path().clear();
    file_recv_callback_ = nullptr;
}

void Connection::reset_send_state()
{
    if (ifs_.is_open())
    {
        ifs_.close();
    }

    send_connection_state_ = SendConnectionState::TOTAL_LENGTH;
    send_initialized_ = false;
    send_package_type_ = PackageType::NON_STATE;
    send_total_length_ = 0;
    send_total_length_buffer_.fill(std::byte{});
    sent_total_length_bytes_ = 0;
    send_id_buffer_.fill(std::byte{});
    sent_id_bytes_ = 0;
    send_header_buffer_.clear();
    sent_header_bytes_ = 0;
}

void Connection::reset_send_file_state()
{
    if (ifs_.is_open())
    {
        ifs_.close();
    }

    send_connection_state_ = SendConnectionState::TOTAL_LENGTH;
    send_initialized_ = false;
    send_package_type_ = PackageType::NON_STATE;
    send_total_length_ = 0;
    send_total_length_buffer_.fill(std::byte{});
    sent_total_length_bytes_ = 0;
    send_id_buffer_.fill(std::byte{});
    sent_id_bytes_ = 0;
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
        return std::unexpected{CoreError::create(CoreErrorType::SOCKET_FAILED, "can't create client socket.")};
    }

    sockaddr_in server_address;
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(host);

    if (inet_pton(AF_INET, ip_address.c_str(), &server_address.sin_addr) <= 0)
    {
        return std::unexpected{CoreError::create(CoreErrorType::PTON_FAILED, "invalid ip address.")};
    }

    if (::connect(socket.get_fd(), reinterpret_cast<sockaddr*>(&server_address), sizeof(server_address)) == -1)
    {
        return std::unexpected{CoreError::create(CoreErrorType::TCP_CONNECTION_FAILED, "can't connect to server by tcp.")};
    }

    SSL_CTX* ctx = SSL_CTX_new(TLS_client_method());

    if (ctx == nullptr)
    {
        return std::unexpected{CoreError::create(CoreErrorType::SSL_CTX_CREATE_FAILED, "can't create SSL context.")};
    }

    SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION);

    if (SSL_CTX_load_verify_locations(ctx, path_to_CA_file.c_str(), nullptr) <= 0)
    {
        SSL_CTX_free(ctx);
        return std::unexpected{CoreError::create(CoreErrorType::LOAD_CA_FILE_FAILED, "can't load CA file.")};
    }

    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, nullptr);

    SSL* ssl = SSL_new(ctx);

    SSL_set_fd(ssl, socket.get_fd());

    // OLD VERSION FOR OPENSSL MUST SSL_set1_ipaddr ONLY FOR GITHUB WORKFLOW 
    SSL_set1_host(ssl, ip_address.c_str());

    if (SSL_connect(ssl) == -1)
    {
        SSL_free(ssl);
        SSL_CTX_free(ctx);
        return std::unexpected{CoreError::create(CoreErrorType::SSL_HANDSHAKE_FAILED, "can't connect to server by tls.")};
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
            if (auto init = send_initialize(packages_queue.get_requests().front()); !init.has_value())
            {
                return std::unexpected{init.error()};
            }
        }
        if (send_connection_state_ == SendConnectionState::TOTAL_LENGTH)
        {
            if (auto sent = send_total_length(); !sent.has_value())
            {
                return std::unexpected{sent.error()};
            }
        }
        if (send_connection_state_ == SendConnectionState::PACKAGE_TYPE)
        {
            if (auto sent = send_package_type(); !sent.has_value())
            {
                return std::unexpected{sent.error()};
            }
        }
        if (send_connection_state_ == SendConnectionState::PACKAGE_ID)
        {
            if (auto sent = send_package_id(); !sent.has_value())
            {
                return std::unexpected{sent.error()};
            }
        }
        if (send_connection_state_ == SendConnectionState::PACKAGE_PAYLOAD)
        {
            if (auto sent = send_header(); !sent.has_value())
            {
                return std::unexpected{sent.error()};
            }
        }
        if (send_connection_state_ == SendConnectionState::FILE_HEADER_LENGTH)
        {
            if (auto sent = send_file_header_length(); !sent.has_value())
            {
                return std::unexpected{sent.error()};
            }
        }
        if (send_connection_state_ == SendConnectionState::FILE_HEADER)
        {
            if (auto sent = send_file_header(); !sent.has_value())
            {
                return std::unexpected{sent.error()};
            }
        }
        if (send_connection_state_ == SendConnectionState::FILE_PAYLOAD)
        {
            if (auto sent = send_file_payload(packages_queue.get_requests().front().file_size); !sent.has_value())
            {
                return std::unexpected{sent.error()};
            }
        }
        if (send_connection_state_ == SendConnectionState::FILE_PROCESS_PACKAGE)
        {
            const auto id = packages_queue.get_requests().front().id;
            packages_queue.remove_request_queue(id);
            reset_send_file_state();
        }
        if (send_connection_state_ == SendConnectionState::PROCESS_PACKAGE)
        {
            const auto id = packages_queue.get_requests().front().id;
            packages_queue.remove_request_queue(id);
            reset_send_state();
        }
    }

    return std::unexpected{CoreError::create(CoreErrorType::WOULD_STOP_POLLOUT, "stop epollout.")};
}

std::expected<void, CoreError> Connection::recv(IPackageTracer& package_tracer, ILocalStorageGateway& storage_gateway)
{
    if (const auto recv = recvPart(ssl_, base_recv_buffer_); !recv.has_value())
    {
        if (recv.error().type == ProtocolErrorType::ConnectionClosed)
        {
            return std::unexpected{CoreError::create(CoreErrorType::CONNECTION_CLOSED, recv.error().message)};
        }
        if (recv.error().type != ProtocolErrorType::WouldBlock)
        {
            return std::unexpected{CoreError::create(CoreErrorType::RECV_ERROR, recv.error().message)};
        }
    } else
    {
        std::uint32_t cursor{0};
        // ALL PACKAGES:
        // Average package: [TOTAL LENGTH][COMMAND ID][CLIENT REQUEST ID][HEADER JSON RESPONSE]
        // File package: [TOTAL LENGTH][COMMAND ID][CLIENT REQUEST ID][SUBHEADER LENGTH][SUBHEADER JSON METADATA][FILE BYTES]
        while (cursor < recv.value() || recv_connection_state_ == RecvConnectionState::PROCESS_PACKAGE || recv_connection_state_ == RecvConnectionState::FILE_PROCESS_PACKAGE)
        {
            // TAKING FIRST 8 BYTES AS TOTAL NEXT PACKAGE LENGTH
            if (recv_connection_state_ == RecvConnectionState::TOTAL_LENGTH)
            {
                if (auto recved = recv_total_length(cursor); !recved.has_value())
                {
                    return std::unexpected{recved.error()};
                }
                continue;
            }
            // taking bytes after total length
            // TAKING
            // COMMAND BYTE
            // ID BYTE
            if (recv_connection_state_ == RecvConnectionState::PACKAGE_TYPE)
            {
                if (auto recved = recv_package_type(cursor); !recved.has_value())
                {
                    return std::unexpected{recved.error()};
                }
                continue;
            }
            if (recv_connection_state_ == RecvConnectionState::PACKAGE_ID)
            {
                if (auto recved = recv_package_id(cursor); !recved.has_value())
                {
                    return std::unexpected{recved.error()};
                }
                continue;
            }
            if (recv_connection_state_ == RecvConnectionState::PACKAGE_PAYLOAD)
            {
                if (auto recved = recv_package_payload(cursor); !recved.has_value())
                {
                    return std::unexpected{recved.error()};
                }
                continue;
            }
            // TAKES 8 BYTES FOR KNOWN LENGTH OF METADATA
            if (recv_connection_state_ == RecvConnectionState::FILE_HEADER_LENGTH)
            {
                if (auto recved = recv_file_header_length(cursor); !recved.has_value())
                {
                    return std::unexpected{recved.error()};
                }
                continue;
            }
            // TAKES BYTES OF JSON METADATA
            if (recv_connection_state_ == RecvConnectionState::FILE_HEADER)
            {
                if (auto recved = recv_file_header(cursor,storage_gateway); !recved.has_value())
                {
                    return std::unexpected{recved.error()};
                }
                continue;
            }
            if (recv_connection_state_ == RecvConnectionState::FILE_PAYLOAD)
            {
                if (auto sent = recv_file_payload(cursor, recv.value()); !sent.has_value())
                {
                    return std::unexpected{sent.error()};
                }
                continue;
            }
            if (recv_connection_state_ == RecvConnectionState::PROCESS_PACKAGE)
            {
                Package package{.type = recv_package_type_, .id = recv_id_, .data = recv_payload_buffer_};
                reset_recv_state();
                if (auto handled = package_tracer.trace(package); !handled.has_value())
                {
                    return std::unexpected{handled.error()};
                }
                continue;
            }
            if (recv_connection_state_ == RecvConnectionState::FILE_PROCESS_PACKAGE)
            {
                Package package = Package::create(recv_package_type_, recv_id_, file_header_buffer_);
                recv_download_file_info_.set_successful(true);
                reset_recv_file_state();
                if (auto handled = package_tracer.trace(package); !handled.has_value())
                {
                    return std::unexpected{handled.error()};
                }
            }
        }
    }

    return {};
}

const Socket &Connection::get_socket() const
{
    return socket_;
}

std::expected<void, CoreError> Connection::recv_total_length(std::uint32_t& cursor)
{
    total_length_buffer_[total_length_received_] = base_recv_buffer_[cursor];
    ++total_length_received_;
    if (total_length_received_ == total_length_buffer_.size())
    {
        std::memcpy(&total_length_recv_,total_length_buffer_.data(),sizeof(total_length_recv_));
        if (total_length_recv_ < MINIMUM_PAYLOAD_SIZE || total_length_recv_ > MAXIMUM_PAYLOAD_SIZE)
        {
            return std::unexpected{CoreError::create(CoreErrorType::UNEXPECTED_LENGTH, "very big length")};
        }
        recv_connection_state_ = RecvConnectionState::PACKAGE_TYPE;
    }
    ++cursor;
    return {};
}

std::expected<void, CoreError> Connection::recv_package_type(std::uint32_t &cursor)
{
    recv_package_type_ = static_cast<PackageType>(static_cast<std::uint8_t>(base_recv_buffer_[cursor]));
    if (recv_package_type_ != PackageType::FILE)
    {
        recv_payload_buffer_.resize(total_length_recv_ - MINIMUM_PAYLOAD_SIZE);
    }
    ++cursor;
    recv_connection_state_ = RecvConnectionState::PACKAGE_ID;
    return {};
}

std::expected<void, CoreError> Connection::recv_package_id(std::uint32_t &cursor)
{
    recv_id_buffer_[recv_id_bytes_] = base_recv_buffer_[cursor];
    ++recv_id_bytes_;
    if (recv_id_bytes_ == recv_id_buffer_.size())
    {
        std::memcpy(&recv_id_,recv_id_buffer_.data(),sizeof(recv_id_));
        if (recv_package_type_ == PackageType::FILE)
        {
            recv_connection_state_ = RecvConnectionState::FILE_HEADER_LENGTH;
        } else if (recv_payload_buffer_.empty())
        {
            recv_connection_state_ = RecvConnectionState::PROCESS_PACKAGE;
        } else
        {
            recv_connection_state_ = RecvConnectionState::PACKAGE_PAYLOAD;
        }
    }
    ++cursor;
    return {};
}

std::expected<void, CoreError> Connection::recv_package_payload(std::uint32_t& cursor)
{
    recv_payload_buffer_[recv_payload_bytes_] = base_recv_buffer_[cursor];
    ++recv_payload_bytes_;
    ++cursor;
    if (recv_payload_bytes_ == total_length_recv_ - MINIMUM_PAYLOAD_SIZE)
    {
        recv_connection_state_ = RecvConnectionState::PROCESS_PACKAGE;
    }
    return {};
}

std::expected<void, CoreError> Connection::recv_file_header_length(std::uint32_t& cursor)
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
            return std::unexpected{CoreError::create(CoreErrorType::UNABLE_PACKAGE, "try to send unable package")};
        }
        recv_file_payload_size_ = total_length_recv_ - file_frame_overhead - file_header_length_;
        file_header_buffer_.resize(file_header_length_);
        recv_connection_state_ = RecvConnectionState::FILE_HEADER;
    }
    ++cursor;
    return {};
}

std::expected<void, CoreError> Connection::recv_file_header(std::uint32_t& cursor, ILocalStorageGateway& storage_controller)
{
    file_header_buffer_[received_file_header_bytes_] = base_recv_buffer_[cursor];
    ++received_file_header_bytes_;
    if (received_file_header_bytes_ == file_header_length_)
    {
        if (auto parsed = ResponseParser::parse_file(file_header_buffer_); !parsed.has_value())
        {
            return std::unexpected{parsed.error()};
        } else
        {
            recv_download_file_info_.set_path(parsed.value().path);
        }
        if (auto opened = storage_controller.open_rw(recv_download_file_info_.get_path()); !opened.has_value())
        {
            // closing connection because next N bytes will wake up our epoll thread
            return std::unexpected{opened.error()};
        } else
        {
            recv_download_file_info_.set_ofstream(std::move(opened.value()));
        }
        recv_connection_state_ = recv_file_payload_size_ == 0
            ? RecvConnectionState::FILE_PROCESS_PACKAGE
            : RecvConnectionState::FILE_PAYLOAD;
    }
    ++cursor;
    return {};
}

std::expected<void, CoreError> Connection::recv_file_payload(std::uint32_t& cursor, std::uint32_t chunk_size)
{
    std::uintmax_t will_written = recv_file_payload_size_ - received_file_bytes_ > chunk_size - cursor ? chunk_size - cursor : recv_file_payload_size_ - received_file_bytes_;
    recv_download_file_info_.get_ofstream().write(reinterpret_cast<const char *>(&base_recv_buffer_[cursor]),will_written);
    received_file_bytes_ += will_written;
    cursor += will_written;
    if (file_recv_callback_ != nullptr)
    {
        file_recv_callback_(received_file_bytes_);
    }
    if (received_file_bytes_ == recv_file_payload_size_)
    {
        recv_connection_state_ = RecvConnectionState::FILE_PROCESS_PACKAGE;
    }
    return {};
}

std::expected<void,CoreError> Connection::send_initialize(Send &send)
{
    send_total_length_ = send.total_length;
    std::memcpy(send_total_length_buffer_.data(), asBytes(send_total_length_).data(), send_total_length_buffer_.size());
    std::memcpy(send_id_buffer_.data(), asBytes(send.id).data(), send_id_buffer_.size());
    send_package_type_ = send.package_type;
    send_header_buffer_ = send.package_header;

    if (send_package_type_ == PackageType::FILE)
    {
        file_send_callback_ = std::move(send.runtime_callback);
        ifs_ = std::move(send.file_stream);
        const std::uint64_t file_header_size = send.header_size;
        std::memcpy(send_file_header_length_buffer_.data(), asBytes(file_header_size).data(),send_file_header_length_buffer_.size());

        if (!ifs_.is_open())
        {
            return std::unexpected{CoreError::create(CoreErrorType::CANT_OPEN_FILE, "cannot open file.")};
        }
    }

    if (send_package_type_ == PackageType::FILE_INFO)
    {
        file_recv_callback_ = std::move(send.runtime_callback);
    }

    send_initialized_ = true;
    return {};
}

std::expected<void, CoreError> Connection::send_total_length()
{
    if (auto sent = sendPart(ssl_,send_total_length_buffer_,sent_total_length_bytes_); !sent.has_value())
    {
        if (sent.error().type == ProtocolErrorType::ConnectionClosed)
        {
            return std::unexpected{CoreError::create(CoreErrorType::CONNECTION_CLOSED, sent.error().message)};
        }
        if (sent.error().type == ProtocolErrorType::WouldBlock)
        {
            return {};
        }
        return std::unexpected{CoreError::create(CoreErrorType::SEND_ERROR, sent.error().message)};
    } else
    {
        sent_total_length_bytes_ += sent.value();
        if (sent_total_length_bytes_ == send_total_length_buffer_.size())
        {
            send_connection_state_ = SendConnectionState::PACKAGE_TYPE;
        }
    }
    return {};
}

std::expected<void, CoreError> Connection::send_package_type()
{
    if (auto sent = sendPart(ssl_, asBytes(send_package_type_), 0); !sent.has_value())
    {
        if (sent.error().type == ProtocolErrorType::ConnectionClosed)
        {
            return std::unexpected{CoreError::create(CoreErrorType::CONNECTION_CLOSED, sent.error().message)};
        }
        if (sent.error().type == ProtocolErrorType::WouldBlock)
        {
            return {};
        }
        return std::unexpected{CoreError::create(CoreErrorType::SEND_ERROR, sent.error().message)};
    }
    send_connection_state_ = SendConnectionState::PACKAGE_ID;
    return {};
}

std::expected<void, CoreError> Connection::send_package_id()
{
    if (auto sent = sendPart(ssl_, send_id_buffer_, sent_id_bytes_); !sent.has_value())
    {
        if (sent.error().type == ProtocolErrorType::ConnectionClosed)
        {
            return std::unexpected{CoreError::create(CoreErrorType::CONNECTION_CLOSED, sent.error().message)};
        }
        if (sent.error().type == ProtocolErrorType::WouldBlock)
        {
            return {};
        }
        return std::unexpected{CoreError::create(CoreErrorType::SEND_ERROR, sent.error().message)};
    } else
    {
        sent_id_bytes_ += sent.value();
        if (sent_id_bytes_ == send_id_buffer_.size())
        {
            if (send_package_type_ != PackageType::FILE)
            {
                send_connection_state_ = SendConnectionState::PACKAGE_PAYLOAD;
            } else
            {
                send_connection_state_ = SendConnectionState::FILE_HEADER_LENGTH;
            }
        }
    }
    return {};
}

std::expected<void, CoreError> Connection::send_header()
{
    if (send_header_buffer_.empty())
    {
        send_connection_state_ = SendConnectionState::PROCESS_PACKAGE;
    }

    if (auto sent = sendPart(ssl_,send_header_buffer_,sent_header_bytes_); !sent.has_value())
    {
        if (sent.error().type == ProtocolErrorType::ConnectionClosed)
        {
            return std::unexpected{CoreError::create(CoreErrorType::CONNECTION_CLOSED, sent.error().message)};
        }
        if (sent.error().type == ProtocolErrorType::WouldBlock)
        {
            return {};
        }
        return std::unexpected{CoreError::create(CoreErrorType::SEND_ERROR, sent.error().message)};
    } else
    {
        sent_header_bytes_ += sent.value();
        if (sent_header_bytes_ == send_header_buffer_.size())
        {
            send_connection_state_ = SendConnectionState::PROCESS_PACKAGE;
        }
    }
    return {};
}

std::expected<void, CoreError> Connection::send_file_header_length()
{
    if (auto sent = sendPart(ssl_,send_file_header_length_buffer_,sent_file_header_length_bytes_); !sent.has_value())
    {
        if (sent.error().type == ProtocolErrorType::ConnectionClosed)
        {
            return std::unexpected{CoreError::create(CoreErrorType::CONNECTION_CLOSED, sent.error().message)};
        }
        if (sent.error().type == ProtocolErrorType::WouldBlock)
        {
            return {};
        }
        return std::unexpected{CoreError::create(CoreErrorType::SEND_ERROR, sent.error().message)};
    } else
    {
        sent_file_header_length_bytes_ += sent.value();
        if (sent_file_header_length_bytes_ == send_file_header_length_buffer_.size())
        {
            send_connection_state_ = SendConnectionState::FILE_HEADER;
        }
    }
    return {};
}

std::expected<void, CoreError> Connection::send_file_header()
{
    if (auto sent = sendPart(ssl_,send_header_buffer_,sent_header_bytes_); !sent.has_value())
    {
        if (sent.error().type == ProtocolErrorType::ConnectionClosed)
        {
            return std::unexpected{CoreError::create(CoreErrorType::CONNECTION_CLOSED, sent.error().message)};
        }
        if (sent.error().type == ProtocolErrorType::WouldBlock)
        {
            return {};
        }
        return std::unexpected{CoreError::create(CoreErrorType::SEND_ERROR, sent.error().message)};
    } else
    {
        sent_header_bytes_ += sent.value();
        if (sent_header_bytes_ == send_header_buffer_.size())
        {
            send_connection_state_ = SendConnectionState::FILE_PAYLOAD;
        }
    }
    return {};
}

std::expected<void, CoreError> Connection::send_file_payload(std::uintmax_t file_size)
{
    if (sent_file_payload_bytes_ == file_size)
    {
        send_connection_state_ = SendConnectionState::FILE_PROCESS_PACKAGE;
        return {};
    }

    if (sent_file_buffer_bytes_ == send_file_buffer_size_)
    {
        const auto remaining_file_bytes = file_size - sent_file_payload_bytes_;
        const auto bytes_to_read = static_cast<std::streamsize>(
            std::min<std::uint64_t>(remaining_file_bytes, send_file_buffer_.size()));
        ifs_.read(reinterpret_cast<char *>(send_file_buffer_.data()), bytes_to_read);
        send_file_buffer_size_ = static_cast<std::size_t>(ifs_.gcount());
        sent_file_buffer_bytes_ = 0;

        if (send_file_buffer_size_ == 0)
        {
            return std::unexpected{CoreError::create(CoreErrorType::SEND_ERROR, "cannot read file.")};
        }
    }

    const std::span<const std::byte> file_chunk{send_file_buffer_.data(), send_file_buffer_size_};
    if (auto sent = sendPart(ssl_, file_chunk, sent_file_buffer_bytes_); !sent.has_value())
    {
        if (sent.error().type == ProtocolErrorType::ConnectionClosed)
        {
            return std::unexpected{CoreError::create(CoreErrorType::CONNECTION_CLOSED, sent.error().message)};
        }
        if (sent.error().type == ProtocolErrorType::WouldBlock)
        {
            return std::unexpected{CoreError::create(CoreErrorType::WOULD_BLOCK, "temp blocking")};
        }
        return std::unexpected{CoreError::create(CoreErrorType::SEND_ERROR, sent.error().message)};
    } else
    {
        sent_file_buffer_bytes_ += sent.value();
        sent_file_payload_bytes_ += sent.value();
        if (file_send_callback_ != nullptr)
        {
            file_send_callback_(sent_file_payload_bytes_);
        }
        if (sent_file_buffer_bytes_ == send_file_buffer_size_)
        {
            send_file_buffer_size_ = 0;
            sent_file_buffer_bytes_ = 0;
        }
        if (sent_file_payload_bytes_ == file_size)
        {
            send_connection_state_ = SendConnectionState::FILE_PROCESS_PACKAGE;
        }
    }
    return {};
}
