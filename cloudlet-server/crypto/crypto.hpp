#ifndef CLOUDLET_CRYPTO_HPP
#define CLOUDLET_CRYPTO_HPP
#include "i_crypto.hpp"

class Crypto : public ICrypto
{
public:
    Crypto(std::size_t output_length, std::uint64_t memory_kib, std::uint32_t iterations);

    ~Crypto() override = default;

    std::expected<std::vector<std::uint8_t>, ServerError> argon2id(const std::string &password, const std::vector<std::uint8_t> &salt) override;

    std::expected<void, ServerError> random_bytes(std::vector<std::uint8_t>& buffer) override;
private:
    std::size_t output_length_;
    std::uint64_t memory_kib_;
    std::uint32_t iterations_;
    std::uint64_t parallelism_ = 1;
};

#endif //CLOUDLET_CRYPTO_HPP
