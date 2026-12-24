//
// Created by arch on 10/29/26.
//

#ifndef CLOUDLET_CONNECTION_HPP
#define CLOUDLET_CONNECTION_HPP
#include <cstdint>
#include <expected>
#include <memory>
#include <span>
#include <vector>
#include <openssl/types.h>
#include <fstream>

#include <cloudlet-client/core/network/domain/socket.hpp>
#include <cloudlet-client/core/domain/error/core_error.hpp>
#include <cloudlet-client/core/gateways/i_connection_gateway.hpp>
#include <cloudlet-client/core/gateways/i_local_storage_gateway.hpp>
#include <cloudlet-client/core/gateways/i_package_tracer.hpp>
#include <cloudlet-client/core/gateways/i_packages_queue_gateway.hpp>
#include <cloudlet-client/core/infrastructure/storage_controller.hpp>

#include "downloading_file_info.hpp"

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

// connection Object (contains SSL* and client socket)
class Connection final : public std::enable_shared_from_this<Connection>, public IConnectionGateway
{
public:
    Connection() = default;

    ~Connection() override;

    Connection(Connection&) = delete;
    Connection& operator=(Connection&) = delete;

    Connection(Connection&& other) noexcept;

    std::expected<void,CoreError> connect(std::string& path_to_CA_file, std::string& ip_address, std::uint16_t host) override;

    std::expected<void,CoreError> send(IPackagesQueueGateway& requests_queue) override;

    std::expected<void,CoreError> recv(IPackageTracer& package_tracer, ILocalStorageGateway& storage_gateway) override;

    const Socket& get_socket() const;

private:

    void reset_recv_state();
    void reset_recv_file_state();

    void reset_send_state();
    void reset_send_file_state();

    std::array<std::byte,51200> base_recv_buffer_;

    std::uint64_t length_;
    std::array<std::byte,8> length_buffer_{};
    std::uint32_t length_received_{0};

    std::vector<std::byte> payload_buffer_{};
    std::uint64_t payload_received_{0};

    // recv
    RecvConnectionState recv_connection_state_;
    PackageType recv_package_type_;

    std::uint32_t header_received_bytes_;

    std::uint32_t recv_id_;
    std::array<std::byte,4> recv_id_buffer_;
    std::uint32_t recv_id_bytes_;

    std::uint32_t total_length_received_;
    std::array<std::byte,8> total_length_buffer_;
    std::uint64_t total_length_recv_;

    std::expected<void,CoreError> recv_package_type(std::uint32_t& cursor);

    std::expected<void,CoreError> recv_package_id(std::uint32_t& cursor);

    std::expected<void,CoreError> recv_total_length(std::uint32_t& cursor);

    std::uint32_t file_header_length_bytes_;
    std::array<std::byte,8> file_header_length_buffer_;
    std::uint64_t file_header_length_;

    std::uint64_t received_file_header_bytes_;
    std::vector<std::byte> file_header_buffer_;

    std::expected<void,CoreError> recv_file_header_length(std::uint32_t& cursor);

    std::expected<void,CoreError> recv_file_header(std::uint32_t& cursor, ILocalStorageGateway& storage_controller);

    std::uint64_t received_file_bytes_;

    std::uint64_t recv_file_payload_size_;

    std::expected<void,CoreError> recv_file_payload(std::uint32_t& cursor, std::uint32_t chunk_size);

    std::uint64_t recv_payload_bytes_;
    std::vector<std::byte> recv_payload_buffer_;

    std::expected<void,CoreError> recv_package_payload(std::uint32_t& cursor);

    //std::ofstream ofs_;
    //std::string recv_file_path_;
    DownloadingFileInfo recv_download_file_info_;
    std::function<void(std::uintmax_t)> file_recv_callback_{nullptr};

    // send
    SendConnectionState send_connection_state_;
    bool send_initialized_{false};
    std::expected<void,CoreError> send_initialize(Send& send);
    PackageType send_package_type_;

    std::uint64_t send_total_length_;
    std::array<std::byte,8> send_total_length_buffer_;
    std::uint64_t sent_total_length_bytes_;
    std::expected<void,CoreError> send_total_length();

    std::array<std::byte,4> send_id_buffer_;
    std::uint32_t sent_id_bytes_;

    std::expected<void,CoreError> send_package_type();
    std::expected<void,CoreError> send_package_id();

    std::vector<std::byte> send_header_buffer_;
    std::uint32_t sent_header_bytes_;
    std::expected<void,CoreError> send_header();
    std::expected<void,CoreError> send_file_header();

    std::array<std::byte,8> send_file_header_length_buffer_;
    std::uint32_t sent_file_header_length_bytes_;
    std::expected<void,CoreError> send_file_header_length();

    std::ifstream ifs_;
    std::uint64_t sent_file_payload_bytes_;
    std::array<std::byte,51200> send_file_buffer_;
    std::size_t send_file_buffer_size_;
    std::size_t sent_file_buffer_bytes_;
    std::function<void(std::uintmax_t)> file_send_callback_{nullptr};
    std::expected<void,CoreError> send_file_payload(std::uintmax_t file_size);

    SSL_CTX* ctx_{nullptr};
    SSL* ssl_{nullptr};
    Socket socket_{-1};
};


#endif //CLOUDLET_CONNECTION_HPP
