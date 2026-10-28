#include "request_queue.hpp"

#include <iostream>
#include <ostream>

RequestQueue::RequestQueue(RequestQueue&& other) noexcept
{
    request_queue_ = std::move(other.request_queue_);
    response_queue_ = std::move(other.response_queue_);
}

RequestQueue& RequestQueue::operator=(RequestQueue&& other) noexcept
{
    if (this != &other)
    {
        request_queue_ = std::move(other.request_queue_);
        response_queue_ = std::move(other.response_queue_);
    }
    return *this;
}

void RequestQueue::add_request_queue(std::uint32_t request_id, std::vector<std::byte> data)
{
    request_queue_.emplace(request_id, data);
}

void RequestQueue::remove_request_queue(std::uint32_t request_id)
{
    if (request_queue_.contains(request_id))
    {
        request_queue_.erase(request_id);
    }
}

std::uint32_t RequestQueue::get_next_request_id()
{
    return ++request_id_;
}

void RequestQueue::add_response_queue(std::uint32_t request_id, std::function<void(Package &package)> &request_callback)
{
    response_queue_.emplace(request_id, request_callback);
}

void RequestQueue::remove_response_queue(std::uint32_t request_id)
{
    if (response_queue_.contains(request_id))
    {
        response_queue_.erase(request_id);
    }
}

std::optional<std::vector<std::byte> > RequestQueue::get_request_data(std::uint32_t request_id)
{
    if (request_queue_.contains(request_id))
    {
        return request_queue_.at(request_id);
    }
    return std::nullopt;
}

std::optional<std::function<void(Package&)>> RequestQueue::get_response_callback(std::uint32_t request_id)
{
    if (response_queue_.contains(request_id))
    {
        return response_queue_.at(request_id);
    }
    return std::nullopt;
}

std::unordered_map<std::uint32_t, std::vector<std::byte> > &RequestQueue::get_requests()
{
    return request_queue_;
}
