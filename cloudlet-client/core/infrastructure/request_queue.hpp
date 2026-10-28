#ifndef CLOUDLET_REQUEST_QUEUE_HPP
#define CLOUDLET_REQUEST_QUEUE_HPP

#include "cloudlet-client/core/gateways/i_requests_queue_gateway.hpp"
#include <optional>

class RequestQueue final : public IRequestsQueueGateway
{
public:
    RequestQueue() = default;
    ~RequestQueue() override = default;

    RequestQueue(RequestQueue&) = delete;
    RequestQueue& operator=(RequestQueue&) = delete;

    RequestQueue(RequestQueue&& other) noexcept;
    RequestQueue& operator=(RequestQueue&& other) noexcept;

    void add_request_queue(std::uint32_t request_id, std::vector<std::byte> data) override;
    void add_response_queue(std::uint32_t request_id, std::function<void(Package &package)>& request_callback) override;

    void remove_request_queue(std::uint32_t request_id) override;
    void remove_response_queue(std::uint32_t request_id) override;

    std::optional<std::function<void(Package&)>> get_response_callback(std::uint32_t request_id) override;
    std::optional<std::vector<std::byte>> get_request_data(std::uint32_t request_id) override;

    std::uint32_t get_next_request_id() override;

    std::unordered_map<std::uint32_t, std::vector<std::byte>>& get_requests() override;

private:
    // todo CHECK IF SEND HAS ERROR PACKAGE MUST DELETE
    std::unordered_map<std::uint32_t,std::function<void(Package&)>> response_queue_;
    std::unordered_map<std::uint32_t,std::vector<std::byte>> request_queue_;
    std::uint32_t request_id_ = 0;
};

#endif //CLOUDLET_REQUEST_QUEUE_HPP
