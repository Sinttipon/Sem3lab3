#pragma once
#include <cstddef>

template <typename TKey, typename TValue>
class IDictionary
{
public:
    virtual ~IDictionary() = default;

    virtual std::size_t GetCount() const = 0;
    virtual std::size_t GetCapacity() const = 0;

    virtual TValue Get(const TKey &key) const = 0;
    virtual bool TryGet(const TKey &key, TValue &value) const = 0;
    virtual bool ContainsKey(const TKey &key) const = 0;

    virtual void Add(const TKey &key, const TValue &value) = 0;
    virtual void Remove(const TKey &key) = 0;
    virtual void Clear() = 0;
};
