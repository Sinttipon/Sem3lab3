#pragma once
#include "../core/ArraySequence.hpp"
#include "../core/exceptions.hpp"
#include "../graph/GeoPoint.hpp"
#include "../graph/GraphConcept.hpp"
#include "../graph/Weight.hpp"
#include <concepts>
#include <cstddef>

template <typename H, typename W>
concept SearchHeuristic = requires(const H &heuristic, std::size_t vertex) {
    { heuristic(vertex) } -> std::convertible_to<W>;
};

template <Weight W>
struct ZeroHeuristic
{
    constexpr W operator()(std::size_t) const noexcept { return WeightTraits<W>::Zero(); }
};

class GeoTimeHeuristic
{
private:
    const ArraySequence<GeoPoint> *positions = nullptr;
    ArraySequence<GeoPoint> targetPoints;
    double inverseSpeed = 0.0;

public:
    GeoTimeHeuristic(const ArraySequence<GeoPoint> &vertexPositions, const ArraySequence<std::size_t> &targets,
                     double maxSpeedMetersPerSecond)
        : positions(&vertexPositions)
    {
        if (!(maxSpeedMetersPerSecond >= 0.0))
            throw InvalidArgument("GeoTimeHeuristic: скорость не может быть отрицательной");
        inverseSpeed = maxSpeedMetersPerSecond > 0.0 ? 1.0 / maxSpeedMetersPerSecond : 0.0;
        targetPoints.Reserve(targets.GetLength());
        for (std::size_t i = 0; i < targets.GetLength(); ++i)
        {
            if (targets[i] >= vertexPositions.GetLength())
                throw IndexOutOfRange(targets[i], vertexPositions.GetLength(), "GeoTimeHeuristic: координаты цели");
            targetPoints.Append(vertexPositions[targets[i]]);
        }
    }

    template <TraversableGraph G>
        requires std::same_as<GraphWeight<G>, double>
    static double MaxSpeedBound(const G &graph, const ArraySequence<GeoPoint> &vertexPositions)
    {
        if (vertexPositions.GetLength() < graph.IdBound())
            throw InvalidArgument("GeoTimeHeuristic::MaxSpeedBound: координаты заданы не у всех вершин");
        double best = 0.0;
        bool instant = false;
        for (std::size_t v = 0; v < graph.IdBound() && !instant; ++v)
        {
            if (!graph.ContainsVertex(v))
                continue;
            graph.ForEachOutEdge(v, [&](std::size_t target, double time) {
                double length = HaversineMeters(vertexPositions[v], vertexPositions[target]);
                if (length <= 0.0)
                    return;
                if (time <= 0.0)
                {
                    instant = true;
                    return;
                }
                double speed = length / time;
                if (speed > best)
                    best = speed;
            });
        }
        return instant ? 0.0 : best;
    }

    double operator()(std::size_t vertex) const
    {
        if (inverseSpeed == 0.0 || targetPoints.GetLength() == 0)
            return 0.0;
        if (vertex >= positions->GetLength())
            throw IndexOutOfRange(vertex, positions->GetLength(), "GeoTimeHeuristic: координаты вершины");
        const GeoPoint &point = (*positions)[vertex];
        double best = HaversineMeters(point, targetPoints[0]);
        for (std::size_t i = 1; i < targetPoints.GetLength(); ++i)
        {
            double distance = HaversineMeters(point, targetPoints[i]);
            if (distance < best)
                best = distance;
        }
        return best * inverseSpeed;
    }
};
