#pragma once
#include <cstddef>
#include <memory>

template <class T>
class Sequence
{
public:
    virtual ~Sequence() = default;

    virtual T GetFirst() const = 0;
    virtual T GetLast() const = 0;
    virtual T Get(std::size_t index) const = 0;
    virtual std::unique_ptr<Sequence<T>> GetSubsequence(std::size_t startIndex, std::size_t endIndex) const = 0;
    virtual std::size_t GetLength() const = 0;
    bool IsEmpty() const { return GetLength() == 0; }

    virtual void Append(T item) = 0;
    virtual void Prepend(T item) = 0;
    virtual void InsertAt(T item, std::size_t index) = 0;
    virtual void Remove(T item) = 0;

    T operator[](std::size_t index) const { return Get(index); }
};
