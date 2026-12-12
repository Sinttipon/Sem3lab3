#pragma once
#include "../core/DynamicArray.hpp"
#include "../core/HashTable.hpp"
#include "../core/exceptions.hpp"
#include "VertexId.hpp"
#include <cstddef>
#include <memory>
#include <utility>

template <typename W>
class AdjacencyList
{
private:
    static constexpr std::size_t IndexThreshold = 16;
    static constexpr std::size_t DropThreshold = IndexThreshold / 2;

    struct Entry
    {
        std::size_t neighbour = 0;
        W weight = W();
    };

    DynamicArray<Entry> entries;
    std::unique_ptr<HashTable<std::size_t, std::size_t>> index;

    void BuildIndex()
    {
        index = std::make_unique<HashTable<std::size_t, std::size_t>>(entries.GetSize() * 2);
        for (std::size_t i = 0; i < entries.GetSize(); ++i)
            index->Add(entries[i].neighbour, i);
    }

    std::size_t Find(std::size_t neighbour) const
    {
        if (index)
        {
            std::size_t position = NoVertex;
            return index->TryGet(neighbour, position) ? position : NoVertex;
        }
        for (std::size_t i = 0; i < entries.GetSize(); ++i)
            if (entries[i].neighbour == neighbour)
                return i;
        return NoVertex;
    }

public:
    AdjacencyList() = default;

    AdjacencyList(const AdjacencyList &other) : entries(other.entries)
    {
        if (other.index)
            index = std::make_unique<HashTable<std::size_t, std::size_t>>(*other.index);
    }

    AdjacencyList(AdjacencyList &&other) noexcept = default;

    AdjacencyList &operator=(AdjacencyList other) noexcept
    {
        entries.Swap(other.entries);
        index.swap(other.index);
        return *this;
    }

    std::size_t GetCount() const noexcept { return entries.GetSize(); }
    bool IsIndexed() const noexcept { return static_cast<bool>(index); }
    bool Contains(std::size_t neighbour) const { return Find(neighbour) != NoVertex; }

    std::size_t NeighbourAt(std::size_t position) const noexcept { return entries[position].neighbour; }
    const W &WeightAt(std::size_t position) const noexcept { return entries[position].weight; }

    const W &WeightOf(std::size_t neighbour) const
    {
        std::size_t position = Find(neighbour);
        if (position == NoVertex)
            throw KeyNotFoundException("AdjacencyList::WeightOf");
        return entries[position].weight;
    }

    void Add(std::size_t neighbour, const W &weight)
    {
        entries.PushBack(Entry{neighbour, weight});
        if (index)
            index->Add(neighbour, entries.GetSize() - 1);
        else if (entries.GetSize() > IndexThreshold)
            BuildIndex();
    }

    void SetWeight(std::size_t neighbour, const W &weight)
    {
        std::size_t position = Find(neighbour);
        if (position == NoVertex)
            throw KeyNotFoundException("AdjacencyList::SetWeight");
        entries[position].weight = weight;
    }

    void Remove(std::size_t neighbour)
    {
        std::size_t position = Find(neighbour);
        if (position == NoVertex)
            throw KeyNotFoundException("AdjacencyList::Remove");
        std::size_t last = entries.GetSize() - 1;
        if (position != last)
        {
            entries[position] = std::move(entries[last]);
            if (index)
                index->Add(entries[position].neighbour, position);
        }
        entries.PopBack();
        if (index)
        {
            index->Remove(neighbour);
            if (entries.GetSize() < DropThreshold)
                index.reset();
        }
    }

    template <typename Mapping>
    void Renumber(const Mapping &newId)
    {
        for (std::size_t i = 0; i < entries.GetSize(); ++i)
            entries[i].neighbour = newId[entries[i].neighbour];
        if (index)
            BuildIndex();
    }

    void Clear()
    {
        DynamicArray<Entry> empty;
        entries.Swap(empty);
        index.reset();
    }
};
