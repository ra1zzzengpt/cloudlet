#include <cloudlet-server/ssl/ctx/ctx_create.hpp>

std::expected<SSL_CTX*, ServerError> create_ssl_context(const std::string& path_to_cert, const std::string& path_to_key)
{
    SSL_CTX* ctx = SSL_CTX_new(TLS_server_method());

    if (ctx == nullptr)
    {
        return std::unexpected{ServerError::create(ErrType::SSL_CTX_NEW, "ssl_ctx_new failed")};
    }

    SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION);

    if (SSL_CTX_use_certificate_file(ctx, path_to_cert.c_str(), SSL_FILETYPE_PEM) != 1)
    {
        return std::unexpected{ServerError::create(ErrType::SSL_CTX_USE_CERT, "SSL_CTX_use_certificate_file failed")};
    }

    if (SSL_CTX_use_PrivateKey_file(ctx, path_to_key.c_str(), SSL_FILETYPE_PEM) != 1)
    {
        return std::unexpected{ServerError::create(ErrType::SSL_CTX_USE_KEY, "SSL_CTX_use_PrivateKey_file failed")};
    }

    if (SSL_CTX_check_private_key(ctx) != 1)
    {
        return std::unexpected{ServerError::create(ErrType::SSL_CTX_CHECK, "SSL_CTX_check_private_key failed")};
    }

    return ctx;
}