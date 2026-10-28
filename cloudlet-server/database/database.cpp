//
// Created by devnull on 26.10.2026.
//

#include "database.hpp"

namespace
{
    // unused functions with [[nodiscard]] labels are placed in the function to avoid receiving a warning,
    // std::expected has this label by default.
    template <typename T> void unused(T){}
}

Database::Database(
    const std::string& host,
    const std::string& port,
    const std::string& username,
    const std::string& db_name,
    const std::string& password,
    const std::uint32_t max_reconnect_attempts_count
    )
    try: database_connection_string_(
        "host=" + host +
        " port=" + port +
        " user=" + username +
        " dbname=" + db_name +
        " password=" + password),
    connection_(database_connection_string_), max_reconnect_attempts_count_(max_reconnect_attempts_count)
{
}
catch (const pqxx::failure& e)
{
    throw Error{
        .type = DatabaseConnectionError,
        .message = e.what()
    };
}

Database &Database::operator=(Database &&other)
{
    if (this != &other)
    {
        max_reconnect_attempts_count_ = other.max_reconnect_attempts_count_;
        database_connection_string_ = other.database_connection_string_;
        connection_ = std::move(other.connection_);
    }
    return *this;
}

Database::Database(Database &&other) :
    database_connection_string_(other.database_connection_string_),
    connection_(std::move(other.connection_)),
    max_reconnect_attempts_count_(other.max_reconnect_attempts_count_)
{ }

std::expected<std::pair<std::uint32_t,bool>, Error> Database::addUser(std::string login, std::string password)
{
    std::uint32_t reconnect_attempts = 0;
    while (reconnect_attempts != max_reconnect_attempts_count_)
    {
        try
        {
            pqxx::work transaction(connection_);
            // language=SQL
            pqxx::result result = transaction.exec("INSERT INTO users (login,password) VALUES ($1,$2) RETURNING id,admin",
                                                   pqxx::params(login, password));
            transaction.commit();
            return std::pair{result.one_row()["id"].as<std::uint32_t>(),result.one_row()["admin"].as<bool>()};
        } catch (pqxx::broken_connection& e)
        {
            if (reconnect_attempts != max_reconnect_attempts_count_)
            {
                reconnect_attempts++;
                unused(reconnect());
            } else
            {
                return std::unexpected{Error{.type = DatabaseConnectionError, .message = e.what()}};
            }
        } catch (pqxx::failure &e)
        {
            return std::unexpected{Error{.type = DatabaseError, .message = e.what()}};
        }
    }
    return std::unexpected{Error{.type = UnknownError, .message = "database unknown error"}};
}

std::expected<std::optional<User>, Error> Database::getByLogin(std::string login)
{
    std::uint32_t reconnect_attempts = 0;
    while (reconnect_attempts != max_reconnect_attempts_count_)
    try
    {
        pqxx::work transaction(connection_);
        // language=SQL
        pqxx::result result = transaction.exec("SELECT id,password,admin FROM users WHERE login = $1", pqxx::params(login));
        transaction.commit();

        if (result.empty())
        {
            return std::nullopt;
        }

        return User{.id = result.one_row()["id"].as<std::uint32_t>(), .login = login, .password = result.one_row()["password"].as<std::string>(), .admin = result.one_row()["admin"].as<bool>()};
    } catch (pqxx::broken_connection& e)
    {
        if (reconnect_attempts != max_reconnect_attempts_count_)
        {
            reconnect_attempts++;
            unused(reconnect());
        } else
        {
            return std::unexpected{Error{.type = DatabaseConnectionError, .message = e.what()}};
        }
    } catch (pqxx::failure &e)
    {
        return std::unexpected{Error{.type = DatabaseError, .message = e.what()}};
    }
    return std::unexpected{Error{.type = UnknownError, .message = "database unknown error"}};

}

std::expected<void, Error> Database::reconnect()
{
    try
    {
        connection_ = pqxx::connection(database_connection_string_);
    } catch (pqxx::failure& e)
    {
        return std::unexpected{Error{.type = DatabaseConnectionError, .message = e.what()}};
    }
    return {};
}
