#pragma once
#include "../core/ArraySequence.hpp"
#include "../core/exceptions.hpp"
#include "../graph/Weight.hpp"
#include <cstddef>

#include "../graph/VertexId.hpp"

enum class SearchMode
{
    NearestOnly,
    AllTargets
};

template <Weight W>
struct SearchResult
{
    std::size_t source = NoVertex;
    SearchMode mode = SearchMode::AllTargets;
    ArraySequence<W> distances;
    ArraySequence<std::size_t> parents;
    ArraySequence<std::size_t> targets;
    ArraySequence<W> arrivals;
    std::size_t nearestTarget = NoVertex;
    std::size_t settledCount = 0;

    bool IsReachable(std::size_t vertex) const
    {
        if (vertex >= distances.GetLength())
            throw IndexOutOfRange(vertex, distances.GetLength(), "SearchResult::IsReachable");
        return distances[vertex] != WeightTraits<W>::Infinity();
    }

    bool HasNearest() const noexcept { return nearestTarget != NoVertex; }

    bool IsArrivalKnown(std::size_t targetIndex) const
    {
        if (targetIndex >= arrivals.GetLength())
            throw IndexOutOfRange(targetIndex, arrivals.GetLength(), "SearchResult::IsArrivalKnown");
        return arrivals[targetIndex] != WeightTraits<W>::Infinity();
    }

    W DistanceTo(std::size_t vertex) const
    {
        if (vertex >= distances.GetLength())
            throw IndexOutOfRange(vertex, distances.GetLength(), "SearchResult::DistanceTo");
        return distances[vertex];
    }

    ArraySequence<std::size_t> PathTo(std::size_t vertex) const
    {
        ArraySequence<std::size_t> path;
        if (!IsReachable(vertex))
            return path;
        for (std::size_t current = vertex; current != NoVertex; current = parents[current])
            path.Append(current);
        std::size_t length = path.GetLength();
        for (std::size_t i = 0; i < length / 2; ++i)
        {
            std::size_t temp = path[i];
            path[i] = path[length - 1 - i];
            path[length - 1 - i] = temp;
        }
        return path;
    }
};
