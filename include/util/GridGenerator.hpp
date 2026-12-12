#pragma once
#include "../core/exceptions.hpp"
#include "../graph/GeoPoint.hpp"
#include "../core/ArraySequence.hpp"
#include "../graph/DirectedGraph.hpp"
#include "Random.hpp"
#include <cmath>
#include <cstddef>
#include <cstdint>

struct GridOptions
{
    std::size_t rows = 10;
    std::size_t columns = 10;
    double spacingMeters = 200.0;
    double minSpeedKmh = 20.0;
    double maxSpeedKmh = 60.0;
    double oneWayShare = 0.0;
    double signalShare = 0.0;
    double signalPenaltySeconds = 25.0;
    GeoPoint origin{55.7558, 37.6173};
    std::uint64_t seed = 1;
};

inline std::size_t GridVertex(const GridOptions &options, std::size_t row, std::size_t column) noexcept
{
    return row * options.columns + column;
}

struct GridMap
{
    DirectedGraph<double> graph;
    ArraySequence<GeoPoint> positions;
};

inline GridMap GenerateGrid(const GridOptions &options)
{
    if (options.rows == 0 || options.columns == 0)
        throw InvalidArgument("GenerateGrid: размер сетки должен быть положительным");
    if (!(options.minSpeedKmh > 0.0) || options.maxSpeedKmh < options.minSpeedKmh)
        throw InvalidArgument("GenerateGrid: некорректный диапазон скоростей");
    Random random(options.seed);
    GridMap map;
    map.positions.Reserve(options.rows * options.columns);
    map.graph.ReserveVertices(options.rows * options.columns);
    double metersPerDegreeLatitude = DegreesToRadians(1.0) * EarthRadiusMeters;
    double metersPerDegreeLongitude = metersPerDegreeLatitude * std::cos(DegreesToRadians(options.origin.latitude));
    for (std::size_t r = 0; r < options.rows; ++r)
        for (std::size_t c = 0; c < options.columns; ++c)
        {
            map.graph.AddVertex();
            map.positions.Append(GeoPoint{options.origin.latitude + r * options.spacingMeters / metersPerDegreeLatitude,
                                          options.origin.longitude + c * options.spacingMeters / metersPerDegreeLongitude});
        }
    auto connect = [&](std::size_t a, std::size_t b) {
        double speed = random.Uniform(options.minSpeedKmh, options.maxSpeedKmh) / 3.6;
        double seconds = options.spacingMeters / speed;
        double forward = seconds + (random.NextDouble() < options.signalShare ? options.signalPenaltySeconds : 0.0);
        double backward = seconds + (random.NextDouble() < options.signalShare ? options.signalPenaltySeconds : 0.0);
        if (random.NextDouble() < options.oneWayShare)
        {
            if (random.Below(2) == 0)
                map.graph.AddEdge(a, b, forward);
            else
                map.graph.AddEdge(b, a, backward);
        }
        else
        {
            map.graph.AddEdge(a, b, forward);
            map.graph.AddEdge(b, a, backward);
        }
    };
    for (std::size_t r = 0; r < options.rows; ++r)
        for (std::size_t c = 0; c < options.columns; ++c)
        {
            if (c + 1 < options.columns)
                connect(GridVertex(options, r, c), GridVertex(options, r, c + 1));
            if (r + 1 < options.rows)
                connect(GridVertex(options, r, c), GridVertex(options, r + 1, c));
        }
    return map;
}
