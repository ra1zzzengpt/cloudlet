#ifndef CLOUDLET_I_REQUESTS_QUEUE_GATEWAY_HPP
#define CLOUDLET_I_REQUESTS_QUEUE_GATEWAY_HPP
#include <functional>

#include "cloudlet-protocol/package/package.hpp"
#include <optional>

#include "cloudlet-client/core/network/domain/send.hpp"


class IRequestsQueueGateway
{
public:

    virtual ~IRequestsQueueGateway() = default;

    virtual void add_request_queue(std::uint32_t request_id, Send data) = 0;
    virtual void add_response_queue(std::uint32_t request_id, std::function<void(Package &package)>& request_callback) = 0;

    virtual void remove_request_queue(std::uint32_t request_id) = 0;
    virtual void remove_response_queue(std::uint32_t request_id) = 0;

    virtual std::optional<std::function<void(Package&)>> get_response_callback(std::uint32_t request_id) = 0;
    virtual std::optional<std::vector<Send>> get_request_data(std::uint32_t request_id) = 0;

    virtual std::uint32_t get_next_request_id() = 0;

    virtual std::unordered_map<std::uint32_t, std::vector<Send>>& get_requests() = 0;
};

#endif //CLOUDLET_I_REQUESTS_QUEUE_GATEWAY_HPP
