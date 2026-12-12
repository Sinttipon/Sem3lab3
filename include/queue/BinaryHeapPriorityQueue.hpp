#pragma once
#include "../core/ArraySequence.hpp"
#include "../core/Pair.hpp"
#include "../core/Sequence.hpp"
#include "../core/exceptions.hpp"
#include <cstddef>
#include <memory>
#include <utility>

template <typename T, typename P>
class BinaryHeapPriorityQueue : public Sequence<Pair<T, P>>
{
private:
    using Entry = Pair<T, P>;
    ArraySequence<Entry> heap;

    void SiftUp(std::size_t index)
    {
        Entry moving = std::move(heap[index]);
        while (index > 0)
        {
            std::size_t parent = (index - 1) / 2;
            if (!(moving.second < heap[parent].second))
                break;
            heap[index] = std::move(heap[parent]);
            index = parent;
        }
        heap[index] = std::move(moving);
    }

    void SiftDown(std::size_t index)
    {
        std::size_t length = heap.GetLength();
        Entry moving = std::move(heap[index]);
        while (true)
        {
            std::size_t child = 2 * index + 1;
            if (child >= length)
                break;
            if (child + 1 < length && heap[child + 1].second < heap[child].second)
                ++child;
            if (!(heap[child].second < moving.second))
                break;
            heap[index] = std::move(heap[child]);
            index = child;
        }
        heap[index] = std::move(moving);
    }

    void RequireNotEmpty(const char *context) const
    {
        if (heap.GetLength() == 0)
            throw EmptyStructureException(context);
    }

    Entry Get(std::size_t index) const override
    {
        if (index >= heap.GetLength())
            throw IndexOutOfRange(index, heap.GetLength(), "BinaryHeapPriorityQueue::Get");
        return heap[index];
    }

    Entry GetFirst() const override
    {
        RequireNotEmpty("BinaryHeapPriorityQueue::GetFirst");
        return heap[0];
    }

    Entry GetLast() const override
    {
        RequireNotEmpty("BinaryHeapPriorityQueue::GetLast");
        return heap[heap.GetLength() - 1];
    }

    std::unique_ptr<Sequence<Entry>> GetSubsequence(std::size_t startIndex, std::size_t endIndex) const override
    {
        return heap.GetSubsequence(startIndex, endIndex);
    }

    void Append(Entry item) override { Enqueue(std::move(item.first), std::move(item.second)); }
    void Prepend(Entry item) override { Enqueue(std::move(item.first), std::move(item.second)); }
    void InsertAt(Entry, std::size_t) override { throw InvalidOperation("BinaryHeapPriorityQueue::InsertAt"); }
    void Remove(Entry) override { throw InvalidOperation("BinaryHeapPriorityQueue::Remove"); }

public:
    BinaryHeapPriorityQueue() = default;

    std::size_t GetLength() const override { return heap.GetLength(); }

    void Enqueue(T item, P priority)
    {
        heap.Append(Entry(std::move(item), std::move(priority)));
        SiftUp(heap.GetLength() - 1);
    }

    Entry DequeueEntry()
    {
        RequireNotEmpty("BinaryHeapPriorityQueue::Dequeue");
        Entry top = std::move(heap[0]);
        std::size_t last = heap.GetLength() - 1;
        if (last != 0)
        {
            heap[0] = std::move(heap[last]);
            heap.PopBack();
            SiftDown(0);
        }
        else
            heap.PopBack();
        return top;
    }

    T Dequeue() { return std::move(DequeueEntry().first); }

    T Peek(std::size_t index) const { return Get(index).first; }
    T PeekFirst() const { return GetFirst().first; }
    T PeekLast() const { return GetLast().first; }
    P PeekFirstPriority() const { return GetFirst().second; }

    void Clear() noexcept { heap.Clear(); }
    void Reserve(std::size_t capacity) { heap.Reserve(capacity); }
};
