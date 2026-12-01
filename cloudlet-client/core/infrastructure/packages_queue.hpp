#ifndef CLOUDLET_REQUEST_QUEUE_HPP
#define CLOUDLET_REQUEST_QUEUE_HPP

#include "cloudlet-client/core/gateways/i_packages_queue_gateway.hpp"
#include <optional>

class PackagesQueue final : public IPackagesQueueGateway
{
public:
    PackagesQueue() = default;
    void set_wake_up_callback(std::function<void()> callback);
    ~PackagesQueue() override = default;

    PackagesQueue(PackagesQueue&) = delete;
    PackagesQueue& operator=(PackagesQueue&) = delete;

    PackagesQueue(PackagesQueue&& other) noexcept;
    PackagesQueue& operator=(PackagesQueue&& other) noexcept;

    void add_request_queue(Send data) override;
    // todo add runtime progressbar callback
    void add_response_queue(std::uint32_t request_id, std::function<void(Package &package)>& request_callback) override;

    void remove_request_queue(std::uint32_t request_id) override;
    void remove_response_queue(std::uint32_t request_id) override;

    std::optional<std::function<void(Package&)>> get_response_callback(std::uint32_t request_id) override;
    std::vector<Send>& get_requests() override;

    std::uint32_t get_next_request_id() override;
private:
    // todo CHECK IF SEND HAS ERROR PACKAGE MUST DELETE
    std::unordered_map<std::uint32_t,std::function<void(Package&)>> response_queue_;
    std::vector<Send> request_queue_;
    std::uint32_t request_id_ = 0;
    std::function<void()> wake_up_callback_;
};

#endif //CLOUDLET_REQUEST_QUEUE_HPP
