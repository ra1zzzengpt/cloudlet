#ifndef CLOUDLET_SEND_QUEUE_HPP
#define CLOUDLET_SEND_QUEUE_HPP
#include <cstdint>
#include <unordered_map>

#include <cloudlet-server/queue/i_send_queue_gateway.hpp>
#include <cloudlet-server/queue/domain/send.hpp>

class SendQueue final : public ISendQueueGateway
{
public:
    SendQueue() = default;

    SendQueue(SendQueue&) = delete;
    SendQueue& operator=(SendQueue&) = delete;

    SendQueue(SendQueue&& other) noexcept;
    SendQueue& operator=(SendQueue&& other) noexcept;

    void add(std::uint32_t connection_id, Send&& new_send) override;

    void remove(std::uint32_t connection_id) override;

    void remove(std::uint32_t connection_id, std::uint32_t index) override;

    std::vector<Send>& get(std::uint32_t connection_id) override;

private:
    // [CONNECTION ID]/[VECTOR<TO_SEND>]
    std::unordered_map<std::uint32_t,std::vector<Send>> queue_;
};

#endif //CLOUDLET_SEND_QUEUE_HPP
