#ifndef CLOUDLET_DATABASE_HPP
#define CLOUDLET_DATABASE_HPP

#include <expected>
#include <pqxx/pqxx>

#include "user.hpp"
#include "error/error.hpp"

class Database final
{
public:
    Database(const std::string &host, const std::string &port, const std::string &username, const std::string &db_name, const std::string &password, std::uint32_t max_reconnect_attempts_count);

    ~Database() = default;

    Database(Database&) = delete;
    Database& operator=(Database&) = delete;

    Database(Database&& other);
    Database& operator=(Database&& other);

    std::expected<std::pair<std::uint32_t,bool>,Error> addUser(std::string login, std::string password);

    std::expected<std::optional<User>,Error> getByLogin(std::string login);

private:
    std::expected<void, Error> reconnect();

    std::string database_connection_string_;
    pqxx::connection connection_;
    std::uint32_t max_reconnect_attempts_count_;
};

#endif //CLOUDLET_DATABASE_HPP
