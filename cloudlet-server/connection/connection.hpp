//
// Created by arch on 10/21/26.
//

#ifndef CLOUDLET_CONNECTION_HPP
#define CLOUDLET_CONNECTION_HPP

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <string>
#include <openssl/types.h>
#include <cloudlet-server/sockets/socket.hpp>
#include <array>
#include <expected>
#include <vector>

#include <cloudlet-protocol/package/package.hpp>
#include <cloudlet-server/connection/controller/i_connection_controller_gateway.hpp>
#include <cloudlet-server/database/database.hpp>
#include <cloudlet-server/error/server_error.hpp>
#include <cloudlet-server/queue/send_queue.hpp>
#include <cloudlet-server/sockets/epoll_socket.hpp>
#include <cloudlet-server/storage/storage.hpp>

#include "downloading_file_info.hpp"
#include "crypto/i_crypto.hpp"

class ConnectionController;

enum class RecvConnectionState
{
    TOTAL_LENGTH,
    PACKAGE_TYPE,
    PACKAGE_ID,
    PACKAGE_PAYLOAD,
    PROCESS_PACKAGE,
    FILE_HEADER_LENGTH,
    FILE_HEADER,
    FILE_PAYLOAD,
    FILE_PROCESS_PACKAGE,
};

enum class SendConnectionState
{
    TOTAL_LENGTH,
    PACKAGE_TYPE,
    PACKAGE_ID,
    PACKAGE_PAYLOAD,
    PROCESS_PACKAGE,
    FILE_HEADER_LENGTH,
    FILE_HEADER,
    FILE_PAYLOAD,
    FILE_PROCESS_PACKAGE,
};

// Connection RAII
class Connection final
{
public:
    Connection(Socket socket, SSL* ssl, std::string ip_address, std::uint16_t port, std::uint32_t connection_id);
    ~Connection();

    Connection(Connection&) = delete;
    Connection& operator=(Connection&) = delete;

    Connection(Connection&& other) noexcept;
    Connection& operator=(Connection&& other) noexcept;

    [[nodiscard]] Socket& get_socket();

    [[nodiscard]] SSL* get_ssl();

    [[nodiscard]] std::uint32_t get_connection_id();

    [[nodiscard]] std::uint32_t get_account_id();

    // Handling current connection state
    [[nodiscard]] std::expected<void, ServerError> recv(IConnectionControllerGateway& controller, IDatabaseGateway& database, IStorageGateway& storage, ISendQueueGateway& send_queue, EpollSocket& epoll_socket, ICrypto& crypto);

    [[nodiscard]] std::expected<void, ServerError> send(IConnectionControllerGateway& connection_controller, ISendQueueGateway& send_queue, ICrypto& crypto);

    void set_account_id(std::uint32_t new_id);

    bool auth();

    std::chrono::system_clock::time_point get_last_activity();
private:
    void reset_recv_state();

    void reset_send_state();

    // recv state handlers
    std::expected<void, ServerError> recv_total_length(std::uint32_t& cursor, IConnectionControllerGateway& controller);

    std::expected<void, ServerError> recv_package_type(std::uint32_t& cursor, IConnectionControllerGateway& controller);

    std::expected<void, ServerError> recv_package_id(std::uint32_t& cursor, IConnectionControllerGateway& controller);

    std::expected<void, ServerError> recv_package_payload(std::uint32_t& cursor);

    std::expected<void, ServerError> recv_file_header_length(std::uint32_t& cursor, IConnectionControllerGateway& controller, IDatabaseGateway& database);

    std::expected<void, ServerError> recv_file_header(std::uint32_t& cursor, IConnectionControllerGateway& controller, IStorageGateway& storage);

    std::expected<void, ServerError> recv_file_payload(std::uint32_t& cursor, std::uint32_t chunk_size);

    std::expected<void, ServerError> recv_process_package(IConnectionControllerGateway& controller, IDatabaseGateway& database, IStorageGateway& storage, ISendQueueGateway& send_queue, EpollSocket& epoll_socket, ICrypto& crypto);

    std::expected<void, ServerError> recv_file_process_package(IConnectionControllerGateway& controller, IDatabaseGateway& database, IStorageGateway& storage, ISendQueueGateway& send_queue, EpollSocket& epoll_socket, ICrypto& crypto);

    // send state handlers
    std::expected<void, ServerError> send_initialize(Send& next_send);

    std::expected<void, ServerError> send_total_length(IConnectionControllerGateway& controller, ISendQueueGateway& send_queue);

    std::expected<void, ServerError> send_package_type(IConnectionControllerGateway& controller, ISendQueueGateway& send_queue);

    std::expected<void, ServerError> send_package_id(IConnectionControllerGateway& controller, ISendQueueGateway& send_queue);

    std::expected<void, ServerError> send_package_payload(IConnectionControllerGateway& controller, ISendQueueGateway& send_queue);

    std::expected<void, ServerError> send_file_header_length(IConnectionControllerGateway& controller, ISendQueueGateway& send_queue);

    std::expected<void, ServerError> send_file_header(IConnectionControllerGateway& controller, ISendQueueGateway& send_queue);

    std::expected<void, ServerError> send_file_payload(IConnectionControllerGateway& controller, ISendQueueGateway& send_queue, std::uint64_t file_size);

    Socket socket_;
    SSL* ssl_;

    std::string ip_address_;
    std::uint16_t port_;

    std::uint32_t account_id_;

    std::uint32_t connection_id_;

    RecvConnectionState recv_connection_state_;

    SendConnectionState send_connection_state_;

    bool send_initialized_;

    std::array<std::byte,51200> base_recv_buffer_;
    // recv
    PackageType recv_package_type_;

    std::uint32_t header_received_bytes_;

    std::uint32_t recv_id_;
    std::array<std::byte,4> recv_id_buffer_;
    std::uint32_t recv_id_bytes_;

    std::uint32_t total_length_received_;
    std::array<std::byte,8> total_length_buffer_;
    std::uint64_t total_length_recv_;

    std::uint32_t file_header_length_bytes_;
    std::array<std::byte,8> file_header_length_buffer_;
    std::uint64_t file_header_length_;

    std::uint64_t received_file_header_bytes_;
    std::vector<std::byte> file_header_buffer_;

    std::uint64_t received_file_bytes_;

    std::uint64_t recv_file_payload_size_;

    std::uint64_t recv_payload_bytes_;
    std::vector<std::byte> recv_payload_buffer_;

    DownloadingFileInfo recv_downloading_file_info_;

    // send
    PackageType send_package_type_;

    std::uint64_t send_total_length_;
    std::array<std::byte,8> send_total_length_buffer_;
    std::uint64_t sent_total_length_bytes_;

    std::array<std::byte,4> send_id_buffer_;
    std::uint32_t sent_id_bytes_;

    std::vector<std::byte> send_header_buffer_;
    std::uint32_t sent_header_bytes_;

    std::array<std::byte,8> send_file_header_length_buffer_;
    std::uint32_t sent_file_header_length_bytes_;

    std::ifstream ifs_;
    std::uint64_t sent_file_payload_bytes_;
    std::array<std::byte,51200> send_file_buffer_;
    std::size_t send_file_buffer_size_;
    std::size_t sent_file_buffer_bytes_;

    // todo make ping model with dynamic maximum last activity
    std::chrono::system_clock::time_point last_activity_;
};


#endif //CLOUDLET_CONNECTION_HPP
