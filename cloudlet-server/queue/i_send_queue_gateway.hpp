//
// Created by arch on 11/27/26.
//

#ifndef CLOUDLET_I_SEND_QUEUE_GATEWAY_HPP
#define CLOUDLET_I_SEND_QUEUE_GATEWAY_HPP
#include <cloudlet-server/queue/domain/send.hpp>

class ISendQueueGateway
{
public:
    ISendQueueGateway() = default;

    virtual ~ISendQueueGateway() = default;

    virtual void add(std::uint32_t connection_id, Send&& new_send) = 0;

    virtual void remove(std::uint32_t connection_id) = 0;

    virtual void remove(std::uint32_t connection_id, std::uint32_t index) = 0;

    virtual std::vector<Send>& get(std::uint32_t connection_id) = 0;
};

#endif //CLOUDLET_I_SEND_QUEUE_GATEWAY_HPP
