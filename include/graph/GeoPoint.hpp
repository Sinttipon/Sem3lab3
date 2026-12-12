#pragma once
#include <cmath>
#include <numbers>

struct GeoPoint
{
    double latitude = 0.0;
    double longitude = 0.0;

    friend bool operator==(const GeoPoint &, const GeoPoint &) = default;
};

inline constexpr double EarthRadiusMeters = 6371008.8;

inline double DegreesToRadians(double degrees) noexcept { return degrees * std::numbers::pi / 180.0; }

inline double HaversineMeters(const GeoPoint &a, const GeoPoint &b) noexcept
{
    double phi1 = DegreesToRadians(a.latitude);
    double phi2 = DegreesToRadians(b.latitude);
    double dPhi = phi2 - phi1;
    double dLambda = DegreesToRadians(b.longitude - a.longitude);
    double s = std::sin(dPhi / 2.0);
    double t = std::sin(dLambda / 2.0);
    double h = s * s + std::cos(phi1) * std::cos(phi2) * t * t;
    if (h > 1.0)
        h = 1.0;
    return 2.0 * EarthRadiusMeters * std::asin(std::sqrt(h));
}
