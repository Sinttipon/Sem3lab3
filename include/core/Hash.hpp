#pragma once
#include "Pair.hpp"
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <string>
#include <type_traits>

inline std::uint64_t MixBits(std::uint64_t x) noexcept
{
    x ^= x >> 30;
    x *= 0xbf58476d1ce4e5b9ULL;
    x ^= x >> 27;
    x *= 0x94d049bb133111ebULL;
    x ^= x >> 31;
    return x;
}

template <typename T>
struct Hash;

template <typename T>
    requires std::is_integral_v<T> || std::is_enum_v<T>
struct Hash<T>
{
    std::uint64_t operator()(T value) const noexcept { return MixBits(static_cast<std::uint64_t>(value)); }
};

template <>
struct Hash<std::string>
{
    std::uint64_t operator()(const std::string &value) const noexcept
    {
        std::uint64_t hash = 1469598103934665603ULL;
        for (unsigned char c : value)
        {
            hash ^= c;
            hash *= 1099511628211ULL;
        }
        return MixBits(hash);
    }
};

template <typename TFirst, typename TSecond>
struct Hash<Pair<TFirst, TSecond>>
{
    std::uint64_t operator()(const Pair<TFirst, TSecond> &value) const noexcept
    {
        std::uint64_t a = Hash<TFirst>{}(value.first);
        std::uint64_t b = Hash<TSecond>{}(value.second);
        return MixBits(a ^ (b + 0x9e3779b97f4a7c15ULL + (a << 6) + (a >> 2)));
    }
};

template <typename THasher, typename TKey>
concept Hasher = requires(const THasher &h, const TKey &key) {
    { h(key) } -> std::convertible_to<std::uint64_t>;
};
