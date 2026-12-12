#pragma once
#include <cstddef>
#include <exception>
#include <sstream>
#include <string>

class IException : public std::exception
{
public:
    virtual ~IException() = default;
    const char *what() const noexcept override = 0;
};

class DataStructureException : public IException
{
    std::string message;

public:
    explicit DataStructureException(const std::string &msg) : message(msg) {}
    const char *what() const noexcept override { return message.c_str(); }
};

class IndexOutOfRange : public DataStructureException
{
    std::size_t m_index;
    std::size_t m_size;

public:
    IndexOutOfRange(std::size_t index, std::size_t size, const std::string &context)
        : DataStructureException(buildMessage(index, size, context)), m_index(index), m_size(size) {}

    std::size_t getIndex() const noexcept { return m_index; }
    std::size_t getSize() const noexcept { return m_size; }

private:
    static std::string buildMessage(std::size_t index, std::size_t size, const std::string &context)
    {
        std::ostringstream oss;
        oss << "Ошибка в " << context << " : индекс " << index << " вне доступного диапазона значений [0, "
            << (size == 0 ? 0 : size - 1) << " ] ";
        return oss.str();
    }
};

class EmptyStructureException : public DataStructureException
{
public:
    explicit EmptyStructureException(const std::string &context)
        : DataStructureException(" Ошибка в " + context + " : пустая последовательность ") {}
};

class InvalidArgument : public DataStructureException
{
public:
    explicit InvalidArgument(const std::string &msg) : DataStructureException(msg) {}
};

class KeyNotFoundException : public DataStructureException
{
public:
    explicit KeyNotFoundException(const std::string &context)
        : DataStructureException(" Ошибка в " + context + " : ключ не найден ") {}
};

class InvalidOperation : public DataStructureException
{
public:
    explicit InvalidOperation(const std::string &context)
        : DataStructureException(" Ошибка в " + context + " : invalid operation ") {}
};
