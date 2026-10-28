//
// Created by arch on 10/29/26.
//

#ifndef CLOUDLET_I_RECV_GATEWAY_HPP
#define CLOUDLET_I_RECV_GATEWAY_HPP

class IRecvGateway
{
public:
    IRecvGateway() = default;

    virtual ~IRecvGateway() = default;

    virtual void run() = 0;
};

#endif //CLOUDLET_I_RECV_GATEWAY_HPP
