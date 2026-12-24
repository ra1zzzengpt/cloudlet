#ifndef CLOUDLET_DATABASE_HPP
#define CLOUDLET_DATABASE_HPP

#include <expected>
#include <pqxx/pqxx>

#include <cloudlet-server/database/i_database_gateway.hpp>
#include <cloudlet-server/database/user.hpp>
#include <cloudlet-server/error/server_error.hpp>

class Database final : public IDatabaseGateway
{
public:
    Database(const std::string &host, const std::string &port, const std::string &username, const std::string &db_name, const std::string &password, std::uint32_t max_reconnect_attempts_count);

    ~Database() override = default;

    Database(Database&) = delete;
    Database& operator=(Database&) = delete;

    Database(Database&& other) noexcept;
    Database& operator=(Database&& other) noexcept;

    std::expected<User, ServerError> addUser(std::string login, std::vector<std::uint8_t> salt, std::vector<std::uint8_t> password_hash) override;

    std::expected<std::optional<User>, ServerError> getByLogin(std::string login) override;

    std::expected<FileInfo, ServerError> addFile(std::uint32_t user_id, std::uintmax_t size, std::string path) override;

    [[deprecated]] std::expected<std::optional<User>, ServerError> getById(std::uint32_t) override;

    std::expected<bool, ServerError> hasUserPermissionsToFile(std::uint32_t user_id, std::string path) override;
private:
    std::expected<void, ServerError> reconnect();

    std::string database_connection_string_;
    pqxx::connection connection_;
    std::uint32_t max_reconnect_attempts_count_;
};

#endif //CLOUDLET_DATABASE_HPP
