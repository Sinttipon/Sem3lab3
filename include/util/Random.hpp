#pragma once
#include <cstdint>

class Random
{
private:
    std::uint64_t state;

public:
    explicit Random(std::uint64_t seed) : state(seed == 0 ? 0x9e3779b97f4a7c15ULL : seed) {}

    std::uint64_t Next() noexcept
    {
        state ^= state >> 12;
        state ^= state << 25;
        state ^= state >> 27;
        return state * 0x2545f4914f6cdd1dULL;
    }

    double NextDouble() noexcept { return static_cast<double>(Next() >> 11) * (1.0 / 9007199254740992.0); }

    double Uniform(double low, double high) noexcept { return low + (high - low) * NextDouble(); }

    std::uint64_t Below(std::uint64_t bound) noexcept { return bound == 0 ? 0 : Next() % bound; }
};
