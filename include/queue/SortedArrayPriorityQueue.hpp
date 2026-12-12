#pragma once
#include "../core/ArraySequence.hpp"
#include "../core/Pair.hpp"
#include "../core/Sequence.hpp"
#include "../core/exceptions.hpp"
#include <cstddef>
#include <memory>
#include <utility>

template <typename T, typename P>
class SortedArrayPriorityQueue : public Sequence<Pair<T, P>>
{
private:
    using Entry = Pair<T, P>;
    ArraySequence<Entry> data;

    std::size_t InsertPosition(const P &priority) const
    {
        std::size_t low = 0;
        std::size_t high = data.GetLength();
        while (low < high)
        {
            std::size_t middle = low + (high - low) / 2;
            if (priority < data[middle].second)
                low = middle + 1;
            else
                high = middle;
        }
        return low;
    }

    std::size_t Physical(std::size_t rank) const noexcept { return data.GetLength() - 1 - rank; }

    void RequireNotEmpty(const char *context) const
    {
        if (data.GetLength() == 0)
            throw EmptyStructureException(context);
    }

    Entry Get(std::size_t index) const override
    {
        if (index >= data.GetLength())
            throw IndexOutOfRange(index, data.GetLength(), "SortedArrayPriorityQueue::Get");
        return data[Physical(index)];
    }

    Entry GetFirst() const override
    {
        RequireNotEmpty("SortedArrayPriorityQueue::GetFirst");
        return data[data.GetLength() - 1];
    }

    Entry GetLast() const override
    {
        RequireNotEmpty("SortedArrayPriorityQueue::GetLast");
        return data[0];
    }

    std::unique_ptr<Sequence<Entry>> GetSubsequence(std::size_t startIndex, std::size_t endIndex) const override
    {
        std::size_t length = data.GetLength();
        if (startIndex > endIndex || endIndex >= length)
            throw IndexOutOfRange(endIndex, length, "SortedArrayPriorityQueue::GetSubsequence");
        auto result = std::make_unique<ArraySequence<Entry>>();
        result->Reserve(endIndex - startIndex + 1);
        for (std::size_t rank = startIndex; rank <= endIndex; ++rank)
            result->Append(data[Physical(rank)]);
        return result;
    }

    void Append(Entry item) override { Enqueue(std::move(item.first), std::move(item.second)); }
    void Prepend(Entry item) override { Enqueue(std::move(item.first), std::move(item.second)); }
    void InsertAt(Entry, std::size_t) override { throw InvalidOperation("SortedArrayPriorityQueue::InsertAt"); }
    void Remove(Entry) override { throw InvalidOperation("SortedArrayPriorityQueue::Remove"); }

public:
    SortedArrayPriorityQueue() = default;

    std::size_t GetLength() const override { return data.GetLength(); }

    void Enqueue(T item, P priority)
    {
        std::size_t position = InsertPosition(priority);
        data.InsertAt(Entry(std::move(item), std::move(priority)), position);
    }

    Entry DequeueEntry()
    {
        RequireNotEmpty("SortedArrayPriorityQueue::Dequeue");
        Entry top = std::move(data[data.GetLength() - 1]);
        data.PopBack();
        return top;
    }

    T Dequeue() { return std::move(DequeueEntry().first); }

    T Peek(std::size_t index) const { return Get(index).first; }
    T PeekFirst() const { return GetFirst().first; }
    T PeekLast() const { return GetLast().first; }
    P PeekFirstPriority() const { return GetFirst().second; }

    void Clear() noexcept { data.Clear(); }
    void Reserve(std::size_t capacity) { data.Reserve(capacity); }
};
