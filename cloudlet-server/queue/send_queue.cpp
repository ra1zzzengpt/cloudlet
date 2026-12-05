#include <iostream>
#include <cloudlet-server/queue/send_queue.hpp>

SendQueue &SendQueue::operator=(SendQueue &&other) noexcept
{
    if (&other != this)
    {
        queue_ = std::move(other.queue_);
    }
    return *this;
}

SendQueue::SendQueue(SendQueue &&other) noexcept
{
    queue_ = std::move(other.queue_);
}

void SendQueue::add(std::uint32_t connection_id, Send&& new_send)
{
    queue_[connection_id].push_back(std::move(new_send));
}

void SendQueue::remove(std::uint32_t connection_id)
{
    queue_.erase(connection_id);
}

void SendQueue::remove(std::uint32_t connection_id, std::uint32_t index)
{
    std::cout << "remove(" << connection_id << ")" << std::endl;
    if (queue_.size() - 1 < index)
    {
        return;
    }
    queue_.at(connection_id).erase(queue_.at(connection_id).begin() + index);
}

std::vector<Send> &SendQueue::get(std::uint32_t connection_id)
{
    return queue_.at(connection_id);
}
