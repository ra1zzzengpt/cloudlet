#ifndef CLOUDLET_I_IO_NETWORK_GATEWAY_HPP
#define CLOUDLET_I_IO_NETWORK_GATEWAY_HPP

class IIONetworkGateway
{
public:
    IIONetworkGateway() = default;

    virtual ~IIONetworkGateway() = default;

    virtual void start_handle_connection() = 0;

    virtual void wake_up() = 0;
};

#endif //CLOUDLET_I_IO_NETWORK_GATEWAY_HPP
