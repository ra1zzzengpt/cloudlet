#include <cloudlet-client/core/infrastructure/packages_queue.hpp>

#include <iostream>
#include <ostream>

void PackagesQueue::set_wake_up_callback(std::function<void()> callback)
{
    wake_up_callback_ = std::move(callback);
}

PackagesQueue::PackagesQueue(PackagesQueue&& other) noexcept
{
    request_queue_ = std::move(other.request_queue_);
    response_queue_ = std::move(other.response_queue_);
}

PackagesQueue& PackagesQueue::operator=(PackagesQueue&& other) noexcept
{
    if (this != &other)
    {
        request_queue_ = std::move(other.request_queue_);
        response_queue_ = std::move(other.response_queue_);
    }
    return *this;
}

void PackagesQueue::add_request_queue(Send data)
{
    request_queue_.push_back(std::move(data));
    if (wake_up_callback_)
    {
        wake_up_callback_();
    }
}

void PackagesQueue::remove_request_queue(std::uint32_t request_id)
{
    for (auto& send : request_queue_)
    {
        if (send.id == request_id)
        {
            request_queue_.erase(std::ranges::find(request_queue_.begin(),request_queue_.end(),send));
        }
    }
}

std::uint32_t PackagesQueue::get_next_request_id()
{
    return ++request_id_;
}

void PackagesQueue::add_response_queue(std::uint32_t request_id, std::function<void(Package)> &request_callback)
{
    response_queue_.emplace(request_id, request_callback);
}

void PackagesQueue::remove_response_queue(std::uint32_t request_id)
{
    if (response_queue_.contains(request_id))
    {
        response_queue_.erase(request_id);
    }
}

std::optional<std::function<void(Package)>> PackagesQueue::get_response_callback(std::uint32_t request_id)
{
    if (response_queue_.contains(request_id))
    {
        return response_queue_.at(request_id);
    }
    return std::nullopt;
}

std::vector<Send>& PackagesQueue::get_requests()
{
    return request_queue_;
}
