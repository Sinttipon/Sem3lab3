#pragma once
#include "DynamicArray.hpp"
#include "Hash.hpp"
#include "IDictionary.hpp"
#include "exceptions.hpp"
#include <cstddef>
#include <cstdint>
#include <utility>

template <typename TKey, typename TValue, typename THasher = Hash<TKey>>
    requires Hasher<THasher, TKey>
class HashTable : public IDictionary<TKey, TValue>
{
private:
    static constexpr std::size_t NoIndex = static_cast<std::size_t>(-1);
    static constexpr std::size_t MinCapacity = 8;
    static constexpr std::size_t GrowFactor = 2;
    static constexpr std::size_t ShrinkThreshold = 4;
    static constexpr std::size_t LoadNumerator = 3;
    static constexpr std::size_t LoadDenominator = 4;

    DynamicArray<std::size_t> buckets;
    DynamicArray<TKey> keys;
    DynamicArray<TValue> values;
    DynamicArray<std::size_t> next;
    THasher hasher;

    static std::size_t RoundUpToPowerOfTwo(std::size_t value)
    {
        if (value == 0)
            return 0;
        std::size_t result = MinCapacity;
        while (result < value)
            result *= 2;
        return result;
    }

    std::size_t BucketOf(const TKey &key) const noexcept
    {
        return static_cast<std::size_t>(hasher(key)) & (buckets.GetSize() - 1);
    }

    std::size_t Find(const TKey &key) const
    {
        if (buckets.GetSize() == 0)
            return NoIndex;
        for (std::size_t i = buckets[BucketOf(key)]; i != NoIndex; i = next[i])
            if (keys[i] == key)
                return i;
        return NoIndex;
    }

    void Rehash(std::size_t newCapacity)
    {
        DynamicArray<std::size_t> newBuckets(newCapacity, NoIndex);
        buckets.Swap(newBuckets);
        for (std::size_t i = 0; i < keys.GetSize(); ++i)
        {
            std::size_t bucket = BucketOf(keys[i]);
            next[i] = buckets[bucket];
            buckets[bucket] = i;
        }
    }

    void Unlink(std::size_t index)
    {
        std::size_t bucket = BucketOf(keys[index]);
        if (buckets[bucket] == index)
        {
            buckets[bucket] = next[index];
            return;
        }
        std::size_t current = buckets[bucket];
        while (next[current] != index)
            current = next[current];
        next[current] = next[index];
    }

    void Relink(std::size_t from, std::size_t to)
    {
        std::size_t bucket = BucketOf(keys[from]);
        if (buckets[bucket] == from)
            buckets[bucket] = to;
        else
        {
            std::size_t current = buckets[bucket];
            while (next[current] != from)
                current = next[current];
            next[current] = to;
        }
        keys[to] = std::move(keys[from]);
        values[to] = std::move(values[from]);
        next[to] = next[from];
    }

public:
    explicit HashTable(std::size_t initialCapacity = 0, THasher hash = THasher())
        : buckets(RoundUpToPowerOfTwo(initialCapacity), NoIndex), hasher(std::move(hash))
    {
        keys.Reserve(buckets.GetSize());
        values.Reserve(buckets.GetSize());
        next.Reserve(buckets.GetSize());
    }

    std::size_t GetCount() const override { return keys.GetSize(); }
    std::size_t GetCapacity() const override { return buckets.GetSize(); }

    bool ContainsKey(const TKey &key) const override { return Find(key) != NoIndex; }

    TValue Get(const TKey &key) const override
    {
        std::size_t index = Find(key);
        if (index == NoIndex)
            throw KeyNotFoundException("HashTable::Get");
        return values[index];
    }

    bool TryGet(const TKey &key, TValue &value) const override
    {
        std::size_t index = Find(key);
        if (index == NoIndex)
            return false;
        value = values[index];
        return true;
    }

    void Add(const TKey &key, const TValue &value) override
    {
        std::size_t index = Find(key);
        if (index != NoIndex)
        {
            values[index] = value;
            return;
        }
        if (buckets.GetSize() == 0)
            Rehash(MinCapacity);
        else if ((keys.GetSize() + 1) * LoadDenominator > buckets.GetSize() * LoadNumerator)
            Rehash(buckets.GetSize() * GrowFactor);
        std::size_t bucket = BucketOf(key);
        keys.PushBack(key);
        values.PushBack(value);
        next.PushBack(buckets[bucket]);
        buckets[bucket] = keys.GetSize() - 1;
    }

    void Remove(const TKey &key) override
    {
        std::size_t index = Find(key);
        if (index == NoIndex)
            throw KeyNotFoundException("HashTable::Remove");
        Unlink(index);
        std::size_t last = keys.GetSize() - 1;
        if (index != last)
            Relink(last, index);
        keys.PopBack();
        values.PopBack();
        next.PopBack();
        std::size_t capacity = buckets.GetSize();
        if (capacity > MinCapacity && keys.GetSize() <= capacity / ShrinkThreshold)
            Rehash(capacity / GrowFactor);
    }

    void Clear() override
    {
        DynamicArray<std::size_t> emptyBuckets;
        DynamicArray<TKey> emptyKeys;
        DynamicArray<TValue> emptyValues;
        DynamicArray<std::size_t> emptyNext;
        buckets.Swap(emptyBuckets);
        keys.Swap(emptyKeys);
        values.Swap(emptyValues);
        next.Swap(emptyNext);
    }

    const TKey &KeyAt(std::size_t position) const { return keys[position]; }
    const TValue &ValueAt(std::size_t position) const { return values[position]; }
};
