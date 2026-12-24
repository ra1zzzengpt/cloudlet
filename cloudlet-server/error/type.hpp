#ifndef CLOUDLET_SERVER_ERROR_TYPE_HPP
#define CLOUDLET_SERVER_ERROR_TYPE_HPP

enum class ErrType
{
    UNKNOWN_ERROR,
    SET_SOCKET_OPTIONS,
    NETWORK_TO_PRESENTATION,
    BIND,
    LISTEN,
    SSL_CTX_NEW,
    SSL_CTX_USE_CERT,
    SSL_CTX_USE_KEY,
    SSL_CTX_CHECK,
    SSL_HANDSHAKE,
    EPOLL_ADD,
    EPOLL_REMOVE,
    EPOLL_MOD,
    EPOLL_WAIT,
    TCP_ACCEPT,
    EPOLL_BLOCK,
    RECV_CONNECTION,
    DECODE_ERROR,
    DATABASE_CONNECTION_ERROR,
    DATABASE_ERROR,
    PARSE_PACKAGE_PAYLOAD_ERROR,
    SEND_ERROR,
    UNABLE_PACKAGE,
    UNEXPECTED_LENGTH,
    WOULD_ADD_EPOLLOUT,
    WOULD_STOP_EPOLLOUT,
    FILE_NOT_FOUND,
    CANT_CREATE_DIRECTORIES,
    CANT_OPEN_FILE,
    CONNECTION_CLOSED,
    PARSE_ERROR,
    ARGON2_IDENTITY_ERROR,
    OSSL_RANDOM_ERROR,
};

inline std::string ErrType_to_string(const ErrType& type)
{
    switch (type)
    {
        case ErrType::UNKNOWN_ERROR:               return "UNKNOWN_ERROR";
        case ErrType::SET_SOCKET_OPTIONS:          return "SET_SOCKET_OPTIONS";
        case ErrType::NETWORK_TO_PRESENTATION:     return "NETWORK_TO_PRESENTATION";
        case ErrType::BIND:                        return "BIND";
        case ErrType::LISTEN:                      return "LISTEN";
        case ErrType::SSL_CTX_NEW:                 return "SSL_CTX_NEW";
        case ErrType::SSL_CTX_USE_CERT:            return "SSL_CTX_USE_CERT";
        case ErrType::SSL_CTX_USE_KEY:             return "SSL_CTX_USE_KEY";
        case ErrType::SSL_CTX_CHECK:               return "SSL_CTX_CHECK";
        case ErrType::SSL_HANDSHAKE:               return "SSL_HANDSHAKE";
        case ErrType::EPOLL_ADD:                   return "EPOLL_ADD";
        case ErrType::EPOLL_REMOVE:                return "EPOLL_REMOVE";
        case ErrType::EPOLL_MOD:                   return "EPOLL_MOD";
        case ErrType::EPOLL_WAIT:                  return "EPOLL_WAIT";
        case ErrType::TCP_ACCEPT:                  return "TCP_ACCEPT";
        case ErrType::EPOLL_BLOCK:                 return "EPOLL_BLOCK";
        case ErrType::RECV_CONNECTION:             return "RECV_CONNECTION";
        case ErrType::DECODE_ERROR:                return "DECODE_ERROR";
        case ErrType::DATABASE_CONNECTION_ERROR:   return "DATABASE_CONNECTION_ERROR";
        case ErrType::DATABASE_ERROR:              return "DATABASE_ERROR";
        case ErrType::PARSE_PACKAGE_PAYLOAD_ERROR: return "PARSE_PACKAGE_PAYLOAD_ERROR";
        case ErrType::SEND_ERROR:                  return "SEND_ERROR";
        case ErrType::UNABLE_PACKAGE:              return "UNABLE_PACKAGE";
        case ErrType::UNEXPECTED_LENGTH:           return "UNEXPECTED_LENGTH";
        case ErrType::WOULD_ADD_EPOLLOUT:          return "WOULD_ADD_EPOLLOUT";
        case ErrType::WOULD_STOP_EPOLLOUT:         return "WOULD_STOP_EPOLLOUT";
        case ErrType::FILE_NOT_FOUND:              return "FILE_NOT_FOUND";
        case ErrType::CANT_CREATE_DIRECTORIES:     return "CANT_CREATE_DIRECTORIES";
        case ErrType::CANT_OPEN_FILE:              return "CANT_OPEN_FILE";
        case ErrType::CONNECTION_CLOSED:           return "CONNECTION_CLOSED";
        case ErrType::PARSE_ERROR:                 return "PARSE_ERROR";
        case ErrType::ARGON2_IDENTITY_ERROR:       return "ARGON2_IDENTITY_ERROR";
        case ErrType::OSSL_RANDOM_ERROR:           return "OSSL_RANDOM_ERROR";
        default:                                   return "UNKNOWN_ERROR";
    }
}

#endif
