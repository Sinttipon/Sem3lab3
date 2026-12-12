#pragma once
#include "../core/Pair.hpp"
#include <concepts>
#include <cstddef>

template <typename Q, typename T, typename P>
concept MinPriorityQueue = requires(Q queue, const Q constQueue, T item, P priority) {
    queue.Enqueue(item, priority);
    { queue.Dequeue() } -> std::convertible_to<T>;
    { queue.DequeueEntry() } -> std::convertible_to<Pair<T, P>>;
    { constQueue.PeekFirst() } -> std::convertible_to<T>;
    { constQueue.GetLength() } -> std::convertible_to<std::size_t>;
    { constQueue.IsEmpty() } -> std::convertible_to<bool>;
    queue.Clear();
};
