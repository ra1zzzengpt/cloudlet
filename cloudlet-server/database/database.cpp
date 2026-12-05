//
// Created by devnull on 26.10.2026.
//

#include <cloudlet-server/database/database.hpp>
#include <iostream>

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
    throw ServerError::create(ErrType::DATABASE_CONNECTION_ERROR, e.what());
}

Database &Database::operator=(Database &&other) noexcept
{
    if (this != &other)
    {
        max_reconnect_attempts_count_ = other.max_reconnect_attempts_count_;
        database_connection_string_ = other.database_connection_string_;
        connection_ = std::move(other.connection_);
    }
    return *this;
}

Database::Database(Database &&other) noexcept :
    database_connection_string_(other.database_connection_string_),
    connection_(std::move(other.connection_)),
    max_reconnect_attempts_count_(other.max_reconnect_attempts_count_)
{ }

std::expected<User, ServerError> Database::addUser(std::string login, std::string password)
{
    std::uint32_t reconnect_attempts = 0;
    while (reconnect_attempts != max_reconnect_attempts_count_)
    {
        try
        {
            pqxx::work transaction(connection_);
            // language=SQL
            pqxx::result result = transaction.exec("INSERT INTO users (login,password) VALUES ($1,$2) RETURNING id,admin,capacity,used_size",
                                                   pqxx::params(login, password));
            // language=SQL
            pqxx::result result_files = transaction.exec("SELECT files.id,files.owner_id,files.size,files.path FROM files WHERE files.owner_id = $1", pqxx::params(result.one_row()["id"].as<std::uint32_t>()));
            transaction.commit();
            return User{result.one_row()["id"].as<std::uint32_t>(),login,password,result.one_row()["admin"].as<bool>(),result.one_row()["capacity"].as<std::uintmax_t>(), result.one_row()["used_size"].as<std::uintmax_t>()};
        } catch (pqxx::broken_connection& e)
        {
            if (reconnect_attempts != max_reconnect_attempts_count_)
            {
                reconnect_attempts++;
                unused(reconnect());
            } else
            {
                return std::unexpected{ServerError::create(ErrType::DATABASE_CONNECTION_ERROR, e.what())};
            }
        } catch (pqxx::failure &e)
        {
            return std::unexpected{ServerError::create(ErrType::DATABASE_ERROR, e.what())};
        }
    }
    return std::unexpected{ServerError::create(ErrType::UNKNOWN_ERROR, "database unknown error")};
}

std::expected<std::optional<User>, ServerError> Database::getByLogin(std::string login)
{
    std::uint32_t reconnect_attempts = 0;
    while (reconnect_attempts != max_reconnect_attempts_count_)
    try
    {
        pqxx::work transaction(connection_);
        // language=SQL
        pqxx::result result = transaction.exec("SELECT id,password,admin,capacity,used_size FROM users WHERE login = $1", pqxx::params(login));
        // language=SQL
        pqxx::result result_files = transaction.exec("SELECT files.id,files.owner_id,files.size,files.path FROM files WHERE files.owner_id = $1", pqxx::params(result.one_row()["id"].as<std::uint32_t>()));
        transaction.commit();
        std::vector<FileInfo> file_infos;
        for (auto line : result_files) {
            try
            {
                FileInfo file_info;
                file_info.id = line["id"].as<std::uint32_t>();
                file_info.owner_id = line["owner_id"].as<std::uint32_t>();
                file_info.size = line["size"].as<std::uintmax_t>();
                file_info.path = line["path"].as<std::string>();
                file_infos.push_back(file_info);
            } catch (pqxx::failure& e)
            {
                return std::unexpected{ServerError::create(ErrType::DATABASE_ERROR, e.what())};
            }
        }

        if (result.empty())
        {
            return std::nullopt;
        }

        return User{.id = result.one_row()["id"].as<std::uint32_t>(), .login = login, .password = result.one_row()["password"].as<std::string>(), .admin = result.one_row()["admin"].as<bool>(), .capacity = result.one_row()["capacity"].as<std::uintmax_t>(), .used_size = result.one_row()["used_size"].as<std::uintmax_t>(), .file_infos = file_infos};
    } catch (pqxx::broken_connection& e)
    {
        if (reconnect_attempts != max_reconnect_attempts_count_)
        {
            reconnect_attempts++;
            unused(reconnect());
        } else
        {
            return std::unexpected{ServerError::create(ErrType::DATABASE_CONNECTION_ERROR, e.what())};
        }
    } catch (pqxx::failure &e)
    {
        return std::unexpected{ServerError::create(ErrType::DATABASE_ERROR, e.what())};
    }
    return std::unexpected{ServerError::create(ErrType::UNKNOWN_ERROR, "database unknown error")};

}

std::expected<FileInfo, ServerError> Database::addFile(std::uint32_t user_id, std::uintmax_t size, std::string path)
{
    std::uint32_t reconnect_attempts = 0;
    while (reconnect_attempts != max_reconnect_attempts_count_)
        try
        {
            pqxx::work transaction(connection_);
            // language=SQL
            pqxx::result result = transaction.exec("INSERT INTO files (owner_id, size, path) VALUES ($1,$2,$3) RETURNING id,owner_id,size,path", pqxx::params(user_id,size,path));
            // language=SQL
            transaction.exec("UPDATE users SET used_size = used_size + $2 WHERE id = $1", pqxx::params(user_id,size));
            transaction.commit();

            return FileInfo{.id = result.one_row()["id"].as<std::uint32_t>(), .owner_id = result.one_row()["owner_id"].as<std::uint32_t>(), .size = result.one_row()["size"].as<std::uintmax_t>(), .path = result.one_row()["path"].as<std::string>()};
        } catch (pqxx::broken_connection& e)
        {
            if (reconnect_attempts != max_reconnect_attempts_count_)
            {
                reconnect_attempts++;
                unused(reconnect());
            } else
            {
                return std::unexpected{ServerError::create(ErrType::DATABASE_CONNECTION_ERROR, e.what())};
            }
        } catch (pqxx::failure &e)
        {
            return std::unexpected{ServerError::create(ErrType::DATABASE_ERROR, e.what())};
        }
    return std::unexpected{ServerError::create(ErrType::UNKNOWN_ERROR, "database unknown error")};
}

std::expected<std::optional<User>, ServerError> Database::getById(std::uint32_t id)
{
    std::uint32_t reconnect_attempts = 0;
    while (reconnect_attempts != max_reconnect_attempts_count_)
        try
        {
            pqxx::work transaction(connection_);
            // language=SQL
            pqxx::result result = transaction.exec("SELECT id,login,password,admin,capacity,used_size FROM users WHERE id = $1", pqxx::params(id));
            transaction.commit();

            if (result.empty())
            {
                return std::nullopt;
            }

            return User{.id = id, .login = result.one_row()["login"].as<std::string>(), .password = result.one_row()["password"].as<std::string>(), .admin = result.one_row()["admin"].as<bool>(), .capacity = result.one_row()["capacity"].as<std::uintmax_t>(), .used_size = result.one_row()["used_size"].as<std::uintmax_t>()};
        } catch (pqxx::broken_connection& e)
        {
            if (reconnect_attempts != max_reconnect_attempts_count_)
            {
                reconnect_attempts++;
                unused(reconnect());
            } else
            {
                return std::unexpected{ServerError::create(ErrType::DATABASE_CONNECTION_ERROR, e.what())};
            }
        } catch (pqxx::failure &e)
        {
            return std::unexpected{ServerError::create(ErrType::DATABASE_ERROR, e.what())};
        }
    return std::unexpected{ServerError::create(ErrType::UNKNOWN_ERROR, "database unknown error")};
}

std::expected<bool, ServerError> Database::hasUserPermissionsToFile(std::uint32_t user_id, std::string path)
{
    std::uint32_t reconnect_attempts = 0;
    while (reconnect_attempts != max_reconnect_attempts_count_)
        try
        {
            pqxx::work transaction(connection_);
            // language=SQL
            pqxx::result result = transaction.exec("SELECT EXISTS(SELECT 1 FROM files WHERE owner_id = $1 AND path = $2) AS found", pqxx::params(user_id,path));
            transaction.commit();

            return result.one_row()["found"].as<bool>();
        } catch (pqxx::broken_connection& e)
        {
            if (reconnect_attempts != max_reconnect_attempts_count_)
            {
                reconnect_attempts++;
                unused(reconnect());
            } else
            {
                return std::unexpected{ServerError::create(ErrType::DATABASE_CONNECTION_ERROR, e.what())};
            }
        } catch (pqxx::failure &e)
        {
            return std::unexpected{ServerError::create(ErrType::DATABASE_ERROR, e.what())};
        }
    return std::unexpected{ServerError::create(ErrType::UNKNOWN_ERROR, "database unknown error")};
}

std::expected<void, ServerError> Database::reconnect()
{
    try
    {
        connection_ = pqxx::connection(database_connection_string_);
    } catch (pqxx::failure& e)
    {
        return std::unexpected{ServerError::create(ErrType::DATABASE_CONNECTION_ERROR, e.what())};
    }
    return {};
}
