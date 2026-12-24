//
// Created by devnull on 24.12.2026.
//

#include "crypto.hpp"
#include <openssl/kdf.h>
#include <openssl/evp.h>
#include <openssl/core_names.h>
#include <openssl/params.h>
#include <openssl/rand.h>
#include <vector>
#include <string>
#include <stdexcept>

Crypto::Crypto(std::size_t output_length, std::uint64_t memory_kib, std::uint32_t iterations) : output_length_(output_length), memory_kib_(memory_kib), iterations_(iterations) { }

std::expected<std::vector<std::uint8_t>, ServerError> Crypto::argon2id(const std::string &password, const std::vector<std::uint8_t> &salt)
{
    EVP_KDF* kdf = EVP_KDF_fetch(nullptr, "ARGON2ID", nullptr);
    if (!kdf) return std::unexpected{ServerError::create(ErrType::ARGON2_IDENTITY_ERROR,"ARGON2ID not available (OpenSSL 3.2+)")};

    EVP_KDF_CTX* ctx = EVP_KDF_CTX_new(kdf);
    EVP_KDF_free(kdf);
    if (!ctx) return std::unexpected{ServerError::create(ErrType::ARGON2_IDENTITY_ERROR,"EVP_KDF_CTX_new failed")};

    std::vector<uint8_t> out(output_length_);

    OSSL_PARAM params[7];
    int p = 0;
    params[p++] = OSSL_PARAM_construct_octet_string(
        OSSL_KDF_PARAM_PASSWORD, const_cast<void*>(static_cast<const void*>(password.data())), password.size());
    params[p++] = OSSL_PARAM_construct_octet_string(
        OSSL_KDF_PARAM_SALT, const_cast<void*>(static_cast<const void*>(salt.data())), salt.size());
    params[p++] = OSSL_PARAM_construct_uint64(
        OSSL_KDF_PARAM_ARGON2_LANES, &parallelism_);
    params[p++] = OSSL_PARAM_construct_uint64(
        OSSL_KDF_PARAM_ARGON2_MEMCOST, &memory_kib_);
    params[p++] = OSSL_PARAM_construct_uint32(
        OSSL_KDF_PARAM_ITER, &iterations_);
    params[p] = OSSL_PARAM_construct_end();

    int rc = EVP_KDF_derive(ctx, out.data(), out.size(), params);
    EVP_KDF_CTX_free(ctx);
    if (rc != 1) return std::unexpected{ServerError::create(ErrType::ARGON2_IDENTITY_ERROR,"EVP_KDF_derive failed")};
    return out;
}

std::expected<void, ServerError> Crypto::random_bytes(std::vector<std::uint8_t>& buffer)
{
    if (buffer.size() == 0) return {};

    if (RAND_bytes(buffer.data(), buffer.size()) != 1)
    {
        return std::unexpected{ServerError::create(ErrType::OSSL_RANDOM_ERROR, "RAND_bytes failed")};
    }

    return {};
}
