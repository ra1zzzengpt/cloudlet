#include "send_queue.hpp"

void SendQueue::add(std::uint32_t connection_id, Send&& new_send)
{
    queue_.at(connection_id).push_back(std::move(new_send));
}

void SendQueue::remove(std::uint32_t connection_id)
{
    queue_.erase(connection_id);
}

void SendQueue::remove(std::uint32_t connection_id, std::uint32_t index)
{
    // todo add check on length
    queue_.at(connection_id).erase(queue_.at(connection_id).begin() + index);
}

std::vector<Send> &SendQueue::get(std::uint32_t connection_id)
{
    return queue_.at(connection_id);
}
