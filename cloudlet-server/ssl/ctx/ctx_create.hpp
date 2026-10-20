#ifndef CLOUDLET_SERVER_CTX_CREATE_HPP
#define CLOUDLET_SERVER_CTX_CREATE_HPP
#include <expected>
#include <openssl/ssl.h>
#include <error/error.hpp>

std::expected<SSL_CTX*,Error> create_ssl_context(const std::string& path_to_cert, const std::string& path_to_key);

#endif // CLOUDLET_SERVER_CTX_CREATE_HPP
