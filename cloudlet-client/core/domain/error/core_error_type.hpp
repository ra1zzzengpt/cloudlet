//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_CORE_ERROR_TYPE_HPP
#define CLOUDLET_CORE_ERROR_TYPE_HPP

enum CoreErrorType
{
    CantOpenFile,
    FileStreamFailed,
    SocketFailed,
    PtonError,
    TCPConnectionFailed,
    SSLCtxCreateFailed,
    LoadCAFileFailed,
    VerifyCAFileFailed,
    SSLHandshakeFailed,
    JsonParseError,
    CantCreateDirectories,

    SentError,
    RecvError,
    ConnectionClosed,
    ParsePackageError,
};

#endif //CLOUDLET_CORE_ERROR_TYPE_HPP
