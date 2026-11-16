#ifndef CLOUDLET_SERVER_ERROR_TYPE_HPP
#define CLOUDLET_SERVER_ERROR_TYPE_HPP

enum ErrType
{
    UnknownError,
    SetSocketOptions,
    NetworkToPresentation,
    Bind,
    Listen,
    SslCtxNew,
    SslCtxUseCert,
    SslCtxUseKey,
    SslCtxCheck,
    SslHandshake,
    EpollAdd,
    EpollRemove,
    EpollMod,
    EpollWait,
    TcpAccept,
    EPOLL_BLOCK,
    RecvConnection,
    DecodeError,
    DatabaseConnectionError,
    DatabaseError,
    ParsePackagePayloadError,
    SendError,
    UnablePackage,
    UnexpectedLength,
    WOULD_ADD_EPOLLOUT,
    WOULD_STOP_EPOLLOUT,
    FILE_NOT_FOUND,
    CANT_CREATE_DIRECTORIES,
    CANT_OPEN_FILE,
    CONNECTION_CLOSED,
    PARSE_ERROR,
};

inline std::string ErrType_to_string(const ErrType& type)
{
    switch (type)
    {
        case UnknownError:             return "UnknownError";
        case SetSocketOptions:         return "SetSocketOptions";
        case NetworkToPresentation:    return "NetworkToPresentation";
        case Bind:                     return "Bind";
        case Listen:                   return "Listen";
        case SslCtxNew:                return "SslCtxNew";
        case SslCtxUseCert:            return "SslCtxUseCert";
        case SslCtxUseKey:             return "SslCtxUseKey";
        case SslCtxCheck:              return "SslCtxCheck";
        case SslHandshake:             return "SslHandshake";
        case EpollAdd:                 return "EpollAdd";
        case EpollRemove:              return "EpollRemove";
        case EpollWait:                return "EpollWait";
        case TcpAccept:                return "TcpAccept";
        case EPOLL_BLOCK:              return "EPOLL_BLOCK";
        case RecvConnection:           return "RecvConnection";
        case DecodeError:              return "DecodeError";
        case DatabaseConnectionError:  return "DatabaseConnectionError";
        case DatabaseError:            return "DatabaseError";
        case ParsePackagePayloadError: return "ParsePackagePayloadError";
        case SendError:                return "SendError";
        case UnablePackage:            return "UnablePackage";
        case UnexpectedLength:         return "UnexpectedLength";
        default:                                return "UnknownError";
    }
}

#endif
