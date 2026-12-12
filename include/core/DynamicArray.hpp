#pragma once
#include "exceptions.hpp"
#include <cstddef>
#include <initializer_list>
#include <utility>

template <typename T>
class DynamicArray
{
private:
    T *data;
    std::size_t size;
    std::size_t capacity;

    void Reallocate(std::size_t newCapacity)
    {
        T *newData = newCapacity == 0 ? nullptr : new T[newCapacity];
        std::size_t count = size < newCapacity ? size : newCapacity;
        try
        {
            for (std::size_t i = 0; i < count; ++i)
                newData[i] = std::move(data[i]);
        }
        catch (...)
        {
            delete[] newData;
            throw;
        }
        delete[] data;
        data = newData;
        capacity = newCapacity;
        if (size > newCapacity)
            size = newCapacity;
    }

    void Grow(std::size_t required)
    {
        if (required == 0)
            throw InvalidOperation("DynamicArray::Grow: переполнение размера");
        if (required <= capacity)
            return;
        std::size_t next = capacity == 0 ? 4 : capacity * 2;
        Reallocate(next < required ? required : next);
    }

public:
    using iterator = T *;
    using const_iterator = const T *;

    DynamicArray() : data(nullptr), size(0), capacity(0) {}

    explicit DynamicArray(std::size_t count) : data(count == 0 ? nullptr : new T[count]()), size(count), capacity(count) {}

    DynamicArray(std::size_t count, const T &value) : DynamicArray(count)
    {
        for (std::size_t i = 0; i < count; ++i)
            data[i] = value;
    }

    DynamicArray(const T *items, std::size_t count) : DynamicArray(count)
    {
        if (items == nullptr && count != 0)
            throw InvalidArgument("DynamicArray::DynamicArray: нулевой указатель");
        for (std::size_t i = 0; i < count; ++i)
            data[i] = items[i];
    }

    DynamicArray(std::initializer_list<T> list) : DynamicArray(list.size())
    {
        std::size_t i = 0;
        for (const T &value : list)
            data[i++] = value;
    }

    DynamicArray(const DynamicArray &other) : DynamicArray(other.data, other.size) {}

    DynamicArray(DynamicArray &&other) noexcept : data(other.data), size(other.size), capacity(other.capacity)
    {
        other.data = nullptr;
        other.size = 0;
        other.capacity = 0;
    }

    DynamicArray &operator=(DynamicArray other) noexcept
    {
        Swap(other);
        return *this;
    }

    ~DynamicArray() { delete[] data; }

    void Swap(DynamicArray &other) noexcept
    {
        std::swap(data, other.data);
        std::swap(size, other.size);
        std::swap(capacity, other.capacity);
    }

    std::size_t GetSize() const noexcept { return size; }
    std::size_t GetCapacity() const noexcept { return capacity; }

    T Get(std::size_t index) const
    {
        if (index >= size)
            throw IndexOutOfRange(index, size, "DynamicArray::Get");
        return data[index];
    }

    void Set(std::size_t index, T value)
    {
        if (index >= size)
            throw IndexOutOfRange(index, size, "DynamicArray::Set");
        data[index] = std::move(value);
    }

    T &operator[](std::size_t index) noexcept { return data[index]; }
    const T &operator[](std::size_t index) const noexcept { return data[index]; }

    void Reserve(std::size_t newCapacity)
    {
        if (newCapacity > capacity)
            Reallocate(newCapacity);
    }

    void Resize(std::size_t newSize)
    {
        Grow(newSize);
        for (std::size_t i = size; i < newSize; ++i)
            data[i] = T();
        size = newSize;
    }

    void PushBack(T value)
    {
        Grow(size + 1);
        data[size++] = std::move(value);
    }

    void PopBack()
    {
        if (size == 0)
            throw EmptyStructureException("DynamicArray::PopBack");
        --size;
    }

    void InsertAt(std::size_t index, T value)
    {
        if (index > size)
            throw IndexOutOfRange(index, size + 1, "DynamicArray::InsertAt");
        Grow(size + 1);
        for (std::size_t i = size; i > index; --i)
            data[i] = std::move(data[i - 1]);
        data[index] = std::move(value);
        ++size;
    }

    void RemoveAt(std::size_t index)
    {
        if (index >= size)
            throw IndexOutOfRange(index, size, "DynamicArray::RemoveAt");
        for (std::size_t i = index; i + 1 < size; ++i)
            data[i] = std::move(data[i + 1]);
        --size;
    }

    void Clear() noexcept { size = 0; }

    iterator begin() noexcept { return data; }
    iterator end() noexcept { return data + size; }
    const_iterator begin() const noexcept { return data; }
    const_iterator end() const noexcept { return data + size; }
};
