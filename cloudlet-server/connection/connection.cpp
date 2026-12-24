#include <cloudlet-server/connection/connection.hpp>

#include <algorithm>
#include <cstring>
#include <iostream>
#include <ostream>
#include <unistd.h>
#include <utility>
#include <openssl/ssl.h>

#include <cloudlet-protocol/error/protocol_error.hpp>
#include <cloudlet-protocol/recv/recv.hpp>
#include <cloudlet-protocol/utils/bytes_cast.hpp>
#include <cloudlet-server/connection/controller/connection_controller.hpp>
#include <cloudlet-server/database/database.hpp>
#include <cloudlet-server/handlers/package_handler.hpp>
#include <cloudlet-server/queue/send_queue.hpp>
#include <nlohmann/json.hpp>

#include <cloudlet-protocol/send/send.hpp>
#include <cloudlet-server/storage/storage.hpp>

Connection::Connection(Socket socket, SSL* ssl, std::string ip_address, std::uint16_t port, std::uint32_t connection_id)
    : socket_(std::move(socket)), ssl_(ssl), ip_address_(std::move(ip_address)),
    port_(port),
    account_id_(0),
    connection_id_(connection_id),
    recv_connection_state_(RecvConnectionState::TOTAL_LENGTH),
    send_connection_state_(SendConnectionState::TOTAL_LENGTH),
    send_initialized_(false),
    base_recv_buffer_{},
    recv_package_type_(PackageType::NON_STATE),
    header_received_bytes_(0),
    recv_id_(0),
    recv_id_buffer_{},
    recv_id_bytes_(0),
    total_length_received_(0),
    total_length_buffer_{},
    total_length_recv_(0),
    file_header_length_bytes_(0),
    file_header_length_buffer_{},
    file_header_length_(0),
    received_file_header_bytes_(0),
    file_header_buffer_{},
    received_file_bytes_(0),
    recv_file_payload_size_(0),
    recv_payload_bytes_(0),
    recv_payload_buffer_{},
    recv_downloading_file_info_{},
    send_package_type_(PackageType::NON_STATE),
    send_total_length_(0),
    send_total_length_buffer_{},
    sent_total_length_bytes_(0),
    send_id_buffer_{},
    sent_id_bytes_(0),
    send_header_buffer_{},
    sent_header_bytes_(0),
    send_file_header_length_buffer_{},
    sent_file_header_length_bytes_(0),
    ifs_{},
    sent_file_payload_bytes_(0),
    send_file_buffer_{},
    send_file_buffer_size_(0),
    sent_file_buffer_bytes_(0),
    last_activity_(std::chrono::system_clock::now()) { }

Connection::~Connection()
{
    SSL_free(ssl_);
}

Connection::Connection(Connection &&other)  noexcept : socket_(std::move(other.socket_)),
                                                       ssl_(std::exchange(other.ssl_, nullptr)),
                                                       ip_address_(std::move(other.ip_address_)), port_(other.port_),
                                                       account_id_(other.account_id_),
                                                       connection_id_(other.connection_id_),
                                                       recv_connection_state_(other.recv_connection_state_),
                                                       send_connection_state_(other.send_connection_state_),
                                                       send_initialized_(other.send_initialized_),
                                                       base_recv_buffer_(other.base_recv_buffer_),
                                                       recv_package_type_(other.recv_package_type_),
                                                       header_received_bytes_(other.header_received_bytes_),
                                                       recv_id_(other.recv_id_),
                                                       recv_id_buffer_(other.recv_id_buffer_),
                                                       recv_id_bytes_(other.recv_id_bytes_),
                                                       total_length_received_(other.total_length_received_),
                                                       total_length_buffer_(other.total_length_buffer_),
                                                       total_length_recv_(other.total_length_recv_),
                                                       file_header_length_bytes_(other.file_header_length_bytes_),
                                                       file_header_length_buffer_(other.file_header_length_buffer_),
                                                       file_header_length_(other.file_header_length_),
                                                       received_file_header_bytes_(other.received_file_header_bytes_),
                                                       file_header_buffer_(std::move(other.file_header_buffer_)),
                                                       received_file_bytes_(other.received_file_bytes_),
                                                       recv_file_payload_size_(other.recv_file_payload_size_),
                                                       recv_payload_bytes_(other.recv_payload_bytes_),
                                                       recv_payload_buffer_(std::move(other.recv_payload_buffer_)),
                                                       recv_downloading_file_info_(std::move(other.recv_downloading_file_info_)),
                                                       send_package_type_(other.send_package_type_),
                                                       send_total_length_(other.send_total_length_),
                                                       send_total_length_buffer_(other.send_total_length_buffer_),
                                                       sent_total_length_bytes_(other.sent_total_length_bytes_),
                                                       send_id_buffer_(other.send_id_buffer_),
                                                       sent_id_bytes_(other.sent_id_bytes_),
                                                       send_header_buffer_(std::move(other.send_header_buffer_)),
                                                       sent_header_bytes_(other.sent_header_bytes_),
                                                       send_file_header_length_buffer_(other.send_file_header_length_buffer_),
                                                       sent_file_header_length_bytes_(other.sent_file_header_length_bytes_),
                                                       ifs_(std::move(other.ifs_)),
                                                       sent_file_payload_bytes_(other.sent_file_payload_bytes_),
                                                       send_file_buffer_(other.send_file_buffer_),
                                                       send_file_buffer_size_(other.send_file_buffer_size_),
                                                       sent_file_buffer_bytes_(other.sent_file_buffer_bytes_),
                                                       last_activity_(other.last_activity_) {}

Connection &Connection::operator=(Connection &&other) noexcept
{
    if (this != &other)
    {
        SSL_free(ssl_);
        socket_ = std::move(other.socket_);
        ssl_ = std::exchange(other.ssl_, nullptr);
        ip_address_ = std::move(other.ip_address_);
        port_ = other.port_;
        account_id_ = other.account_id_;
        connection_id_ = other.connection_id_;
        recv_connection_state_ = other.recv_connection_state_;
        send_connection_state_ = other.send_connection_state_;
        send_initialized_ = other.send_initialized_;
        base_recv_buffer_ = other.base_recv_buffer_;
        recv_package_type_ = other.recv_package_type_;
        header_received_bytes_ = other.header_received_bytes_;
        recv_id_ = other.recv_id_;
        recv_id_buffer_ = other.recv_id_buffer_;
        recv_id_bytes_ = other.recv_id_bytes_;
        total_length_received_ = other.total_length_received_;
        total_length_buffer_ = other.total_length_buffer_;
        total_length_recv_ = other.total_length_recv_;
        file_header_length_bytes_ = other.file_header_length_bytes_;
        file_header_length_buffer_ = other.file_header_length_buffer_;
        file_header_length_ = other.file_header_length_;
        received_file_header_bytes_ = other.received_file_header_bytes_;
        file_header_buffer_ = std::move(other.file_header_buffer_);
        received_file_bytes_ = other.received_file_bytes_;
        recv_file_payload_size_ = other.recv_file_payload_size_;
        recv_payload_bytes_ = other.recv_payload_bytes_;
        recv_payload_buffer_ = std::move(other.recv_payload_buffer_);
        recv_downloading_file_info_ = std::move(other.recv_downloading_file_info_);
        send_package_type_ = other.send_package_type_;
        send_total_length_ = other.send_total_length_;
        send_total_length_buffer_ = other.send_total_length_buffer_;
        sent_total_length_bytes_ = other.sent_total_length_bytes_;
        send_id_buffer_ = other.send_id_buffer_;
        sent_id_bytes_ = other.sent_id_bytes_;
        send_header_buffer_ = std::move(other.send_header_buffer_);
        sent_header_bytes_ = other.sent_header_bytes_;
        send_file_header_length_buffer_ = other.send_file_header_length_buffer_;
        sent_file_header_length_bytes_ = other.sent_file_header_length_bytes_;
        ifs_ = std::move(other.ifs_);
        sent_file_payload_bytes_ = other.sent_file_payload_bytes_;
        send_file_buffer_ = other.send_file_buffer_;
        send_file_buffer_size_ = other.send_file_buffer_size_;
        sent_file_buffer_bytes_ = other.sent_file_buffer_bytes_;
        last_activity_ = other.last_activity_;
    }
    return *this;
}

void Connection::reset_recv_state()
{
    if (recv_downloading_file_info_.get_ofstream().is_open())
    {
        recv_downloading_file_info_.get_ofstream().close();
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
    recv_payload_bytes_ = 0;
    recv_payload_buffer_.clear();
    recv_downloading_file_info_.get_path().clear();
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
    send_file_header_length_buffer_.fill(std::byte{});
    sent_file_header_length_bytes_ = 0;
    sent_file_payload_bytes_ = 0;
    send_file_buffer_.fill(std::byte{});
    send_file_buffer_size_ = 0;
    sent_file_buffer_bytes_ = 0;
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
std::expected<void, ServerError> Connection::recv(IConnectionControllerGateway& controller, IDatabaseGateway& database, IStorageGateway& storage, ISendQueueGateway& send_queue, EpollSocket& epoll_socket, ICrypto& crypto)
{
    if (const auto recv = recvPart(ssl_, base_recv_buffer_); !recv.has_value())
    {
        if (recv.error().type == ProtocolErrorType::ConnectionClosed)
        {
            controller.remove_connection(connection_id_);
            return std::unexpected{ServerError::create(ErrType::CONNECTION_CLOSED, recv.error().message)};
        }
        if (recv.error().type != ProtocolErrorType::WouldBlock)
        {
            return std::unexpected{ServerError::create(ErrType::RECV_CONNECTION, recv.error().message)};
        }
    } else
    {
        last_activity_ = std::chrono::system_clock::now();
        std::uint32_t cursor{0};
        // ALL PACKAGES:
        // Average package: [TOTAL LENGTH][COMMAND ID][CLIENT REQUEST ID][HEADER JSON RESPONSE]
        // File package: [TOTAL LENGTH][COMMAND ID][CLIENT REQUEST ID][SUBHEADER LENGTH][SUBHEADER JSON METADATA][FILE BYTES]
        while (cursor < recv.value() || recv_connection_state_ == RecvConnectionState::PROCESS_PACKAGE || recv_connection_state_ == RecvConnectionState::FILE_PROCESS_PACKAGE)
        {
            // TAKING FIRST 8 BYTES AS TOTAL NEXT PACKAGE LENGTH
            if (recv_connection_state_ == RecvConnectionState::TOTAL_LENGTH)
            {
                if (auto recved = recv_total_length(cursor, controller); !recved.has_value())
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
                if (auto recved = recv_package_type(cursor, controller); !recved.has_value())
                {
                    return std::unexpected{recved.error()};
                }
                continue;
            }
            if (recv_connection_state_ == RecvConnectionState::PACKAGE_ID)
            {
                if (auto recved = recv_package_id(cursor, controller); !recved.has_value())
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
                if (auto recved = recv_file_header_length(cursor, controller, database); !recved.has_value())
                {
                    return std::unexpected{recved.error()};
                }
                continue;
            }
            // TAKES BYTES OF JSON METADATA
            if (recv_connection_state_ == RecvConnectionState::FILE_HEADER)
            {
                if (auto recved = recv_file_header(cursor, controller, storage); !recved.has_value())
                {
                    return std::unexpected{recved.error()};
                }
                continue;
            }
            if (recv_connection_state_ == RecvConnectionState::FILE_PAYLOAD)
            {
                if (auto recved = recv_file_payload(cursor, recv.value()); !recved.has_value())
                {
                    return std::unexpected{recved.error()};
                }
                continue;
            }
            if (recv_connection_state_ == RecvConnectionState::PROCESS_PACKAGE)
            {
                if (auto recved = recv_process_package(controller, database, storage, send_queue, epoll_socket, crypto); !recved.has_value())
                {
                    return std::unexpected{recved.error()};
                }
                continue;
            }
            if (recv_connection_state_ == RecvConnectionState::FILE_PROCESS_PACKAGE)
            {
                if (auto recved = recv_file_process_package(controller, database, storage, send_queue, epoll_socket, crypto); !recved.has_value())
                {
                    return std::unexpected{recved.error()};
                }
                continue;
            }
        }
    }

    return {};
}

std::expected<void, ServerError> Connection::recv_total_length(std::uint32_t& cursor, IConnectionControllerGateway& controller)
{
    total_length_buffer_[total_length_received_] = base_recv_buffer_[cursor];
    ++total_length_received_;
    if (total_length_received_ == total_length_buffer_.size())
    {
        std::memcpy(&total_length_recv_,total_length_buffer_.data(),sizeof(total_length_recv_));
        if (!auth() && (total_length_recv_ < MINIMUM_PAYLOAD_SIZE || total_length_recv_ > MAXIMUM_UNAUTH_PAYLOAD_SIZE))
        {
            controller.remove_connection(connection_id_);
            return std::unexpected{ServerError::create(ErrType::UNEXPECTED_LENGTH, "very big length")};
        }
        if (auth() && (total_length_recv_ < MINIMUM_PAYLOAD_SIZE || total_length_recv_ > MAXIMUM_PAYLOAD_SIZE))
        {
            controller.remove_connection(connection_id_);
            return std::unexpected{ServerError::create(ErrType::UNEXPECTED_LENGTH, "very big length")};
        }
        recv_connection_state_ = RecvConnectionState::PACKAGE_TYPE;
    }
    ++cursor;
    return {};
}

std::expected<void, ServerError> Connection::recv_package_type(std::uint32_t &cursor, IConnectionControllerGateway &controller)
{
    recv_package_type_ = static_cast<PackageType>(static_cast<std::uint8_t>(base_recv_buffer_[cursor]));
    if (account_id_ == 0 && (recv_package_type_ != PackageType::LOGIN && recv_package_type_ != PackageType::REGISTER))
    {
        controller.remove_connection(connection_id_);
        return std::unexpected{ServerError::create(ErrType::UNABLE_PACKAGE, "try to send unable package")};
    }
    if (recv_package_type_ != PackageType::FILE)
    {
        recv_payload_buffer_.resize(total_length_recv_ - MINIMUM_PAYLOAD_SIZE);
    }
    ++cursor;
    recv_connection_state_ = RecvConnectionState::PACKAGE_ID;
    return {};
}

std::expected<void, ServerError> Connection::recv_package_id(std::uint32_t &cursor, IConnectionControllerGateway &controller)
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

std::expected<void, ServerError> Connection::recv_package_payload(std::uint32_t& cursor)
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

std::expected<void, ServerError> Connection::recv_file_header_length(std::uint32_t& cursor, IConnectionControllerGateway& controller, IDatabaseGateway& database)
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
            controller.remove_connection(connection_id_);
            return std::unexpected{ServerError::create(ErrType::UNABLE_PACKAGE, "try to send unable package")};
        }
        recv_file_payload_size_ = total_length_recv_ - file_frame_overhead - file_header_length_;
        auto user = database.getById(account_id_);
        if (!user.has_value())
        {
            return std::unexpected{user.error()};
        }
        if (!user.value().has_value())
        {
            controller.remove_connection(connection_id_);
            return std::unexpected{ServerError::create(ErrType::UNABLE_PACKAGE, "not logged on file send")};
        }
        if ((*user)->capacity - (*user)->used_size < recv_file_payload_size_)
        {
            controller.remove_connection(connection_id_);
            return std::unexpected{ServerError::create(ErrType::UNABLE_PACKAGE, "can't send file with this size")};
        }
        file_header_buffer_.resize(file_header_length_);
        recv_connection_state_ = RecvConnectionState::FILE_HEADER;
    }
    ++cursor;
    return {};
}

std::expected<void, ServerError> Connection::recv_file_header(std::uint32_t& cursor, IConnectionControllerGateway& controller, IStorageGateway& storage)
{
    file_header_buffer_[received_file_header_bytes_] = base_recv_buffer_[cursor];
    ++received_file_header_bytes_;
    if (received_file_header_bytes_ == file_header_length_)
    {
        auto parsed = bytesToString(file_header_buffer_);
        try
        {
            nlohmann::json json = nlohmann::json::parse(parsed);
            recv_downloading_file_info_.set_path(json["path"].get<std::string>());
        } catch (nlohmann::json::exception& e)
        {
            return std::unexpected{ServerError::create(ErrType::UNABLE_PACKAGE, "can't parse header of file package" + std::string(e.what()))};
        }
        if (auto opened = storage.create_and_open(account_id_,recv_downloading_file_info_.get_path()); !opened.has_value())
        {
            // closing connection because next N bytes will wake up our epoll thread
            controller.remove_connection(connection_id_);
            return std::unexpected{opened.error()};
        } else
        {
            recv_downloading_file_info_.set_ofstream(std::move(opened.value().fstream));
        }
        recv_connection_state_ = recv_file_payload_size_ == 0
            ? RecvConnectionState::FILE_PROCESS_PACKAGE
            : RecvConnectionState::FILE_PAYLOAD;
    }
    ++cursor;
    return {};
}

std::expected<void, ServerError> Connection::recv_file_payload(std::uint32_t& cursor, std::uint32_t chunk_size)
{
    std::uintmax_t will_written = recv_file_payload_size_ - received_file_bytes_ > chunk_size - cursor ? chunk_size - cursor : recv_file_payload_size_ - received_file_bytes_;
    recv_downloading_file_info_.get_ofstream().write(reinterpret_cast<const char *>(&base_recv_buffer_[cursor]),will_written);
    received_file_bytes_ += will_written;
    cursor += will_written;
    if (received_file_bytes_ == recv_file_payload_size_)
    {
        recv_connection_state_ = RecvConnectionState::FILE_PROCESS_PACKAGE;
    }
    return {};
}

std::expected<void, ServerError> Connection::recv_process_package(IConnectionControllerGateway& controller, IDatabaseGateway& database, IStorageGateway& storage, ISendQueueGateway& send_queue, EpollSocket& epoll_socket, ICrypto& crypto)
{
    Package package{.type = recv_package_type_, .id = recv_id_, .data = recv_payload_buffer_};
    if (auto handled = package_handler(package, *this, controller, database, send_queue, storage, epoll_socket, crypto, recv_file_payload_size_); !handled.has_value())
    {
        reset_recv_state();
        return std::unexpected{handled.error()};
    }
    reset_recv_state();
    return {};
}

std::expected<void, ServerError> Connection::recv_file_process_package(IConnectionControllerGateway& controller, IDatabaseGateway& database, IStorageGateway& storage, ISendQueueGateway& send_queue, EpollSocket& epoll_socket, ICrypto& crypto)
{
    Package package = Package::create(recv_package_type_, recv_id_, file_header_buffer_);
    const std::uintmax_t filesize = recv_file_payload_size_;
    recv_downloading_file_info_.set_successful(true);
    reset_recv_state();
    if (auto handled = package_handler(package,*this,controller,database, send_queue,storage, epoll_socket, crypto, filesize); !handled.has_value())
    {
        return std::unexpected{handled.error()};
    }
    return {};
}

std::uint32_t Connection::get_account_id()
{
    return account_id_;
}

std::expected<void, ServerError> Connection::send(IConnectionControllerGateway& controller, ISendQueueGateway& send_queue, ICrypto& crypto)
{
    while (!send_queue.get(connection_id_).empty())
    {
        if (!send_initialized_)
        {
            if (auto init = send_initialize(send_queue.get(connection_id_).front()); !init.has_value())
            {
                return std::unexpected{init.error()};
            }
            continue;
        }

        if (send_connection_state_ == SendConnectionState::TOTAL_LENGTH)
        {
            if (auto sent = send_total_length(controller, send_queue); !sent.has_value())
            {
                return std::unexpected{sent.error()};
            }
            continue;
        }
        if (send_connection_state_ == SendConnectionState::PACKAGE_TYPE)
        {
            if (auto sent = send_package_type(controller, send_queue); !sent.has_value())
            {
                return std::unexpected{sent.error()};
            }
            continue;
        }
        if (send_connection_state_ == SendConnectionState::PACKAGE_ID)
        {
            if (auto sent = send_package_id(controller, send_queue); !sent.has_value())
            {
                return std::unexpected{sent.error()};
            }
            continue;
        }
        if (send_connection_state_ == SendConnectionState::PACKAGE_PAYLOAD)
        {
            if (auto sent = send_package_payload(controller, send_queue); !sent.has_value())
            {
                return std::unexpected{sent.error()};
            }
            continue;
        }
        if (send_connection_state_ == SendConnectionState::FILE_HEADER_LENGTH)
        {
            if (auto sent = send_file_header_length(controller, send_queue); !sent.has_value())
            {
                return std::unexpected{sent.error()};
            }
            continue;
        }
        if (send_connection_state_ == SendConnectionState::FILE_HEADER)
        {
            if (auto sent = send_file_header(controller, send_queue); !sent.has_value())
            {
                return std::unexpected{sent.error()};
            }
            continue;
        }
        if (send_connection_state_ == SendConnectionState::FILE_PAYLOAD)
        {
            if (auto sent = send_file_payload(controller, send_queue, send_queue.get(connection_id_).front().file_size); !sent.has_value())
            {
                return std::unexpected{sent.error()};
            }
            continue;
        }
        if (send_connection_state_ == SendConnectionState::FILE_PROCESS_PACKAGE)
        {
            send_queue.remove(connection_id_,0);
            reset_send_state();
            continue;
        }
        if (send_connection_state_ == SendConnectionState::PROCESS_PACKAGE)
        {
            send_queue.remove(connection_id_,0);
            reset_send_state();
        }
    }

    return std::unexpected{ServerError::create(ErrType::WOULD_STOP_EPOLLOUT, "stop epollout.")};
}

std::expected<void, ServerError> Connection::send_initialize(Send& next_send)
{
    send_total_length_ = next_send.total_length;
    std::memcpy(send_total_length_buffer_.data(), asBytes(send_total_length_).data(), send_total_length_buffer_.size());
    std::memcpy(send_id_buffer_.data(), asBytes(next_send.id).data(), send_id_buffer_.size());
    send_package_type_ = next_send.package_type;
    send_header_buffer_ = next_send.package_header;

    if (send_package_type_ == PackageType::FILE)
    {
        ifs_ = std::move(next_send.file_stream);
        const std::uint64_t file_header_size = next_send.header_size;
        std::memcpy(send_file_header_length_buffer_.data(), asBytes(file_header_size).data(),send_file_header_length_buffer_.size());

        if (!ifs_.is_open())
        {
            return std::unexpected{ServerError::create(ErrType::CANT_OPEN_FILE, "cannot open file.")};
        }
    }

    send_initialized_ = true;
    return {};
}

std::expected<void, ServerError> Connection::send_total_length(IConnectionControllerGateway& controller, ISendQueueGateway& send_queue)
{
    if (auto sent = sendPart(ssl_,send_total_length_buffer_,sent_total_length_bytes_); !sent.has_value())
    {
        if (sent.error().type == ProtocolErrorType::ConnectionClosed)
        {
            controller.remove_connection(connection_id_);
            send_queue.remove(connection_id_);
            return std::unexpected{ServerError::create(ErrType::CONNECTION_CLOSED, sent.error().message)};
        }
        if (sent.error().type == ProtocolErrorType::WouldBlock)
        {
            return std::unexpected{ServerError::create(ErrType::EPOLL_BLOCK, "would block")};
        }
        return std::unexpected{ServerError::create(ErrType::SEND_ERROR, sent.error().message)};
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

std::expected<void, ServerError> Connection::send_package_type(IConnectionControllerGateway &controller, ISendQueueGateway &send_queue)
{
    if (auto sent = sendPart(ssl_,asBytes(send_package_type_),0); !sent.has_value())
    {
        if (sent.error().type == ProtocolErrorType::ConnectionClosed)
        {
            controller.remove_connection(connection_id_);
            send_queue.remove(connection_id_);
            return std::unexpected{ServerError::create(ErrType::CONNECTION_CLOSED, sent.error().message)};
        }
        if (sent.error().type == ProtocolErrorType::WouldBlock)
        {
            return std::unexpected{ServerError::create(ErrType::EPOLL_BLOCK, "would block")};
        }
        return std::unexpected{ServerError::create(ErrType::SEND_ERROR, sent.error().message)};
    }
    send_connection_state_ = SendConnectionState::PACKAGE_ID;
    return {};
}

std::expected<void, ServerError> Connection::send_package_id(IConnectionControllerGateway &controller, ISendQueueGateway &send_queue)
{
    if (auto sent = sendPart(ssl_,send_id_buffer_,sent_id_bytes_); !sent.has_value())
    {
        if (sent.error().type == ProtocolErrorType::ConnectionClosed)
        {
            controller.remove_connection(connection_id_);
            send_queue.remove(connection_id_);
            return std::unexpected{ServerError::create(ErrType::CONNECTION_CLOSED, sent.error().message)};
        }
        if (sent.error().type == ProtocolErrorType::WouldBlock)
        {
            return std::unexpected{ServerError::create(ErrType::EPOLL_BLOCK, "would block")};
        }
        return std::unexpected{ServerError::create(ErrType::SEND_ERROR, sent.error().message)};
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

std::expected<void, ServerError> Connection::send_package_payload(IConnectionControllerGateway& controller, ISendQueueGateway& send_queue)
{
    if (send_header_buffer_.empty())
    {
        send_connection_state_ = SendConnectionState::PROCESS_PACKAGE;
        return {};
    }

    if (auto sent = sendPart(ssl_,send_header_buffer_,sent_header_bytes_); !sent.has_value())
    {
        if (sent.error().type == ProtocolErrorType::ConnectionClosed)
        {
            controller.remove_connection(connection_id_);
            send_queue.remove(connection_id_);
            return std::unexpected{ServerError::create(ErrType::CONNECTION_CLOSED, sent.error().message)};
        }
        if (sent.error().type == ProtocolErrorType::WouldBlock)
        {
            return std::unexpected{ServerError::create(ErrType::EPOLL_BLOCK, "would block")};
        }
        return std::unexpected{ServerError::create(ErrType::SEND_ERROR, sent.error().message)};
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

std::expected<void, ServerError> Connection::send_file_header_length(IConnectionControllerGateway& controller, ISendQueueGateway& send_queue)
{
    if (auto sent = sendPart(ssl_,send_file_header_length_buffer_,sent_file_header_length_bytes_); !sent.has_value())
    {
        if (sent.error().type == ProtocolErrorType::ConnectionClosed)
        {
            controller.remove_connection(connection_id_);
            send_queue.remove(connection_id_);
            return std::unexpected{ServerError::create(ErrType::CONNECTION_CLOSED, sent.error().message)};
        }
        if (sent.error().type == ProtocolErrorType::WouldBlock)
        {
            return std::unexpected{ServerError::create(ErrType::EPOLL_BLOCK, "would block")};
        }
        return std::unexpected{ServerError::create(ErrType::SEND_ERROR, sent.error().message)};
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

std::expected<void, ServerError> Connection::send_file_header(IConnectionControllerGateway& controller, ISendQueueGateway& send_queue)
{
    if (auto sent = sendPart(ssl_,send_header_buffer_,sent_header_bytes_); !sent.has_value())
    {
        if (sent.error().type == ProtocolErrorType::ConnectionClosed)
        {
            controller.remove_connection(connection_id_);
            send_queue.remove(connection_id_);
            return std::unexpected{ServerError::create(ErrType::CONNECTION_CLOSED, sent.error().message)};
        }
        if (sent.error().type == ProtocolErrorType::WouldBlock)
        {
            return std::unexpected{ServerError::create(ErrType::EPOLL_BLOCK, "would block")};
        }
        return std::unexpected{ServerError::create(ErrType::SEND_ERROR, sent.error().message)};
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

std::expected<void, ServerError> Connection::send_file_payload(IConnectionControllerGateway& controller, ISendQueueGateway& send_queue, std::uint64_t file_size)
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
        ifs_.read(reinterpret_cast<char*>(send_file_buffer_.data()), bytes_to_read);
        send_file_buffer_size_ = static_cast<std::size_t>(ifs_.gcount());
        sent_file_buffer_bytes_ = 0;

        if (send_file_buffer_size_ == 0)
        {
            return std::unexpected{ServerError::create(ErrType::SEND_ERROR, "cannot read file.")};
        }
    }

    const std::span<const std::byte> file_chunk{send_file_buffer_.data(), send_file_buffer_size_};
    if (auto sent = sendPart(ssl_,file_chunk,sent_file_buffer_bytes_); !sent.has_value())
    {
        if (sent.error().type == ProtocolErrorType::ConnectionClosed)
        {
            controller.remove_connection(connection_id_);
            send_queue.remove(connection_id_);
            return std::unexpected{ServerError::create(ErrType::CONNECTION_CLOSED, sent.error().message)};
        }
        if (sent.error().type == ProtocolErrorType::WouldBlock)
        {
            return std::unexpected{ServerError::create(ErrType::EPOLL_BLOCK, "would block")};
        }
        return std::unexpected{ServerError::create(ErrType::SEND_ERROR, sent.error().message)};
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
            send_connection_state_ = SendConnectionState::FILE_PROCESS_PACKAGE;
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

bool Connection::auth()
{
    return account_id_ != 0;
}
