#ifndef CLOUDLET_SERVER_ERROR_TYPE_HPP
#define CLOUDLET_SERVER_ERROR_TYPE_HPP

enum ErrType
{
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
    EpollWait,
    TcpAccept,
    EPOLL_BLOCK,
};

inline std::string ErrType_to_string(const ErrType& type)
{
    switch (type)
    {
        case SetSocketOptions: return "SetSocketOptions";
        case NetworkToPresentation: return "NetworkToPresentation";
        case Bind: return "Bind";
            case Listen: return "Listen";
            case SslCtxNew: return "SslCtxNew";
        default: return "UnknownError";
    }
}

#endif
