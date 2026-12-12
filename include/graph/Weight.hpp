#pragma once
#include <chrono>
#include <concepts>
#include <limits>
#include <type_traits>

template <typename T>
struct WeightTraits;

template <typename T>
    requires std::is_arithmetic_v<T>
struct WeightTraits<T>
{
    static constexpr T Zero() noexcept { return T(0); }
    static constexpr T Infinity() noexcept
    {
        if constexpr (std::numeric_limits<T>::has_infinity)
            return std::numeric_limits<T>::infinity();
        else
            return std::numeric_limits<T>::max();
    }
};

template <typename TRep, typename TPeriod>
struct WeightTraits<std::chrono::duration<TRep, TPeriod>>
{
    using Duration = std::chrono::duration<TRep, TPeriod>;
    static constexpr Duration Zero() noexcept { return Duration::zero(); }
    static constexpr Duration Infinity() noexcept { return Duration::max(); }
};

template <typename T>
concept Weight = std::regular<T> && std::totally_ordered<T> && requires(T a, T b) {
    { a + b } -> std::convertible_to<T>;
    { WeightTraits<T>::Zero() } -> std::convertible_to<T>;
    { WeightTraits<T>::Infinity() } -> std::convertible_to<T>;
};

template <Weight T>
constexpr T SaturatingAdd(T a, T b) noexcept
{
    constexpr T infinity = WeightTraits<T>::Infinity();
    if (a == infinity || b == infinity)
        return infinity;
    if constexpr (std::is_floating_point_v<T>)
        return a + b;
    else
    {
        if (b > infinity - a)
            return infinity;
        return a + b;
    }
}
