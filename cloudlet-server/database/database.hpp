#ifndef CLOUDLET_DATABASE_HPP
#define CLOUDLET_DATABASE_HPP

#include <expected>
#include <pqxx/pqxx>

#include "i_database_gateway.hpp"
#include "user.hpp"
#include "error/error.hpp"

class Database final : public IDatabaseGateway
{
public:
    Database(const std::string &host, const std::string &port, const std::string &username, const std::string &db_name, const std::string &password, std::uint32_t max_reconnect_attempts_count);

    ~Database() override = default;

    Database(Database&) = delete;
    Database& operator=(Database&) = delete;

    Database(Database&& other) noexcept;
    Database& operator=(Database&& other) noexcept;

    std::expected<User,Error> addUser(std::string login, std::string password) override;

    std::expected<std::optional<User>,Error> getByLogin(std::string login) override;

    std::expected<FileInfo, Error> addFile(std::uint32_t user_id, std::uintmax_t size, std::string path) override;

    std::expected<std::optional<User>, Error> getById(std::uint32_t) override;

private:
    std::expected<void, Error> reconnect();

    std::string database_connection_string_;
    pqxx::connection connection_;
    std::uint32_t max_reconnect_attempts_count_;
};

#endif //CLOUDLET_DATABASE_HPP
