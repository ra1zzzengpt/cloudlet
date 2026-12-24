#ifndef CLOUDLET_I_CRYPTO_HPP
#define CLOUDLET_I_CRYPTO_HPP

#include <expected>
#include <vector>
#include <cstdint>
#include <error/server_error.hpp>

class ICrypto
{
public:
    ICrypto() = default;

    virtual ~ICrypto() = default;

    virtual std::expected<std::vector<std::uint8_t>, ServerError> argon2id(const std::string& password, const std::vector<std::uint8_t>& salt) = 0;

    virtual std::expected<void, ServerError> random_bytes(std::vector<std::uint8_t>& buffer) = 0;
};

#endif //CLOUDLET_I_CRYPTO_HPP
