#pragma once
#include "DynamicArray.hpp"
#include "Sequence.hpp"
#include "exceptions.hpp"
#include <concepts>
#include <initializer_list>
#include <memory>
#include <utility>

template <typename T>
class ArraySequence : public Sequence<T>
{
private:
    DynamicArray<T> data;

public:
    using iterator = typename DynamicArray<T>::iterator;
    using const_iterator = typename DynamicArray<T>::const_iterator;

    ArraySequence() = default;
    explicit ArraySequence(std::size_t count) : data(count) {}
    ArraySequence(std::size_t count, const T &value) : data(count, value) {}
    ArraySequence(const T *items, std::size_t count) : data(items, count) {}
    ArraySequence(std::initializer_list<T> list) : data(list) {}

    T GetFirst() const override
    {
        if (data.GetSize() == 0)
            throw EmptyStructureException("ArraySequence::GetFirst");
        return data[0];
    }

    T GetLast() const override
    {
        if (data.GetSize() == 0)
            throw EmptyStructureException("ArraySequence::GetLast");
        return data[data.GetSize() - 1];
    }

    T Get(std::size_t index) const override { return data.Get(index); }

    std::size_t GetLength() const override { return data.GetSize(); }

    std::unique_ptr<Sequence<T>> GetSubsequence(std::size_t startIndex, std::size_t endIndex) const override
    {
        std::size_t length = data.GetSize();
        if (startIndex > endIndex || endIndex >= length)
            throw IndexOutOfRange(endIndex, length, "ArraySequence::GetSubsequence");
        auto result = std::make_unique<ArraySequence<T>>();
        result->Reserve(endIndex - startIndex + 1);
        for (std::size_t i = startIndex; i <= endIndex; ++i)
            result->Append(data[i]);
        return result;
    }

    void Append(T item) override { data.PushBack(std::move(item)); }
    void Prepend(T item) override { data.InsertAt(0, std::move(item)); }
    void InsertAt(T item, std::size_t index) override { data.InsertAt(index, std::move(item)); }

    void Remove(T item) override
    {
        if constexpr (std::equality_comparable<T>)
        {
            for (std::size_t i = 0; i < data.GetSize(); ++i)
                if (data[i] == item)
                {
                    data.RemoveAt(i);
                    return;
                }
            throw InvalidArgument("ArraySequence::Remove: элемент не найден");
        }
        else
        {
            throw InvalidOperation("ArraySequence::Remove");
        }
    }

    void Set(std::size_t index, T value) { data.Set(index, std::move(value)); }
    void RemoveAt(std::size_t index) { data.RemoveAt(index); }
    void PopBack() { data.PopBack(); }
    void Reserve(std::size_t capacity) { data.Reserve(capacity); }
    void Resize(std::size_t size) { data.Resize(size); }
    void Clear() noexcept { data.Clear(); }
    std::size_t GetCapacity() const noexcept { return data.GetCapacity(); }

    T &operator[](std::size_t index) noexcept { return data[index]; }
    const T &operator[](std::size_t index) const noexcept { return data[index]; }

    iterator begin() noexcept { return data.begin(); }
    iterator end() noexcept { return data.end(); }
    const_iterator begin() const noexcept { return data.begin(); }
    const_iterator end() const noexcept { return data.end(); }
};
