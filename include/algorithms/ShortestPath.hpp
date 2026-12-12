#pragma once
#include "../core/ArraySequence.hpp"
#include "../core/DynamicArray.hpp"
#include "../core/exceptions.hpp"
#include "../graph/GeoPoint.hpp"
#include "../graph/GraphConcept.hpp"
#include "../graph/Weight.hpp"
#include "../queue/BinaryHeapPriorityQueue.hpp"
#include "../queue/PriorityQueue.hpp"
#include "Heuristics.hpp"
#include "Observer.hpp"
#include "SearchResult.hpp"
#include <concepts>
#include <cstddef>
#include <string>
#include <type_traits>

namespace detail
{
    template <TraversableGraph G>
    void CheckVertex(const G &graph, std::size_t vertex, const char *context)
    {
        if (vertex >= graph.IdBound())
            throw IndexOutOfRange(vertex, graph.IdBound(), context);
        if (!graph.ContainsVertex(vertex))
            throw InvalidArgument(std::string(context) + ": вершина " + std::to_string(vertex) + " удалена");
    }

    template <Weight W>
    class TargetSet
    {
    private:
        DynamicArray<std::size_t> slot;
        std::size_t remaining = 0;

    public:
        template <TraversableGraph G>
        TargetSet(const G &graph, const ArraySequence<std::size_t> &targets) : slot(graph.IdBound(), NoVertex)
        {
            for (std::size_t i = 0; i < targets.GetLength(); ++i)
            {
                std::size_t vertex = targets[i];
                CheckVertex(graph, vertex, "ShortestPath: цель");
                if (slot[vertex] == NoVertex)
                {
                    slot[vertex] = i;
                    ++remaining;
                }
            }
        }

        bool IsTarget(std::size_t vertex) const noexcept { return slot[vertex] != NoVertex; }
        std::size_t Remaining() const noexcept { return remaining; }

        void Reach(std::size_t vertex, const W &distance, SearchResult<W> &result)
        {
            --remaining;
            if (!result.HasNearest())
                result.nearestTarget = vertex;
            for (std::size_t i = slot[vertex]; i < result.targets.GetLength(); ++i)
                if (result.targets[i] == vertex)
                    result.arrivals[i] = distance;
        }
    };

    template <TraversableGraph G, Weight W = GraphWeight<G>>
    SearchResult<W> PrepareResult(const G &graph, std::size_t source, const ArraySequence<std::size_t> &targets,
                                  SearchMode mode)
    {
        CheckVertex(graph, source, "ShortestPath: источник");
        std::size_t count = graph.IdBound();
        SearchResult<W> result;
        result.source = source;
        result.mode = mode;
        result.distances = ArraySequence<W>(count, WeightTraits<W>::Infinity());
        result.parents = ArraySequence<std::size_t>(count, NoVertex);
        result.targets = targets;
        result.arrivals = ArraySequence<W>(targets.GetLength(), WeightTraits<W>::Infinity());
        result.distances[source] = WeightTraits<W>::Zero();
        return result;
    }

    template <Weight W, typename Heuristic>
    class HeuristicCache
    {
    private:
        const Heuristic &heuristic;
        DynamicArray<W> values;
        DynamicArray<unsigned char> known;

    public:
        HeuristicCache(std::size_t vertexCount, const Heuristic &source)
            : heuristic(source), values(std::is_same_v<Heuristic, ZeroHeuristic<W>> ? 0 : vertexCount),
              known(std::is_same_v<Heuristic, ZeroHeuristic<W>> ? 0 : vertexCount, 0)
        {
        }

        W operator()(std::size_t vertex)
        {
            if constexpr (std::is_same_v<Heuristic, ZeroHeuristic<W>>)
                return WeightTraits<W>::Zero();
            else
            {
                if (!known[vertex])
                {
                    values[vertex] = static_cast<W>(heuristic(vertex));
                    known[vertex] = 1;
                }
                return values[vertex];
            }
        }
    };

    template <Weight W>
    bool ShouldStop(const TargetSet<W> &targets, SearchMode mode, bool hasTargets) noexcept
    {
        if (!hasTargets)
            return false;
        if (targets.Remaining() == 0)
            return true;
        return mode == SearchMode::NearestOnly;
    }
}

template <TraversableGraph G, typename Queue = BinaryHeapPriorityQueue<std::size_t, GraphWeight<G>>,
          typename Heuristic = ZeroHeuristic<GraphWeight<G>>, typename Observer = NullObserver, Weight W = GraphWeight<G>>
    requires MinPriorityQueue<Queue, std::size_t, W> && SearchHeuristic<Heuristic, W> && SearchObserver<Observer, W>
SearchResult<W> HeuristicSearch(const G &graph, std::size_t source, const ArraySequence<std::size_t> &targets,
                                SearchMode mode = SearchMode::AllTargets, const Heuristic &heuristic = Heuristic(),
                                Observer &&observer = Observer())
{
    SearchResult<W> result = detail::PrepareResult(graph, source, targets, mode);
    detail::TargetSet<W> targetSet(graph, targets);
    bool hasTargets = targets.GetLength() != 0;
    DynamicArray<unsigned char> settled(graph.IdBound(), 0);
    detail::HeuristicCache<W, Heuristic> estimate(graph.IdBound(), heuristic);
    Queue queue;
    queue.Enqueue(source, estimate(source));
    while (!queue.IsEmpty())
    {
        auto entry = queue.DequeueEntry();
        std::size_t vertex = entry.first;
        if (settled[vertex])
            continue;
        const W &distance = result.distances[vertex];
        if (SaturatingAdd(distance, estimate(vertex)) < entry.second)
            continue;
        settled[vertex] = 1;
        ++result.settledCount;
        observer.OnSettle(vertex, result.parents[vertex], distance);
        if (targetSet.IsTarget(vertex))
        {
            targetSet.Reach(vertex, distance, result);
            if (detail::ShouldStop(targetSet, mode, hasTargets))
                break;
        }
        graph.ForEachOutEdge(vertex, [&](std::size_t target, const W &weight) {
            if (settled[target])
                return;
            W candidate = SaturatingAdd(distance, weight);
            if (candidate < result.distances[target])
            {
                result.distances[target] = candidate;
                result.parents[target] = vertex;
                queue.Enqueue(target, SaturatingAdd(candidate, estimate(target)));
                observer.OnRelax(vertex, target, candidate);
            }
        });
    }
    return result;
}

template <TraversableGraph G, typename Queue = BinaryHeapPriorityQueue<std::size_t, GraphWeight<G>>,
          typename Observer = NullObserver, Weight W = GraphWeight<G>>
    requires MinPriorityQueue<Queue, std::size_t, W> && SearchObserver<Observer, W>
SearchResult<W> Dijkstra(const G &graph, std::size_t source, const ArraySequence<std::size_t> &targets,
                         SearchMode mode = SearchMode::AllTargets, Observer &&observer = Observer())
{
    return HeuristicSearch<G, Queue, ZeroHeuristic<W>, Observer>(graph, source, targets, mode, ZeroHeuristic<W>(),
                                                                 static_cast<Observer &&>(observer));
}

template <TraversableGraph G, typename Queue = BinaryHeapPriorityQueue<std::size_t, double>,
          typename Observer = NullObserver>
    requires std::same_as<GraphWeight<G>, double> && MinPriorityQueue<Queue, std::size_t, double> &&
             SearchObserver<Observer, double>
SearchResult<double> AStar(const G &graph, const ArraySequence<GeoPoint> &positions, std::size_t source,
                           const ArraySequence<std::size_t> &targets, double maxSpeedMetersPerSecond,
                           SearchMode mode = SearchMode::AllTargets, Observer &&observer = Observer())
{
    if (positions.GetLength() < graph.IdBound())
        throw InvalidArgument("AStar: координаты заданы не у всех вершин");
    GeoTimeHeuristic heuristic(positions, targets, maxSpeedMetersPerSecond);
    return HeuristicSearch<G, Queue, GeoTimeHeuristic, Observer>(graph, source, targets, mode, heuristic,
                                                                      static_cast<Observer &&>(observer));
}

template <TraversableGraph G, typename Observer = NullObserver, Weight W = GraphWeight<G>>
    requires SearchObserver<Observer, W>
SearchResult<W> DijkstraLinear(const G &graph, std::size_t source, const ArraySequence<std::size_t> &targets,
                               SearchMode mode = SearchMode::AllTargets, Observer &&observer = Observer())
{
    SearchResult<W> result = detail::PrepareResult(graph, source, targets, mode);
    detail::TargetSet<W> targetSet(graph, targets);
    bool hasTargets = targets.GetLength() != 0;
    std::size_t count = graph.IdBound();
    DynamicArray<unsigned char> settled(count, 0);
    constexpr W infinity = WeightTraits<W>::Infinity();
    while (true)
    {
        std::size_t vertex = NoVertex;
        for (std::size_t v = 0; v < count; ++v)
            if (!settled[v] && result.distances[v] != infinity &&
                (vertex == NoVertex || result.distances[v] < result.distances[vertex]))
                vertex = v;
        if (vertex == NoVertex)
            break;
        settled[vertex] = 1;
        ++result.settledCount;
        const W &distance = result.distances[vertex];
        observer.OnSettle(vertex, result.parents[vertex], distance);
        if (targetSet.IsTarget(vertex))
        {
            targetSet.Reach(vertex, distance, result);
            if (detail::ShouldStop(targetSet, mode, hasTargets))
                break;
        }
        graph.ForEachOutEdge(vertex, [&](std::size_t target, const W &weight) {
            if (settled[target])
                return;
            W candidate = SaturatingAdd(distance, weight);
            if (candidate < result.distances[target])
            {
                result.distances[target] = candidate;
                result.parents[target] = vertex;
                observer.OnRelax(vertex, target, candidate);
            }
        });
    }
    return result;
}
