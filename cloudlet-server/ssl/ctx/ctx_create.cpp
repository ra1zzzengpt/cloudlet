#include <ssl/ctx/ctx_create.hpp>

std::expected<SSL_CTX*,Error> create_ssl_context(const std::string& path_to_cert, const std::string& path_to_key)
{
    SSL_CTX* ctx = SSL_CTX_new(TLS_server_method());

    if (ctx == nullptr)
    {
        return std::unexpected{Error{.type = SslCtxNew, .message = "ssl_ctx_new failed"}};
    }

    SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION);

    if (SSL_CTX_use_certificate_file(ctx, path_to_cert.c_str(), SSL_FILETYPE_PEM) != 1)
    {
        return std::unexpected{Error{.type = SslCtxUseCert, .message = "SSL_CTX_use_certificate_file failed"}};
    }

    if (SSL_CTX_use_PrivateKey_file(ctx, path_to_key.c_str(), SSL_FILETYPE_PEM) != 1)
    {
        return std::unexpected{Error{.type = SslCtxUseKey, .message = "SSL_CTX_use_PrivateKey_file failed"}};
    }

    if (SSL_CTX_check_private_key(ctx) != 1)
    {
        return std::unexpected{Error{.type = SslCtxCheck, .message = "SSL_CTX_check_private_key failed"}};
    }

    return ctx;
}