#pragma once
#include "Weight.hpp"
#include <concepts>
#include <cstddef>

template <typename G>
concept TraversableGraph = Weight<typename G::WeightType> && requires(const G &graph, std::size_t vertex) {
    { graph.IdBound() } -> std::convertible_to<std::size_t>;
    { graph.ContainsVertex(vertex) } -> std::convertible_to<bool>;
    graph.ForEachOutEdge(vertex, [](std::size_t, const typename G::WeightType &) {});
};

template <TraversableGraph G>
using GraphWeight = typename G::WeightType;
