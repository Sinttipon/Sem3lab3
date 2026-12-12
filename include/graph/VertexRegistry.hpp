#pragma once
#include "../core/ArraySequence.hpp"
#include "../core/HashTable.hpp"
#include "../core/exceptions.hpp"
#include <cstddef>

template <typename TKey, typename THasher = Hash<TKey>>
class VertexRegistry
{
private:
    HashTable<TKey, std::size_t, THasher> indexByKey;
    ArraySequence<TKey> keyByIndex;

public:
    std::size_t GetOrAdd(const TKey &key)
    {
        std::size_t index = 0;
        if (indexByKey.TryGet(key, index))
            return index;
        index = keyByIndex.GetLength();
        indexByKey.Add(key, index);
        keyByIndex.Append(key);
        return index;
    }

    bool Contains(const TKey &key) const { return indexByKey.ContainsKey(key); }

    std::size_t IndexOf(const TKey &key) const { return indexByKey.Get(key); }

    const TKey &KeyOf(std::size_t index) const
    {
        if (index >= keyByIndex.GetLength())
            throw IndexOutOfRange(index, keyByIndex.GetLength(), "VertexRegistry::KeyOf");
        return keyByIndex[index];
    }

    std::size_t GetCount() const noexcept { return keyByIndex.GetLength(); }
};
