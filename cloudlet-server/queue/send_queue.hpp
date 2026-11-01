#ifndef CLOUDLET_SEND_QUEUE_HPP
#define CLOUDLET_SEND_QUEUE_HPP
#include <cstdint>
#include <unordered_map>

#include "domain/send.hpp"

class SendQueue final
{
public:
    SendQueue() = default;

    SendQueue(SendQueue&) = delete;
    SendQueue& operator=(SendQueue&) = delete;

    SendQueue(SendQueue&& other);
    SendQueue& operator=(SendQueue&& other);

    void add(std::uint32_t connection_id, Send&& new_send);

    void remove(std::uint32_t connection_id);

    void remove(std::uint32_t connection_id, std::uint32_t index);

    std::vector<Send>& get(std::uint32_t connection_id);

private:
    // [CONNECTION ID]/[VECTOR<TO_SEND>]
    std::unordered_map<std::uint32_t,std::vector<Send>> queue_;
};

#endif //CLOUDLET_SEND_QUEUE_HPP
